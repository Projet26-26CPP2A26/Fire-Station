#pragma once
// ===== databasemanager =====

#include <QSqlDatabase>
#include <QWidget>

class DatabaseManager
{
public:
    static bool connectInteractive(QWidget *parent);
    static bool isConnected();
    static QSqlDatabase database();
    static void close();
private:
    static QSqlDatabase s_db;
    static bool s_connected;
};

// ===== styleutils =====

#include <QList>
#include <QStyle>
#include <QWidget>

// Les propriétés class="..." (ex : class="btnPrimary") ne sont prises en compte par style.qss
// qu'après un "re-polish" : on demande au style de se réappliquer sur chaque widget.
inline void repolish(QWidget *fenetre)
{
    QList<QWidget *> widgets = fenetre->findChildren<QWidget *>();
    for (int i = 0; i < widgets.size(); i++) {
        widgets[i]->style()->unpolish(widgets[i]);
        widgets[i]->style()->polish(widgets[i]);
    }
    fenetre->style()->unpolish(fenetre);
    fenetre->style()->polish(fenetre);
}


// ===== pdfexport =====

#include <QList>
#include <QString>
#include <QStringList>

// Crée un fichier PDF contenant un titre et un tableau. Retourne true si le fichier est créé.
bool creerPdfTableau(const QString &chemin, const QString &titre,
                     const QStringList &entetes, const QList<QStringList> &lignes);


// ===== vehicule =====

#include <QDate>
#include <QString>
#include <QStringList>

// Entité "Véhicule" (Module 2 : Gestion des véhicules)
class Vehicule
{
public:
    Vehicule();
    Vehicule(const QString &id, const QString &immatriculation, const QString &type,
             const QString &modele, const QString &etat, const QString &disponibilite,
             const QDate &dateMaintenance);

    // Getters
    QString id() const { return m_id; }
    QString immatriculation() const { return m_immatriculation; }
    QString type() const { return m_type; }
    QString modele() const { return m_modele; }
    QString etat() const { return m_etat; }
    QString disponibilite() const { return m_disponibilite; }
    QDate dateMaintenance() const { return m_dateMaintenance; }

    // Setters
    void setId(const QString &v) { m_id = v; }
    void setImmatriculation(const QString &v) { m_immatriculation = v; }
    void setType(const QString &v) { m_type = v; }
    void setModele(const QString &v) { m_modele = v; }
    void setEtat(const QString &v) { m_etat = v; }
    void setDisponibilite(const QString &v) { m_disponibilite = v; }
    void setDateMaintenance(const QDate &v) { m_dateMaintenance = v; }

    // Vrai si la maintenance est prévue dans les 30 prochains jours (ou déjà dépassée)
    bool maintenanceProche() const;

    // Listes de valeurs autorisées
    static QStringList types();
    static QStringList etats();
    static QStringList disponibilites();
    static QStringList typesPourIntervention(const QString &intervention);

private:
    QString m_id;
    QString m_immatriculation;
    QString m_type;
    QString m_modele;
    QString m_etat;
    QString m_disponibilite;
    QDate m_dateMaintenance;
};


// ===== piechartwidget =====
#include <QWidget>
#include <QStringList>
#include <QList>
class PieChartWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PieChartWidget(const QString &centerLabel, QWidget *parent = 0);
    void setData(const QStringList &labels, const QList<int> &values);
protected:
    void paintEvent(QPaintEvent *event);
private:
    QString m_centerLabel;
    QStringList m_labels;
    QList<int> m_values;
};

// ===== statsdialog =====

#include <QDialog>
#include <QList>
#include <QString>
#include <QStringList>

class QComboBox;
class QGridLayout;

// Un critère de statistique. Exemple : nom = "Grade",
// etiquettes = Capitaine, Sergent...  et valeurs = 1, 2...
struct StatCritere
{
    QString nom;
    QStringList etiquettes;
    QList<int> valeurs;
};

