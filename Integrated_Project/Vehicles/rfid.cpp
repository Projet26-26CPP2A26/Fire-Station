#include "rfid.h"
#include "vehicule.h"
#include "styleutils.h"

using SmartFireUtils::repolish;

// =====================================================================
//  1. RfidLineParser & RfidManager
// =====================================================================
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
        } else if (ligne.startsWith("ID:")) {
            messages.append({RfidLineMessage::BadgeId, QString::fromLatin1(ligne)});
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
        case RfidLineMessage::BadgeId:
            emit idBadgeRecu(message.text);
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


// =====================================================================
//  2. RfidService
// =====================================================================
#include <QSqlError>
#include <QSqlQuery>

namespace {
QString normaliserDisponibilite(const QString &brut)
{
    QString texte = brut.trimmed().toLower();
    texte.replace('_', ' ');
    if (texte == "disponible")
        return "Disponible";
    if (texte == "en mission")
        return "En mission";
    if (texte.contains("maintenance"))
        return "En maintenance";
    return brut.trimmed();
}
}

RfidVehicleInfo RfidService::lookup(const QSqlDatabase &db, const QString &uid)
{
    RfidVehicleInfo info;
    QSqlQuery query(db);
    query.prepare("SELECT v.id_vehicule, v.immatriculation, v.disponibilite "
                  "FROM rfid_vehicule r "
                  "JOIN vehicule v ON v.id_vehicule = r.id_vehicule "
                  "WHERE r.rfid_uid = :uid");
    query.bindValue(":uid", uid);
    if (!query.exec()) {
        info.error = query.lastError().text();
        return info;
    }
    if (!query.next())
        return info;

    info.found = true;
    info.id = query.value(0).toInt();
    info.immatriculation = query.value(1).toString();
    info.rawStatus = query.value(2).toString();
    info.status = normaliserDisponibilite(info.rawStatus);
    return info;
}

RfidToggleResult RfidService::toggle(QSqlDatabase db, const QString &uid)
{
    RfidToggleResult result;
    result.uid = uid;

    const RfidVehicleInfo info = lookup(db, uid);
    if (!info.error.isEmpty()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = info.error;
        return result;
    }
    if (!info.found) {
        result.outcome = RfidToggleResult::UnknownCard;
        return result;
    }

    result.vehicleId = info.id;
    result.immatriculation = info.immatriculation;
    result.oldStatus = info.status;

    if (info.status == "Disponible")
        result.newStatus = "En mission";
    else if (info.status == "En mission")
        result.newStatus = "Disponible";
    else {
        result.outcome = RfidToggleResult::UnsupportedStatus;
        result.error = QString("Statut Oracle non modifiable par RFID : %1.").arg(info.rawStatus);
        return result;
    }

    if (!db.transaction()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = "Impossible de démarrer la transaction Oracle : " + db.lastError().text();
        return result;
    }

    {
        QSqlQuery update(db);
        update.prepare("UPDATE vehicule SET disponibilite = :nouvelle "
                       "WHERE id_vehicule = :id AND disponibilite = :ancienne "
                       "AND EXISTS (SELECT 1 FROM rfid_vehicule "
                       "            WHERE rfid_uid = :uid AND id_vehicule = :id)");
        update.bindValue(":nouvelle", result.newStatus);
        update.bindValue(":id", info.id);
        update.bindValue(":ancienne", info.rawStatus);
        update.bindValue(":uid", result.uid);
        if (!update.exec()) {
            result.outcome = RfidToggleResult::DatabaseError;
            result.error = "Mise à jour Oracle impossible : " + update.lastError().text();
            db.rollback();
            return result;
        }

        if (update.numRowsAffected() == 0) {
            result.outcome = RfidToggleResult::ConcurrentChange;
            result.error = "Le statut a été modifié entre la lecture et la mise à jour.";
            db.rollback();
            return result;
        }

        if (update.numRowsAffected() < 0) {
            QSqlQuery verification(db);
            verification.prepare("SELECT disponibilite FROM vehicule WHERE id_vehicule = :id");
            verification.bindValue(":id", info.id);
            if (!verification.exec() || !verification.next()
                || normaliserDisponibilite(verification.value(0).toString()) != result.newStatus) {
                result.outcome = RfidToggleResult::ConcurrentChange;
                result.error = "Impossible de confirmer la mise à jour Oracle.";
                db.rollback();
                return result;
            }
        }
    }

    if (!db.commit()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = "Validation Oracle impossible : " + db.lastError().text();
        db.rollback();
        return result;
    }

    result.outcome = RfidToggleResult::Updated;
    result.error.clear();
    return result;
}

RfidAssociationResult RfidService::associate(QSqlDatabase db, const QString &uid,
                                             int vehicleId)
{
    RfidAssociationResult result;
    result.uid = uid;
    result.vehicleId = vehicleId;

    if (vehicleId <= 0) {
        result.outcome = RfidAssociationResult::VehicleNotFound;
        result.error = "Sélectionnez un véhicule.";
        return result;
    }
    if (!db.isOpen()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Oracle n'est pas connecté.";
        return result;
    }
    if (!db.transaction()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Impossible de démarrer la transaction Oracle : " + db.lastError().text();
        return result;
    }

    {
        QSqlQuery vehicle(db);
        vehicle.prepare("SELECT immatriculation FROM vehicule WHERE id_vehicule = :id");
        vehicle.bindValue(":id", vehicleId);
        if (!vehicle.exec()) {
            result.error = "Lecture du véhicule impossible : " + vehicle.lastError().text();
        } else if (!vehicle.next()) {
            result.outcome = RfidAssociationResult::VehicleNotFound;
            result.error = "Véhicule introuvable dans Oracle.";
        } else {
            result.immatriculation = vehicle.value(0).toString();
        }
    }

    if (!result.error.isEmpty() || result.outcome == RfidAssociationResult::VehicleNotFound) {
        db.rollback();
        if (result.error.isEmpty())
            result.error = "Véhicule introuvable dans Oracle.";
        return result;
    }

    bool dejaAssociee = false;
    {
        QSqlQuery carte(db);
        carte.prepare("SELECT id_vehicule FROM rfid_vehicule WHERE rfid_uid = :uid");
        carte.bindValue(":uid", uid);
        if (!carte.exec()) {
            result.error = "Lecture de l'association RFID impossible : " + carte.lastError().text();
        } else if (carte.next()) {
            if (carte.value(0).toInt() == vehicleId) {
                dejaAssociee = true;
                result.outcome = RfidAssociationResult::AlreadyAssociated;
            } else {
                result.error = "Cette carte RFID est déjà associée à un autre véhicule.";
            }
        }
    }
    if (!result.error.isEmpty()) {
        db.rollback();
        return result;
    }
    if (dejaAssociee) {
        db.rollback();
        return result;
    }

    QString ancienUid;
    {
        QSqlQuery actuelle(db);
        actuelle.prepare("SELECT rfid_uid FROM rfid_vehicule WHERE id_vehicule = :id");
        actuelle.bindValue(":id", vehicleId);
        if (!actuelle.exec()) {
            result.error = "Lecture de la carte actuelle impossible : " + actuelle.lastError().text();
        } else if (actuelle.next()) {
            ancienUid = actuelle.value(0).toString();
        }
    }
    if (!result.error.isEmpty()) {
        db.rollback();
        return result;
    }

    if (ancienUid.isEmpty()) {
        QSqlQuery insertion(db);
        insertion.prepare("INSERT INTO rfid_vehicule (rfid_uid, id_vehicule) VALUES (:uid, :id)");
        insertion.bindValue(":uid", uid);
        insertion.bindValue(":id", vehicleId);
        if (!insertion.exec())
            result.error = "Association RFID impossible : " + insertion.lastError().text();
        else
            result.outcome = RfidAssociationResult::Associated;
    } else {
        QSqlQuery remplacement(db);
        remplacement.prepare("UPDATE rfid_vehicule SET rfid_uid = :uid "
                             "WHERE id_vehicule = :id AND rfid_uid = :ancien");
        remplacement.bindValue(":uid", uid);
        remplacement.bindValue(":id", vehicleId);
        remplacement.bindValue(":ancien", ancienUid);
        if (!remplacement.exec())
            result.error = "Remplacement de la carte RFID impossible : " + remplacement.lastError().text();
        else if (remplacement.numRowsAffected() == 0)
            result.error = "L'association du véhicule a été modifiée entre-temps.";
        else
            result.outcome = RfidAssociationResult::Reassociated;
    }

    if (!result.error.isEmpty()) {
        db.rollback();
        result.outcome = RfidAssociationResult::DatabaseError;
        return result;
    }
    if (!db.commit()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Validation Oracle impossible : " + db.lastError().text();
        db.rollback();
        return result;
    }
    return result;
}


// =====================================================================
//  3. RfidDialog
// =====================================================================
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QVBoxLayout>

RfidDialog::RfidDialog(RfidManager *manager, const QList<Vehicule> &vehicules,
                       QWidget *parent)
    : QDialog(parent)
    , m_manager(manager)
    , m_vehicules(vehicules)
{
    setWindowTitle("RFID — connexion Arduino et association des cartes");
    resize(620, 430);

    QVBoxLayout *principal = new QVBoxLayout(this);

    QGroupBox *groupeConnexion = new QGroupBox("Connexion Arduino", this);
    QHBoxLayout *ligneConnexion = new QHBoxLayout;
    m_ports = new QComboBox(groupeConnexion);
    m_ports->setMinimumWidth(300);
    QPushButton *actualiser = new QPushButton("Actualiser", groupeConnexion);
    m_boutonConnexion = new QPushButton("Connecter", groupeConnexion);
    ligneConnexion->addWidget(m_ports, 1);
    ligneConnexion->addWidget(actualiser);
    ligneConnexion->addWidget(m_boutonConnexion);
    m_statutConnexion = new QLabel(groupeConnexion);
    m_statutConnexion->setWordWrap(true);
    QVBoxLayout *contenuConnexion = new QVBoxLayout(groupeConnexion);
    contenuConnexion->addLayout(ligneConnexion);
    contenuConnexion->addWidget(m_statutConnexion);
    principal->addWidget(groupeConnexion);

    QGroupBox *groupeAssociation = new QGroupBox("Association carte → véhicule", this);
    QFormLayout *formulaire = new QFormLayout(groupeAssociation);
    m_vehiculesCombo = new QComboBox(groupeAssociation);
    for (const Vehicule &vehicule : m_vehicules) {
        m_vehiculesCombo->addItem(
            QString("%1 — %2 (%3 %4)").arg(vehicule.id(), vehicule.immatriculation(),
                                            vehicule.type(), vehicule.modele()),
            vehicule.id().mid(1).toInt());
    }
    formulaire->addRow("Véhicule :", m_vehiculesCombo);
    m_detailVehicule = new QLabel(groupeAssociation);
    m_detailVehicule->setWordWrap(true);
    formulaire->addRow("État actuel :", m_detailVehicule);

    m_uid = new QLineEdit(groupeAssociation);
    m_uid->setPlaceholderText("UID lu par l'Arduino ou saisi manuellement");
    m_uid->setMaxLength(29);
    formulaire->addRow("UID RFID :", m_uid);

    QHBoxLayout *actionsCarte = new QHBoxLayout;
    m_boutonCapture = new QPushButton("Lire une carte", groupeAssociation);
    m_boutonEnregistrer = new QPushButton("Enregistrer l'association", groupeAssociation);
    actionsCarte->addWidget(m_boutonCapture);
    actionsCarte->addWidget(m_boutonEnregistrer);
    formulaire->addRow(actionsCarte);

    m_statutAssociation = new QLabel(
        "Scannez une carte ou saisissez son UID. Le statut du véhicule reste stocké dans Oracle.",
        groupeAssociation);
    m_statutAssociation->setWordWrap(true);
    formulaire->addRow(m_statutAssociation);
    principal->addWidget(groupeAssociation);

    QHBoxLayout *bas = new QHBoxLayout;
    bas->addStretch(1);
    QPushButton *fermer = new QPushButton("Fermer", this);
    bas->addWidget(fermer);
    principal->addLayout(bas);

    connect(actualiser, &QPushButton::clicked, this, &RfidDialog::actualiserPorts);
    connect(m_boutonConnexion, &QPushButton::clicked, this, &RfidDialog::basculerConnexion);
    connect(m_boutonCapture, &QPushButton::clicked, this, &RfidDialog::demarrerCapture);
    connect(m_boutonEnregistrer, &QPushButton::clicked, this, &RfidDialog::enregistrerAssociation);
    connect(m_vehiculesCombo, &QComboBox::currentIndexChanged,
            this, &RfidDialog::afficherVehicule);
    connect(fermer, &QPushButton::clicked, this, &QDialog::accept);

    connect(m_manager, &RfidManager::connexionChangee, this,
            [this](bool connecte, const QString &port) {
                if (connecte) {
                    m_statutConnexion->setText("Arduino connecté sur " + port + " — 9600 bauds.");
                    m_boutonConnexion->setText("Déconnecter");
                } else {
                    m_statutConnexion->setText("Arduino non connecté."
                                               + (m_manager->derniereErreur().isEmpty()
                                                      ? QString()
                                                      : " " + m_manager->derniereErreur()));
                    m_boutonConnexion->setText("Connecter");
                    if (m_capturing) {
                        m_capturing = false;
                        m_uid->setReadOnly(false);
                        m_boutonCapture->setText("Lire une carte");
                        m_boutonCapture->setEnabled(true);
                        emit captureEnded();
                    }
                }
            });
    connect(m_manager, &RfidManager::arduinoPret, this, [this]() {
        m_statutConnexion->setText("RC522 prêt sur " + m_manager->portActuel() + ".");
    });
    connect(m_manager, &RfidManager::erreurCommunication, this,
            [this](const QString &message) {
                afficherResultat(message, false);
            });

    actualiserPorts();
    if (m_manager->estConnecte()) {
        m_statutConnexion->setText("Arduino connecté sur " + m_manager->portActuel()
                                   + " — 9600 bauds.");
        m_boutonConnexion->setText("Déconnecter");
    }
    afficherVehicule(m_vehiculesCombo->currentIndex());
}

void RfidDialog::actualiserPorts()
{
    const QString portActuel = m_ports->currentData().toString();
    m_ports->clear();
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString libelle = info.portName();
        if (!info.description().isEmpty())
            libelle += " — " + info.description();
        if (!info.manufacturer().isEmpty())
            libelle += " (" + info.manufacturer() + ")";
        m_ports->addItem(libelle, info.portName());
    }

    const QString portConnecte = m_manager->portActuel();
    const QString portARestaurer = portConnecte.isEmpty() ? portActuel : portConnecte;
    const int index = m_ports->findData(portARestaurer);
    if (index >= 0)
        m_ports->setCurrentIndex(index);
    m_boutonConnexion->setEnabled(m_ports->count() > 0 || m_manager->estConnecte());
}

