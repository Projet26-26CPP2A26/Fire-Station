#include "rfidmanager.h"
#include "rfidprotocol.h"

#include <QDebug>
#include <QSettings>
#include <QSerialPortInfo>
#include <QTimer>

namespace {
constexpr int kTailleMaxTampon = 4096;
constexpr qint64 kDelaiAntiRebondMs = 2000;
constexpr int kIntervalleWatchdogMs = 2000;

int scoreArduino(const QSerialPortInfo &info)
{
    int score = 0;
    if (info.hasVendorIdentifier() && info.vendorIdentifier() == 0x2341)
        score += 100;
    if (info.manufacturer().contains("arduino", Qt::CaseInsensitive))
        score += 40;
    if (info.description().contains("USB Serial", Qt::CaseInsensitive))
        score += 20;
    if (info.description().contains("CH340", Qt::CaseInsensitive))
        score += 15;
    return score;
}
}

QList<RfidLineMessage> RfidLineParser::feed(const QByteArray &donnees)
{
    QList<RfidLineMessage> messages;
    m_tampon += donnees;
    if (m_tampon.size() > kTailleMaxTampon) {
        m_tampon.clear();
        RfidLineMessage message{RfidLineMessage::DeviceError,
                                "Tampon série trop important : données ignorées."};
        messages.append(message);
        return messages;
    }

    int finLigne;
    while ((finLigne = m_tampon.indexOf('\n')) >= 0) {
        QByteArray ligne = m_tampon.left(finLigne);
        m_tampon.remove(0, finLigne + 1);
        ligne = ligne.trimmed();
        if (ligne.isEmpty())
            continue;

        if (ligne.startsWith("UID:")) {
            const QString uid = normaliserUidRfid(QString::fromLatin1(ligne.mid(4)));
            if (uid.isEmpty()) {
                messages.append({RfidLineMessage::InvalidUid,
                                 "UID Arduino invalide : " + QString::fromLatin1(ligne.mid(4))});
            } else {
                messages.append({RfidLineMessage::Uid, uid});
            }
        } else if (ligne.startsWith("ERR:")) {
            messages.append({RfidLineMessage::DeviceError,
                             "Arduino : " + QString::fromLatin1(ligne.mid(4))});
        } else if (ligne.startsWith("READY:")) {
            messages.append({RfidLineMessage::Ready, QString::fromLatin1(ligne.mid(6))});
        } else {
            messages.append({RfidLineMessage::Debug, QString::fromLatin1(ligne)});
        }
    }
    return messages;
}

void RfidLineParser::reset()
{
    m_tampon.clear();
}

RfidManager::RfidManager(QObject *parent)
    : QObject(parent)
{
    m_port = new QSerialPort(this);
    m_watchdog = new QTimer(this);
    m_watchdog->setInterval(kIntervalleWatchdogMs);

    connect(m_port, &QSerialPort::readyRead, this, &RfidManager::lireDonnees);
    connect(m_port, &QSerialPort::errorOccurred, this, &RfidManager::surErreur);
    connect(m_watchdog, &QTimer::timeout, this, &RfidManager::verifierConnexion);
    m_watchdog->start();
}

RfidManager::~RfidManager()
{
    if (m_port->isOpen())
        m_port->close();
}

bool RfidManager::estConnecte() const
{
    return m_port->isOpen();
}

QString RfidManager::portActuel() const
{
    return m_connexionSignalee ? m_portChoisi : QString();
}

QString RfidManager::derniereErreur() const
{
    return m_derniereErreur;
}