// Compte, pour chaque valeur possible, combien de fois elle apparaît dans 'reelles'
StatCritere compterParValeur(const QString &nom, const QStringList &possibles,
                             const QStringList &reelles);

// Fenêtre de statistiques graphiques avec diagramme circulaire (donut) et pourcentages
class StatsDialog : public QDialog
{
    Q_OBJECT
public:
    StatsDialog(const QString &titre, const QList<StatCritere> &criteres, QWidget *parent = 0);

private slots:
    void afficherCritere(int index);

private:
    QList<StatCritere> m_criteres;
    QComboBox *m_combo;
    QGridLayout *m_grille;
};


// ===== personnel (dashboard) =====

#include <QString>

// Ligne lue en base pour le Dashboard et la détection de surcharge.
// La charge opérationnelle reprend la règle du module Véhicules :
// chaque mission en cours = 20 %, maximum 100 %.
struct PersonnelDashboard
{
    QString id;             // "P001"
    QString nomComplet;
    QString grade;
    QString disponibilite;
    int missionsEnCours;
    int charge() const { int c = missionsEnCours * 20; return c > 100 ? 100 : c; }
};


// ===== gsmartfirestation =====

#include <QColor>
#include <QList>
#include <QMainWindow>


class QLabel;
class QProgressBar;
class QTableWidget;
class QTableWidgetItem;
class QLineEdit;
class QComboBox;
class QGroupBox;
class QWidget;
class QDateEdit;
class PieChartWidget;
class PersonnelPage;    // module Personnel intégré (personnel.h)
class PointagePage;     // page Registre de présence (pointage Arduino)

QT_BEGIN_NAMESPACE
namespace Ui {
class GSmartFireStation;
}
QT_END_NAMESPACE

// Fenêtre principale (G = Gestion). UN SEUL fichier .ui : les vues sont les pages
// d'un QStackedWidget (page 0 = Dashboard, 1 = Personnel, 2 = Véhicules, 3 = Pointage).
//
// Intégration :
//   - le module Véhicules vient du projet Vehicules_min (inchangé) ;
//   - le module Personnel est la page de votre camarade (personnel.h / personnel.cpp),
//     insérée à l'index 1 ; sa connexion Oracle utilise DatabaseManager (partagée) ;
//   - le pointage Arduino (QSerialPort) est la page "Registre de présence" (index 3).
class GSmartFireStation : public QMainWindow
{
    Q_OBJECT

public:
    GSmartFireStation(QWidget *parent = 0);
    ~GSmartFireStation();

    // Connexion Oracle + authentification + chargement des données.
    // Retourne false si l'utilisateur annule l'authentification (l'application se ferme).
    bool demarrer();

private slots:
    // ----- Navigation entre les pages -----
    void on_btnNavDashboard_clicked();
    void on_btnNavPersonnel_clicked();
    void on_btnNavVehicules_clicked();
    void on_btnNavPointage_clicked();
    void on_btnGererPersonnel_clicked();
    void on_btnGererVehicules_clicked();
    void on_btnRetourVehicule_clicked();
    void on_btnQuitter_clicked();
    void on_btnVoirStats_clicked();

    // ----- Détection de surcharge (Dashboard) -----
    void on_spinSeuil_valueChanged(int valeur);
    void on_btnDetailsSurcharge_clicked();

    // ----- Module Véhicules (slots créés automatiquement par le nom on_<objet>_<signal>) -----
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

private:
    // ----- Navigation + Dashboard -----
    void goToPage(int index);
    void chargerPersonnelDashboard();   // lit personnel + missions en cours (Oracle)
    void refreshDashboard();
    void refreshSurcharge();
    void majBarre(QProgressBar *barre, QLabel *label, int valeur, int total);
    void ajouterAlerte(const QString &texte, const QString &couleur);
    StatCritere statPersonnelParGrade();
    StatCritere statPersonnelParDispo();
    QList<PersonnelDashboard> m_personnelDashboard;
    PersonnelPage *m_personnelPage;
    PointagePage *m_pointagePage;

