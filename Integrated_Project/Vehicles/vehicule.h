#ifndef VEHICULE_H
#define VEHICULE_H

// =====================================================================
//  SMART FIRE STATION - Module 2 : Gestion des véhicules
//  Extracted from original Qt_Project/gsmartfirestation.h/.cpp/.ui.
//  Uses centralized DatabaseManager and authoritative MISSION.id_vehicule
//  FK (no MISSION_VEHICULE table). Preserves RFID, SMTP alerts,
//  preventive maintenance, mission recommender, PDF export, and charts.
// =====================================================================

#include <QColor>
#include <QDate>
#include <QDialog>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QDateEdit;
class QGridLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;
class MaintenanceMailClient;
class RfidDialog;
class RfidManager;
class VehiculeDonutWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class VehiclesForm;
}
QT_END_NAMESPACE

// =====================================================================
//  StatCritere & StatsDialog (shared across Dashboard & Vehicles)
// =====================================================================
struct StatCritere
{
    QString nom;
    QStringList etiquettes;
    QList<int> valeurs;
};

StatCritere compterParValeur(const QString &nom, const QStringList &possibles,
                             const QStringList &reelles);

class StatsDialog : public QDialog
{
    Q_OBJECT
public:
    StatsDialog(const QString &titre, const QList<StatCritere> &criteres, QWidget *parent = nullptr);

private slots:
    void afficherCritere(int index);

private:
    QList<StatCritere> m_criteres;
    QComboBox *m_combo;
    QGridLayout *m_grille;
};

// =====================================================================
//  Entité Véhicule
// =====================================================================
class Vehicule
{
public:
    Vehicule();
    Vehicule(const QString &id, const QString &immatriculation, const QString &type,
             const QString &modele, const QString &etat, const QString &disponibilite,
             const QDate &dateMaintenance);

    QString id() const { return m_id; }
    QString immatriculation() const { return m_immatriculation; }
    QString type() const { return m_type; }
    QString modele() const { return m_modele; }
    QString etat() const { return m_etat; }
    QString disponibilite() const { return m_disponibilite; }
    QDate dateMaintenance() const { return m_dateMaintenance; }

    void setId(const QString &v) { m_id = v; }
    void setImmatriculation(const QString &v) { m_immatriculation = v; }
    void setType(const QString &v) { m_type = v; }
    void setModele(const QString &v) { m_modele = v; }
    void setEtat(const QString &v) { m_etat = v; }
    void setDisponibilite(const QString &v) { m_disponibilite = v; }
    void setDateMaintenance(const QDate &v) { m_dateMaintenance = v; }

    bool maintenanceProche() const;
    bool maintenanceDepassee() const;
    int joursAvantMaintenance() const;

    static QStringList types();
    static QStringList etats();
    static QStringList disponibilites();
    static QStringList typesPourIntervention(const QString &intervention);

    static QString typeNormalise(const QString &brut);
    static QString etatNormalise(const QString &brut);
    static QString dispoNormalisee(const QString &brut);

private:
    QString m_id;
    QString m_immatriculation;
    QString m_type;
    QString m_modele;
    QString m_etat;
    QString m_disponibilite;
    QDate m_dateMaintenance;
};

struct RecommandationVehicule
{
    int index = -1;
    QString titre;
    QString info;
    QString details;
    QString explication;
    bool avertissement = false;
};

// =====================================================================
//  VehiclesWidget : Vue complète du module Véhicules
// =====================================================================
class VehiclesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VehiclesWidget(QWidget *parent = nullptr);
    ~VehiclesWidget() override;

    void refreshView();
    void setCanManageVehicles(bool allowed);
    QList<Vehicule> vehicules() const { return m_vehicules; }
    StatCritere statVehiculesParEtat() const;
    StatCritere statVehiculesParDispo() const;
    bool sharedSerialConnected() const;
    QString sharedSerialPort() const;

signals:
    void statusMessage(const QString &message, int timeoutMs = 5000);
    void vehiclesChanged();
    void backToDashboardRequested();
    void badgeIdFrameReceived(const QString &frame);
    void sharedSerialChanged(bool connected, const QString &port);

private slots:
    void on_btnRetourVehicule_clicked();
    void on_btnAjouterVehicule_clicked();
    void on_btnModifierVehicule_clicked();
    void on_btnSupprimerVehicule_clicked();
    void on_btnRechercherVehicule_clicked();
    void on_lineEditRechercheVehicule_textChanged(const QString &texte);
    void on_btnTrierVehicule_clicked();
    void on_btnExportVehicule_clicked();
    void on_btnStatsVehicule_clicked();
    void on_tableWidgetVehicules_cellDoubleClicked(int ligne, int colonne);
    void on_comboIntervention_currentIndexChanged(int index);
    void on_btnUtiliserVehicule_clicked();

    void enregistrerVehiculeInline();
    void annulerVehiculeInline();
    void ouvrirChoixVehicule();
    void ouvrirAlertesMail();
    void ouvrirRfid();
    void traiterUidRfid(const QString &uid);
    void majEtatRfid(bool connecte, const QString &port);
    void connecterRfid(const QString &port);
    void deconnecterRfid();
    void associerRfid(const QString &uid, int vehicleId);
    void finCaptureRfid();