bool RfidManager::connecter(const QString &port)
{
    m_derniereErreur.clear();
    if (port.isEmpty()) {
        m_derniereErreur = "Aucun port COM sélectionné.";
        return false;
    }
    if (m_port->isOpen())
        m_port->close();

    m_portChoisi = port;
    m_port->setPortName(port);
    m_port->setBaudRate(9600);
    m_port->setDataBits(QSerialPort::Data8);
    m_port->setParity(QSerialPort::NoParity);
    m_port->setStopBits(QSerialPort::OneStop);
    m_port->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port->open(QIODevice::ReadWrite)) {
        m_derniereErreur = QString("Impossible d'ouvrir %1 : %2")
                               .arg(port, m_port->errorString());
        m_connexionSignalee = false;
        emit connexionChangee(false, port);
        return false;
    }

    m_port->clear();
    m_parser.reset();
    m_uidConnu = false;
    m_dernierUid.clear();
    QSettings(QSettings::IniFormat, QSettings::UserScope,
              "SmartFireStation", "VehiculesRfid")
        .setValue("portCom", port);

    m_connexionSignalee = true;
    emit connexionChangee(true, port);
    return true;
}

bool RfidManager::connecterAutomatiquement()
{
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    if (ports.isEmpty()) {
        m_derniereErreur = "Aucun Arduino ou port COM détecté.";
        return false;
    }

    QSettings reglages(QSettings::IniFormat, QSettings::UserScope,
                       "SmartFireStation", "VehiculesRfid");
    const QString portMemo = reglages.value("portCom").toString();
    for (const QSerialPortInfo &info : ports) {
        if (info.portName() == portMemo)
            return connecter(portMemo);
    }

    QString meilleurPort;
    int meilleurScore = -1;
    for (const QSerialPortInfo &info : ports) {
        const int score = scoreArduino(info);
        if (score > meilleurScore) {
            meilleurScore = score;
            meilleurPort = info.portName();
        }
    }

    if (meilleurScore <= 0 && ports.size() > 1) {
        m_derniereErreur = "Plusieurs ports COM sont disponibles : choisissez l'Arduino dans RFID / associer.";
        return false;
    }
    if (meilleurPort.isEmpty())
        meilleurPort = ports.first().portName();
    return connecter(meilleurPort);
}

void RfidManager::deconnecter()
{
    const QString port = m_portChoisi;
    if (m_port->isOpen())
        m_port->close();
    m_parser.reset();
    m_uidConnu = false;
    m_dernierUid.clear();
    if (m_connexionSignalee) {
        m_connexionSignalee = false;
        emit connexionChangee(false, port);
    }
}

void RfidManager::lireDonnees()
{
    const QList<RfidLineMessage> messages = m_parser.feed(m_port->readAll());
    for (const RfidLineMessage &message : messages) {
        switch (message.type) {
        case RfidLineMessage::Uid:
            if (m_uidConnu && message.text == m_dernierUid
                && m_minuterieUid.elapsed() < kDelaiAntiRebondMs) {
                emit scanIgnore(message.text);
            } else {
                m_uidConnu = true;
                m_dernierUid = message.text;
                m_minuterieUid.start();
                emit uidRecu(message.text);
            }
            break;
        case RfidLineMessage::InvalidUid:
            emit uidInvalide(message.text);
            break;
        case RfidLineMessage::DeviceError:
            emit erreurCommunication(message.text);
            break;
        case RfidLineMessage::Ready:
            emit arduinoPret();
            break;
        case RfidLineMessage::Debug:
            qDebug().noquote() << "[RFID]" << message.text;
            break;
        }
    }
}

void RfidManager::surErreur(QSerialPort::SerialPortError erreur)
{
    if (erreur == QSerialPort::NoError || !m_port->isOpen())
        return;

    m_derniereErreur = QString("Communication série interrompue sur %1 : %2")
                           .arg(m_port->portName(), m_port->errorString());
    m_port->close();
    m_parser.reset();
    m_uidConnu = false;
    if (m_connexionSignalee) {
        m_connexionSignalee = false;
        emit connexionChangee(false, m_portChoisi);
    }
    emit erreurCommunication(m_derniereErreur);
}

void RfidManager::verifierConnexion()
{
    if (m_connexionSignalee && !m_port->isOpen()) {
        m_derniereErreur = "Arduino débranché ou port COM indisponible.";
        m_connexionSignalee = false;
        emit connexionChangee(false, m_portChoisi);
        emit erreurCommunication(m_derniereErreur);
    }
}