    // ----- Module Véhicules -----
    void setupVehicules();
    void chargerVehiculesExemple();
    void refreshVehiculesTable();
    void refreshVehiculePropose();
    void filtrerVehicules();
    int vehiculeSelectionne();
    QString prochainIdVehicule();
    bool doitEchangerVehicules(Vehicule a, Vehicule b, int critere);
    StatCritere statVehiculesParEtat();
    StatCritere statVehiculesParDispo();
    QList<Vehicule> m_vehicules;
    int m_vehiculePropose; // numéro du véhicule proposé pour la mission (-1 = aucun)
    QLineEdit *m_vehicleImmat;
    QComboBox *m_vehicleType;
    QLineEdit *m_vehicleModele;
    QComboBox *m_vehicleEtat;
    QComboBox *m_vehicleDispo;
    QDateEdit *m_vehicleDate;
    QLabel *m_vehicleId;
    QGroupBox *m_formVehicule;
    int m_vehiculeEditIndex;
    QWidget *m_vehiculeStatsChart;

    // ----- Outils communs -----
    QTableWidgetItem *creerItem(const QString &texte, const QColor &couleur, bool gras);
    void setLabelClass(QLabel *label, const QString &classe);
    void exporterTableauPdf(QTableWidget *table, const QString &titre, const QString &nomFichier);

    Ui::GSmartFireStation *ui;
};




// ===================== MODULE PERSONNEL (integrated) =====================


// =====================================================================
//  SMART FIRE STATION - Module 1 : Gestion du personnel
//  Partie fusionnee dans gsmartfirestation.h / gsmartfirestation.cpp
//
//  Contenu :
//    1. Personnel        : entite + CRUD + metiers + controle de saisie (couche MODELE, tout le SQL)
//    2. PersonnelModel   : modele d'affichage du tableau (couleurs, formats)
//    3. PersonnelPieChart: diagramme circulaire des statistiques
//    4. PersonnelPage    : interface (couche VUE, aucune requete SQL),
//                          page inseree dans le QStackedWidget de GSmartFireStation (index 1)
//    5. Pointage / PointageModel / PointagePage : registre de presence Arduino
//                          (clavier 4x4 -> serie -> UPDATE PERSONNEL), page index 3
//
//  La connexion Oracle est fournie par DatabaseManager (gsmartfirestation.h),
//  partagee avec les modules Vehicules et Dashboard : une seule connexion
//  (connexion Qt par defaut) pour toute l'application.
// =====================================================================

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QString>
#include <QStringList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QModelIndex;
class QPushButton;
class QSerialPort;
class QTableView;

// ---------------------------------------------------------------------
//  1. Entite Personnel
//     Toutes les requetes SQL sont ici (jamais derriere un bouton).
//     Les requetes sont preparees (prepare / bindValue / exec).
// ---------------------------------------------------------------------
class Personnel
{
public:
    Personnel();
    Personnel(int id, const QString &nom, const QString &prenom, const QString &grade,
              const QString &poste, const QString &telephone, const QString &email,
              const QString &motDePasse, const QString &questionSecrete,
              const QString &reponseSecrete, const QString &disponibilite,
              const QString &role = QString(), const QString &codeBadge = QString());

    // ----- Getters -----
    int id() const { return m_id; }
    QString nom() const { return m_nom; }
    QString prenom() const { return m_prenom; }
    QString grade() const { return m_grade; }
    QString poste() const { return m_poste; }
    QString telephone() const { return m_telephone; }
    QString email() const { return m_email; }
    QString motDePasse() const { return m_motDePasse; }
    QString questionSecrete() const { return m_questionSecrete; }
    QString reponseSecrete() const { return m_reponseSecrete; }
    QString disponibilite() const { return m_disponibilite; }
    QString role() const { return m_role; }
    QString codeBadge() const { return m_codeBadge; }
    QString nomComplet() const { return m_prenom + " " + m_nom; }

