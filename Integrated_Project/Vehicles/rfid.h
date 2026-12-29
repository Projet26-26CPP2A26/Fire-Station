#ifndef RFID_H
#define RFID_H

// =====================================================================
//  SMART FIRE STATION - Module Véhicules : RFID Arduino (RC522)
//  Regroupe dans un seul en-tête (même organisation que pointage.h) :
//    1. Protocole / normalisation UID
//    2. RfidLineParser & RfidManager (liaison série USB 9600 bauds)
//    3. RfidService (lecture / bascule / association Oracle)
//    4. RfidDialog (fenêtre de connexion & association carte <-> véhicule)
// =====================================================================

// ----- 1. Protocole RFID -----
#include <QString>

inline QString normaliserUidRfid(const QString &brut)
{
    QString uid = brut.trimmed().toUpper();
    uid.remove(' ');
    uid.remove(':');
    uid.remove('-');

    if (uid.size() < 8 || uid.size() > 20 || uid.size() % 2 != 0)
        return QString();

    bool octetNonNul = false;
    for (int i = 0; i < uid.size(); ++i) {
        const QChar c = uid.at(i);
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')))
            return QString();
        if (c != '0')
            octetNonNul = true;
    }
    return octetNonNul ? uid : QString();
}


// ----- 2. Gestionnaire série RFID -----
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
    enum Type { Uid, InvalidUid, BadgeId, DeviceError, Ready, Debug };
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
    void idBadgeRecu(const QString &frame); // Ex: "ID:001" (clavier 4x4 partage)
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


// ----- 3. Service Oracle RFID -----
#include <QSqlDatabase>
#include <QString>

struct RfidVehicleInfo
{
    bool found = false;
    int id = 0;
    QString immatriculation;
    QString rawStatus;
    QString status;
    QString error;
};

struct RfidToggleResult
{
    enum Outcome {
        Updated,
        UnknownCard,
        UnsupportedStatus,
        ConcurrentChange,
        DatabaseError
    };

    Outcome outcome = DatabaseError;
    QString uid;
    int vehicleId = 0;
    QString immatriculation;
    QString oldStatus;
    QString newStatus;
    QString error;
};

struct RfidAssociationResult
{
    enum Outcome {
        Associated,
        Reassociated,
        AlreadyAssociated,
        VehicleNotFound,
        DatabaseError
    };

    Outcome outcome = DatabaseError;
    QString uid;
    int vehicleId = 0;
    QString immatriculation;
    QString error;
};

class RfidService
{
public:
    static RfidVehicleInfo lookup(const QSqlDatabase &db, const QString &uid);
    static RfidToggleResult toggle(QSqlDatabase db, const QString &uid);
    static RfidAssociationResult associate(QSqlDatabase db, const QString &uid,
                                           int vehicleId);
};


// ----- 4. Dialogue RFID -----
#include "vehicule.h"
#include <QDialog>
#include <QList>
#include <QString>
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class RfidManager;
class Vehicule;

class RfidDialog : public QDialog
{
    Q_OBJECT

public:
    RfidDialog(RfidManager *manager, const QList<Vehicule> &vehicules,
               QWidget *parent = nullptr);
    void setUid(const QString &uid);
    void afficherResultat(const QString &message, bool succes);

signals:
    void connectionRequested(const QString &port);
    void disconnectionRequested();
    void associationRequested(const QString &uid, int vehicleId);
    void captureStarted();
    void captureEnded();

private slots:
    void actualiserPorts();
    void basculerConnexion();
    void demarrerCapture();
    void enregistrerAssociation();
    void afficherVehicule(int index);

private:
    QString uidSaisi() const;
    int vehiculeIdSelectionne() const;

    RfidManager *m_manager;
    QList<Vehicule> m_vehicules;
    QComboBox *m_ports;
    QComboBox *m_vehiculesCombo;
    QLineEdit *m_uid;
    QLabel *m_statutConnexion;
    QLabel *m_statutAssociation;
    QLabel *m_detailVehicule;
    QPushButton *m_boutonConnexion;
    QPushButton *m_boutonCapture;
    QPushButton *m_boutonEnregistrer;
    bool m_capturing = false;
};


#endif // RFID_H