private:
    void setupVehicules();
    void setupRfid();
    void chargerVehiculesFromDb();
    void refreshVehiculesTable();
    void refreshVehiculePropose();
    QStringList appliquerMaintenancePreventive();
    void verifierAlertesMaintenance();
    void filtrerVehicules();
    int vehiculeSelectionne() const;
    QString prochainIdVehicule() const;
    static bool doitEchangerVehicules(const Vehicule &a, const Vehicule &b, int critere);

    RecommandationVehicule recommanderVehicule(const QString &intervention) const;
    int affecterVehiculeOracle(QWidget *parent, int indexVehicule, const QString &intervention, QString &message);
    void affecterVehiculePropose(QWidget *parent, int index, const QString &intervention);

    QTableWidgetItem *creerItem(const QString &texte, const QColor &couleur, bool gras) const;
    void setLabelClass(QLabel *label, const QString &classe);

    Ui::VehiclesForm *ui;
    QList<Vehicule> m_vehicules;
    int m_vehiculePropose = -1;
    int m_vehiculeEditIndex = -1;
    bool m_canManage = true;

    QLineEdit *m_vehicleImmat = nullptr;
    QComboBox *m_vehicleType = nullptr;
    QLineEdit *m_vehicleModele = nullptr;
    QComboBox *m_vehicleEtat = nullptr;
    QComboBox *m_vehicleDispo = nullptr;
    QDateEdit *m_vehicleDate = nullptr;
    QLabel *m_vehicleId = nullptr;
    QGroupBox *m_formVehicule = nullptr;
    QPushButton *m_btnSaveVehicle = nullptr;
    QPushButton *m_btnClearVehicle = nullptr;
    VehiculeDonutWidget *m_vehiculeStatsChart = nullptr;

    MaintenanceMailClient *m_clientMailAutomatique = nullptr;
    bool m_envoiMailAutomatique = false;
    bool m_echecMailAutomatique = false;

    RfidManager *m_rfid = nullptr;
    QPointer<RfidDialog> m_rfidDialog;
    QLabel *m_rfidStatusLabel = nullptr;
    QLabel *m_rfidLastLabel = nullptr;
    bool m_rfidAssociationMode = false;
};


// =====================================================================
//  Alertes e-mail de maintenance préventive (SMTP / SSL / STARTTLS)
// =====================================================================
#include <QAbstractSocket>
#include <QDialog>
#include <QList>
#include <QPointer>
#include <QSslError>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QSslSocket;
class QTimer;
class Vehicule;

// Réglages enregistrés dans QSettings (aucune adresse ni identifiant dans le code).
struct ReglagesMaintenanceMail
{
    QString serveur = "smtp.gmail.com";
    int port = 465;
    QString utilisateur;
    QString motDePasse;
    QString expediteur;
    QString destinataire;
    bool automatique = true;

    static ReglagesMaintenanceMail charger();
    bool estConfigure() const;
    bool enregistrer() const;
};

// Petit client SMTP asynchrone : SSL implicite (465) ou STARTTLS (587).
class MaintenanceMailClient : public QObject
{
    Q_OBJECT

public:
    MaintenanceMailClient(const ReglagesMaintenanceMail &reglages,
                          const QString &sujet, const QString &corps,
                          QObject *parent = nullptr);
    ~MaintenanceMailClient();

    bool envoyer();

signals:
    void succes();
    void echec(const QString &message);

private slots:
    void surConnexion();
    void surChiffrement();
    void surDeconnexion();
    void surDonnees();
    void surDelai();

private:
    enum Etat {
        AttenteConnexion,
        AttenteGreeting,
        AttenteEhlo,
        AttenteStartTls,
        AttenteChiffrement,
        AttenteAuthLogin,
        AttenteAuthPassword,
        AttenteAuthentification,
        AttenteMailFrom,
        AttenteRcptTo,
        AttenteData,
        AttenteFinData,
        AttenteQuit,
        Termine
    };

    void envoyerCommande(const QByteArray &commande);
    void traiterReponse(int code, const QString &texte);
    void surErreurSocket(QAbstractSocket::SocketError erreur);
    void surErreursSsl(const QList<QSslError> &erreurs);
    void terminer(const QString &message = QString());
    QByteArray construireMessage() const;
    QString erreurServeur(const QString &action, int code, const QString &texte) const;

    ReglagesMaintenanceMail m_reglages;
    QString m_sujet;
    QString m_corps;
    QSslSocket *m_socket;
    QTimer *m_minuterie;
    QByteArray m_message;
    QByteArray m_tampon;
    QString m_texteReponse;
    QString m_capacites;
    Etat m_etat;
    bool m_chiffre;
    bool m_accepte;
    bool m_termine;
    bool m_occupeEnvoi;

    static bool s_envoiEnCours;
};

// Boîte de dialogue créée en code, sans modifier le fichier .ui.
class MaintenanceMailDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MaintenanceMailDialog(QWidget *parent = nullptr);
    ~MaintenanceMailDialog();

private slots:
    void tester();
    void enregistrer();
    void resultatEnvoi(bool succes, const QString &message);

private:
    ReglagesMaintenanceMail reglagesSaisis() const;
    bool validerReglages(ReglagesMaintenanceMail &reglages, QString &erreur) const;
    void afficherStatut(const QString &message, const QString &couleur);

    QLineEdit *m_serveur;
    QSpinBox *m_port;
    QLineEdit *m_utilisateur;
    QLineEdit *m_motDePasse;
    QLineEdit *m_expediteur;
    QLineEdit *m_destinataire;
    QCheckBox *m_automatique;
    QLabel *m_statut;
    QPushButton *m_boutonTest;
    QPointer<MaintenanceMailClient> m_client;
};

bool adresseMaintenanceMailValide(const QString &adresse);
QString cleNotificationMaintenance(const Vehicule &vehicule);
QString sujetAlerteMaintenance(int nombre);
QString corpsAlerteMaintenance(const QList<Vehicule> &vehicules);


#endif // VEHICULE_H