void RfidDialog::basculerConnexion()
{
    if (m_manager->estConnecte()) {
        emit disconnectionRequested();
        return;
    }
    const QString port = m_ports->currentData().toString();
    if (port.isEmpty()) {
        afficherResultat("Aucun port COM sélectionné.", false);
        return;
    }
    emit connectionRequested(port);
}

void RfidDialog::demarrerCapture()
{
    if (!m_manager->estConnecte()) {
        afficherResultat("Connectez d'abord l'Arduino.", false);
        return;
    }
    m_capturing = true;
    m_uid->clear();
    m_uid->setReadOnly(true);
    m_boutonCapture->setText("Attente de la carte…");
    m_boutonCapture->setEnabled(false);
    m_statutAssociation->setText("Approchez une carte du RC522. Elle ne modifiera pas le statut pendant l'association.");
    emit captureStarted();
}

void RfidDialog::setUid(const QString &uid)
{
    const QString propre = normaliserUidRfid(uid);
    if (propre.isEmpty()) {
        afficherResultat("UID RFID invalide.", false);
        return;
    }
    m_uid->setText(propre);
    m_uid->setReadOnly(false);
    m_boutonCapture->setText("Scanner à nouveau");
    m_boutonCapture->setEnabled(true);
    m_statutAssociation->setText("Carte lue : " + propre + ". Cliquez sur Enregistrer pour l'associer.");
    if (m_capturing)
        emit captureEnded();
    m_capturing = false;
}