    // ----- Setters -----
    void setId(int v) { m_id = v; }
    void setNom(const QString &v) { m_nom = v; }
    void setPrenom(const QString &v) { m_prenom = v; }
    void setGrade(const QString &v) { m_grade = v; }
    void setPoste(const QString &v) { m_poste = v; }
    void setTelephone(const QString &v) { m_telephone = v; }
    void setEmail(const QString &v) { m_email = v; }
    void setMotDePasse(const QString &v) { m_motDePasse = v; }
    void setQuestionSecrete(const QString &v) { m_questionSecrete = v; }
    void setReponseSecrete(const QString &v) { m_reponseSecrete = v; }
    void setDisponibilite(const QString &v) { m_disponibilite = v; }
    void setRole(const QString &v) { m_role = v; }
    void setCodeBadge(const QString &v) { m_codeBadge = v; }

    // ----- CRUD -----
    bool ajouter() const;                                   // Create
    bool modifier() const;                                  // Update (mot de passe / reponse inchanges si vides)
    static bool supprimer(int id);                          // Delete
    static QSqlQueryModel *afficher(const QString &recherche = QString(), int tri = 0); // Read
    static bool trouver(int id, Personnel &resultat);       // Lire un membre (remplir le formulaire)

    // ----- Metiers avances : authentification et mot de passe oublie -----
    static bool authentifier(const QString &email, const QString &motDePasse, Personnel &connecte);
    static QString questionDe(const QString &email);        // question secrete du compte ("" si inconnu)
    static bool reinitialiserMotDePasse(const QString &email, const QString &reponse,
                                        const QString &nouveauMotDePasse);

    // ----- Metier avance : gestion des acces par role -----
    // Chaque role a certains droits. Le Responsable RH en a plus qu'un simple pompier.
    enum Droit { VoirPersonnel, GererPersonnel, ExporterPdf, AttribuerRoles, GererAdmins, GererVehicules, NbDroits };
    static bool autorise(const QString &role, int droit);   // ce role a-t-il ce droit ?
    static QString libelleDroit(int droit);                 // texte affiche pour un droit

    // ----- Statistiques : nombre de membres pour chaque grade (meme ordre que grades()) -----
    static QList<int> statistiquesParGrade();

    // ----- Controle de saisie -----
    static bool nomValide(const QString &texte);
    static bool telephoneValide(const QString &texte);
    static bool emailValide(const QString &texte);
    static bool motDePasseValide(const QString &texte);     // 6 caracteres min., au moins une lettre et un chiffre
    static bool codeBadgeValide(const QString &texte);      // vide ou 1 a 6 chiffres

    // ----- Outils -----
    static QString hacher(const QString &texte);            // SHA-256 (le mot de passe n'est jamais stocke en clair)
    static QString normaliser(const QString &reponse);      // reponse secrete : sans espaces ni majuscules
    static QString derniereErreur();                        // dernier message d'erreur SQL
    static bool colonneBadgeDisponible();                   // true si PERSONNEL.CODE_BADGE existe en base

    // ----- Listes de valeurs -----
    static QStringList grades();
    static QStringList postes();
    static QStringList disponibilites();
    static QStringList questions();
    static QStringList roles();

private:
    int m_id;
    QString m_nom;
    QString m_prenom;
    QString m_grade;
    QString m_poste;
    QString m_telephone;
    QString m_email;
    QString m_motDePasse;
    QString m_questionSecrete;
    QString m_reponseSecrete;
    QString m_disponibilite;
    QString m_role;
    QString m_codeBadge;
};

// ---------------------------------------------------------------------
//  2. Modele d'affichage du tableau : ID "P001", telephone "22 000 111",
//     disponibilite coloree. Les donnees viennent de Personnel::afficher().
// ---------------------------------------------------------------------
class PersonnelModel : public QSqlQueryModel
{
public:
    explicit PersonnelModel(QObject *parent = nullptr) : QSqlQueryModel(parent) {}
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};

