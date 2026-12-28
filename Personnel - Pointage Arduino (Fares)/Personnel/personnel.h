#ifndef PERSONNEL_H
#define PERSONNEL_H

// =====================================================================
//  SMART FIRE STATION - Module 1 : Gestion du personnel
//  UN SEUL fichier d'en-tête (.h) : personnel.h
//  UN SEUL fichier d'implémentation (.cpp) : personnel.cpp
//  + main.cpp
//
//  Contenu :
//    1. Connection      : connexion unique à Oracle (Singleton, ODBC)
//    2. Personnel       : entité + CRUD + métiers + contrôle de saisie (couche MODELE, tout le SQL)
//    3. PersonnelModel  : modèle d'affichage du tableau (couleurs, formats)
//    4. PieChartWidget  : diagramme circulaire des statistiques
//    5. MainWindow      : interface (couche VUE, aucune requête SQL)
// =====================================================================

#include <QByteArray>
#include <QList>
#include <QMainWindow>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "pointage.h"

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QModelIndex;
class QPushButton;
class QSerialPort;
class QStackedWidget;
class QTableView;

// ---------------------------------------------------------------------
//  1. Connexion : une seule connexion Oracle (ODBC) pour toute l'application
// ---------------------------------------------------------------------
class Connection
{
public:
    static Connection &createInstance();
    bool createConnection();

private:
    Connection();
    ~Connection();
    Connection(const Connection &) = delete;
    Connection &operator=(const Connection &) = delete;

    QSqlDatabase db;
};

// ---------------------------------------------------------------------
//  2. Entité Personnel
//     Toutes les requêtes SQL sont ici (jamais derrière un bouton).
//     Les requêtes sont préparées (prepare / bindValue / exec).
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
    bool modifier() const;                                  // Update (mot de passe / réponse inchangés si vides)
    static bool supprimer(int id);                          // Delete
    static QSqlQueryModel *afficher(const QString &recherche = QString(), int tri = 0); // Read
    static bool trouver(int id, Personnel &resultat);       // Lire un membre (remplir le formulaire)

    // ----- Métiers avancés : authentification et mot de passe oublié -----
    static bool authentifier(const QString &email, const QString &motDePasse, Personnel &connecte);
    static QString questionDe(const QString &email);        // question secrète du compte ("" si inconnu)
    static bool reinitialiserMotDePasse(const QString &email, const QString &reponse,
                                        const QString &nouveauMotDePasse);

    // ----- Métier avancé : gestion des accès par rôle -----
    // Chaque rôle a certains droits. Le Responsable RH en a plus qu'un simple pompier.
    enum Droit { VoirPersonnel, GererPersonnel, ExporterPdf, AttribuerRoles, GererAdmins, GererVehicules, NbDroits };
    static bool autorise(const QString &role, int droit);   // ce rôle a-t-il ce droit ?
    static QString libelleDroit(int droit);                 // texte affiché pour un droit

    // ----- Statistiques : nombre de membres pour chaque grade (même ordre que grades()) -----
    static QList<int> statistiquesParGrade();

    // ----- Contrôle de saisie -----
    static bool nomValide(const QString &texte);
    static bool telephoneValide(const QString &texte);
    static bool emailValide(const QString &texte);
    static bool motDePasseValide(const QString &texte);     // 6 caractères min., au moins une lettre et un chiffre
    static bool codeBadgeValide(const QString &texte);      // vide ou 1 à 6 chiffres

    // ----- Outils -----
    static QString hacher(const QString &texte);            // SHA-256 (le mot de passe n'est jamais stocké en clair)
    static QString normaliser(const QString &reponse);      // réponse secrète : sans espaces ni majuscules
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
//  3. Modèle d'affichage du tableau : ID "P001", téléphone "22 000 111",
//     disponibilité colorée. Les données viennent de Personnel::afficher().
// ---------------------------------------------------------------------
class PersonnelModel : public QSqlQueryModel
{
public:
    explicit PersonnelModel(QObject *parent = nullptr) : QSqlQueryModel(parent) {}
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};

// ---------------------------------------------------------------------
//  4. Diagramme circulaire (statistiques par grade)
// ---------------------------------------------------------------------
class PieChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PieChartWidget(QWidget *parent = nullptr);
    void setData(const QStringList &labels, const QList<int> &values);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QList<int> m_values;
};

// ---------------------------------------------------------------------
//  5. Fenêtre principale (couche VUE) : aucune requête SQL ici,
//     tout passe par la classe Personnel.
// ---------------------------------------------------------------------
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool connexion();                       // dialogue d'authentification (avant d'afficher la fenêtre)

protected:
    void changeEvent(QEvent *event) override;   // rafraichit la vue quand la fenetre reprend le focus

private slots:
    void ajouterPersonnel();                // prépare le formulaire pour un nouveau membre
    void modifierPersonnel();               // charge le membre sélectionné dans le formulaire
    void supprimerPersonnel();
    void enregistrer();                     // valide le formulaire : INSERT ou UPDATE
    void viderFormulaire();
    void rechercher();
    void trier();
    void exporterPdf();
    void deconnecter();                     // retour à l'écran d'authentification
    void quitter();
    void rafraichir();
    void afficherDroits();                  // tableau des droits de chaque rôle

    // ----- Pointage Arduino (QSerialPort) -----
    void afficherPagePersonnel();
    void afficherPagePointage();
    void rafraichirPortsSerie();
    void basculerConnexionArduino();
    void lireDonneesSerie();
    void gererErreurSerie();
    void rafraichirHistoriquePointage();
    void simulerScanManuel();

private:
    void construireInterface();
    void construirePagePointage(QWidget *pagePointage);
    void traiterTrameSerie(const QString &ligne);
    void afficherResultatPointage(const PointageResultat &resultat);
    // Etat visuel de la liaison serie, centralise pour eviter la duplication
    // (bouton Connecter / Deconnecter, choix du port, libelle de statut colore).
    void mettreAJourEtatArduino(bool connecte, const QString &portName = QString(),
                                const QString &erreur = QString());
    void motDePasseOublie(QWidget *parent);
    bool lireFormulaire(Personnel &p, bool modification);
    int idSelectionne() const;              // ID de la ligne sélectionnée (0 si aucune)
    void mettreAJourStatistiques();
    bool droit(int numero) const;           // le rôle de l'utilisateur connecté a-t-il ce droit ?
    void appliquerDroits();                 // active / désactive les boutons selon le rôle

    QSqlQueryModel *m_model;
    Personnel m_utilisateur;
    int m_idEdition;                        // 0 = nouveau membre, sinon id du membre en modification
    int m_tri;                              // critère de tri appliqué (0 = ID, 1 = grade, 2 = disponibilité, 3 = nom)
    QString m_roleEdition;                  // rôle du membre en cours de modification (avant changement)

    // Barre latérale et navigation
    QStackedWidget *m_pages;
    QPushButton *m_btnNavPersonnel;
    QPushButton *m_btnNavPointage;
    QLabel *m_labelRole;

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

    // Boutons (désactivés selon le rôle)
    QPushButton *m_btnAjouter;
    QPushButton *m_btnModifier;
    QPushButton *m_btnSupprimer;
    QPushButton *m_btnExport;
    QPushButton *m_btnEnregistrer;
    QLabel *m_labelDroits;

    // Statistiques
    PieChartWidget *m_graphique;
    QLabel *m_labelTotal;

    // Pointage Arduino (série + affichage)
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

#endif // PERSONNEL_H