void RfidDialog::enregistrerAssociation()
{
    const QString uid = uidSaisi();
    if (uid.isEmpty()) {
        afficherResultat("Saisissez ou scannez un UID valide (8 à 20 chiffres hexadécimaux).", false);
        return;
    }
    const int vehicleId = vehiculeIdSelectionne();
    if (vehicleId <= 0) {
        afficherResultat("Sélectionnez un véhicule.", false);
        return;
    }
    m_boutonEnregistrer->setEnabled(false);
    emit associationRequested(uid, vehicleId);
    m_boutonEnregistrer->setEnabled(true);
}

void RfidDialog::afficherVehicule(int index)
{
    if (index < 0 || index >= m_vehicules.size())
        return;
    const Vehicule &vehicule = m_vehicules.at(index);
    m_detailVehicule->setText(QString("%1 — État : %2")
                                  .arg(vehicule.disponibilite(), vehicule.etat()));
}

QString RfidDialog::uidSaisi() const
{
    return normaliserUidRfid(m_uid->text());
}

int RfidDialog::vehiculeIdSelectionne() const
{
    return m_vehiculesCombo->currentData().toInt();
}

void RfidDialog::afficherResultat(const QString &message, bool succes)
{
    m_statutAssociation->setText(message);
    m_statutAssociation->setStyleSheet(succes
        ? "color:#2E7D32; font-weight:600;"
        : "color:#C00000; font-weight:600;");
}