// ---------------------------------------------------------------------
//  3. Diagramme circulaire (statistiques par grade)
// ---------------------------------------------------------------------
class PersonnelPieChart : public QWidget
{
    Q_OBJECT

public:
    explicit PersonnelPieChart(QWidget *parent = nullptr);
    void setData(const QStringList &labels, const QList<int> &values);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QList<int> m_values;
};

// ---------------------------------------------------------------------
//  4. Page "Gestion du personnel" (couche VUE) : aucune requete SQL ici,
//     tout passe par la classe Personnel. Inseree dans le QStackedWidget
//     de GSmartFireStation (page 1).
// ---------------------------------------------------------------------
class PersonnelPage : public QWidget
{
    Q_OBJECT

public:
    explicit PersonnelPage(QWidget *parent = nullptr);
    ~PersonnelPage();

    bool connexion();                       // dialogue d'authentification (avant d'afficher la fenetre)
    Personnel utilisateurConnecte() const { return m_utilisateur; }

public slots:
    void rafraichir();                      // recharge le tableau + les statistiques (appele apres connexion)

protected:
    void changeEvent(QEvent *event) override;   // rafraichit la vue quand la fenetre reprend le focus

private slots:
    void ajouterPersonnel();                // prepare le formulaire pour un nouveau membre
    void modifierPersonnel();               // charge le membre selectionne dans le formulaire
    void supprimerPersonnel();
    void enregistrer();                     // valide le formulaire : INSERT ou UPDATE
    void viderFormulaire();
    void rechercher();
    void trier();
    void exporterPdf();
    void afficherDroits();                  // tableau des droits de chaque role

private:
    void construireInterface();
    void motDePasseOublie(QWidget *parent);
    bool lireFormulaire(Personnel &p, bool modification);
    int idSelectionne() const;              // ID de la ligne selectionnee (0 si aucune)
    void mettreAJourStatistiques();
    bool droit(int numero) const;           // le role de l'utilisateur connecte a-t-il ce droit ?
    void appliquerDroits();                 // active / desactive les boutons selon le role
    void showMessage(const QString &texte, int duree = 0);   // relaie vers la barre d'etat de la fenetre principale
    void clearMessage();

    QSqlQueryModel *m_model;
    Personnel m_utilisateur;
    int m_idEdition;                        // 0 = nouveau membre, sinon id du membre en modification
    int m_tri;                              // critere de tri applique (0 = ID, 1 = grade, 2 = disponibilite, 3 = nom)
    QString m_roleEdition;                  // role du membre en cours de modification (avant changement)

    // Recherche, tri, tableau
    QLineEdit *m_recherche;
    QComboBox *m_comboTri;
    QTableView *m_table;

    // Formulaire
    QGroupBox *m_formulaire;
    QLabel *m_labelId;
    QLineEdit *m_nom;
    QLineEdit *m_prenom;
    QLineEdit *m_telephone;
    QLineEdit *m_email;
    QLineEdit *m_motDePasse;
    QLineEdit *m_reponse;
    QComboBox *m_grade;
    QComboBox *m_poste;
    QComboBox *m_disponibilite;
    QComboBox *m_question;
    QComboBox *m_role;
    QLineEdit *m_codeBadge;

    // Boutons (desactives selon le role)
    QPushButton *m_btnAjouter;
    QPushButton *m_btnModifier;
    QPushButton *m_btnSupprimer;
    QPushButton *m_btnExport;
    QPushButton *m_btnEnregistrer;
    QLabel *m_labelDroits;

    // Statistiques
    PersonnelPieChart *m_graphique;
    QLabel *m_labelTotal;
};

