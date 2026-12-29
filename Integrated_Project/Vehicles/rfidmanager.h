#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QSerialPort>
#include <QString>

class QSerialPort;
class QTimer;

struct RfidLineMessage
{
    enum Type { Uid, InvalidUid, DeviceError, Ready, Debug };
    Type type;
    QString text;
};

class RfidLineParser
{
public:
    QList<RfidLineMessage> feed(const QByteArray &donnees);
    void reset();

private:
    QByteArray m_tampon;
};

class RfidManager : public QObject
{
    Q_OBJECT

public:
    explicit RfidManager(QObject *parent = nullptr);
    ~RfidManager();

    bool estConnecte() const;
    QString portActuel() const;
    QString derniereErreur() const;
    bool connecter(const QString &port);
    bool connecterAutomatiquement();
    void deconnecter();

signals:
    void uidRecu(const QString &uid);
    void uidInvalide(const QString &message);
    void scanIgnore(const QString &uid);
    void erreurCommunication(const QString &message);
    void connexionChangee(bool connecte, const QString &port);
    void arduinoPret();

private slots:
    void lireDonnees();
    void surErreur(QSerialPort::SerialPortError erreur);
    void verifierConnexion();

private:
    QSerialPort *m_port;
    QTimer *m_watchdog;
    RfidLineParser m_parser;
    QElapsedTimer m_minuterieUid;
    QString m_dernierUid;
    QString m_portChoisi;
    QString m_derniereErreur;
    bool m_uidConnu = false;
    bool m_connexionSignalee = false;
};