// =====================================================================
//  MODULE POINTAGE (registre de presence : Arduino -> Qt -> Oracle)
//  Pont entre la borne Arduino (clavier 4x4) et la base Oracle.
//
//  Repartition des responsabilites :
//    - Arduino_Pointage.ino : lit le clavier et envoie "ID:<code>\n" ;
//    - Pointage             : valide la trame, applique la regle metier
//                             ENTREE / SORTIE et ecrit dans Oracle ;
//    - PointagePage         : recoit le signal QSerialPort::readyRead,
//                             appelle ce module et affiche le resultat.
//
//  Aucune dependance aux widgets dans la classe Pointage : toute la logique
//  est testable separement de l'interface.
// =====================================================================
struct PointageResultat {
    enum Statut {
        Succes,
        IdInconnu,
        TrameInvalide,
        ErreurBase
    };

    Statut statut = ErreurBase;
    int idPersonnel = 0;
    QString codeBadge;
    QString nomComplet;
    QString grade;
    QString poste;
    QString sens;          // "ENTREE" ou "SORTIE"
    QDateTime dateHeure;
    QString messageErreur;
};

class PointageModel : public QSqlQueryModel
{
public:
    explicit PointageModel(QObject *parent = nullptr) : QSqlQueryModel(parent) {}
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};

class Pointage
{
public:
    // ----- Decoupage et validation des trames serie (Arduino -> Qt) -----
    static QStringList decouperTrames(QByteArray &tampon);
    static bool estTrameId(const QString &ligne);
    static bool extraireCodeBadge(const QString &ligne, QString &codeOut);

    // ----- Regle metier d'alternance -----
    static QString calculerProchainSens(const QString &dernierSensAujourdhui);
    static QString libelleSens(const QString &sens);

    // ----- Operations Oracle (colonnes PERSONNEL : CODE_BADGE, DERNIER_POINTAGE, DERNIER_SENS) -----
    static bool schemaPret(QString *details = nullptr,
                           const QSqlDatabase &db = QSqlDatabase::database());
    static bool enregistrerPointage(const QString &codeBadge,
                                    PointageResultat &resultat,
                                    const QSqlDatabase &db = QSqlDatabase::database());
    static QSqlQueryModel *afficherHistorique(bool aujourdhuiSeulement = false,
                                              const QSqlDatabase &db = QSqlDatabase::database());
    static QString derniereErreur();
};

// ---------------------------------------------------------------------
//  Page "Registre de presence" (couche VUE du pointage) : liaison serie
//  QSerialPort (lecture seule) + affichage du dernier scan + historique.
//  Inseree dans le QStackedWidget de GSmartFireStation (page 3).
// ---------------------------------------------------------------------
class PointagePage : public QWidget
{
    Q_OBJECT

public:
    explicit PointagePage(QWidget *parent = nullptr);
    ~PointagePage();

public slots:
    void rafraichir();                      // ports serie + historique (appele a l'affichage de la page)

protected:
    void changeEvent(QEvent *event) override;

private slots:
    void rafraichirPortsSerie();
    void basculerConnexionArduino();
    void lireDonneesSerie();
    void gererErreurSerie();
    void rafraichirHistoriquePointage();
    void simulerScanManuel();

private:
    void construireInterface();
    void traiterTrameSerie(const QString &ligne);
    void afficherResultatPointage(const PointageResultat &resultat);
    // Etat visuel de la liaison serie (bouton Connecter / Deconnecter, libelle de statut colore).
    void mettreAJourEtatArduino(bool connecte, const QString &portName = QString(),
                                const QString &erreur = QString());
    void showMessage(const QString &texte, int duree = 0);
    void clearMessage();

    // Pointage Arduino (serie + affichage)
    QSerialPort *m_serial;
    QByteArray m_serialBuffer;
    QComboBox *m_comboPorts;
    QPushButton *m_btnRefreshPorts;
    QPushButton *m_btnConnecterArduino;
    QLabel *m_labelEtatArduino;
    QLabel *m_labelResultatScan;
    QLabel *m_labelDetailsScan;
    QLineEdit *m_inputTestId;
    QCheckBox *m_chkAujourdhui;
    QTableView *m_tablePointage;
    QSqlQueryModel *m_modelPointage;
};
