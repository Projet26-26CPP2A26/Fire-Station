#ifndef PERSONNEL_H
#define PERSONNEL_H

// =====================================================================
//  SMART FIRE STATION - Module 1 : Gestion du personnel (Fares)
//  Adapted to use centralized DatabaseManager & embedded PersonnelWidget
//  while preserving ALL original business logic, RBAC, SHA-256 auth,
//  PDF export, grade statistics, and badge field.
// =====================================================================

#include <QList>
#include <QSqlQueryModel>
#include <QString>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QDialog;
class QGroupBox;
class QLabel;
class QLineEdit;
class QModelIndex;
class QProgressBar;
class QPushButton;
class QTableView;
class PointageWidget;
class VehiculeDonutWidget;

// ---------------------------------------------------------------------
//  1. Entité Personnel (Couche Modèle : tout le SQL via DatabaseManager)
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
    QString nomComplet() const { return m_prenom + QStringLiteral(" ") + m_nom; }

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
    bool ajouter() const;
    bool modifier() const;
    static bool supprimer(int id);
    static QSqlQueryModel *afficher(const QString &recherche = QString(), int tri = 0);
    static bool trouver(int id, Personnel &resultat);

    // ----- Métiers avancés : authentification et mot de passe oublié -----
    static bool authentifier(const QString &email, const QString &motDePasse, Personnel &connecte);
    static QString questionDe(const QString &email);
    static bool reinitialiserMotDePasse(const QString &email, const QString &reponse,
                                        const QString &nouveauMotDePasse);

    // ----- Métier avancé : gestion des accès par rôle -----
    enum Droit {
        VoirPersonnel,
        GererPersonnel,
        ExporterPdf,
        AttribuerRoles,
        GererAdmins,
        GererVehicules,
        NbDroits
    };
    static bool autorise(const QString &role, int droit);
    static QString libelleDroit(int droit);

    // ----- Statistiques : nombre de membres pour chaque grade / disponibilité -----
    static QList<int> statistiquesParGrade();
    static void statistiquesDisponibilite(int &disponibles, int &enMission, int &autres, int &total);

    // ----- Contrôle de saisie -----
    static bool nomValide(const QString &texte);
    static bool telephoneValide(const QString &texte);
    static bool emailValide(const QString &texte);
    static bool motDePasseValide(const QString &texte);
    static bool codeBadgeValide(const QString &texte);

    // ----- Outils -----
    static QString hacher(const QString &texte);
    static QString normaliser(const QString &reponse);
    static QString derniereErreur();
    static bool colonneBadgeDisponible();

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
//  2. Modèle d'affichage du tableau
// ---------------------------------------------------------------------
class PersonnelModel : public QSqlQueryModel
{
public:
    explicit PersonnelModel(QObject *parent = nullptr) : QSqlQueryModel(parent) {}
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};

// ---------------------------------------------------------------------
//  3. Diagramme circulaire (statistiques par grade)
//     Renamed from PieChartWidget to avoid conflict with Vehicles donut
// ---------------------------------------------------------------------
class PersonnelPieChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PersonnelPieChartWidget(QWidget *parent = nullptr);
    void setData(const QStringList &labels, const QList<int> &values);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QList<int> m_values;
};

// ---------------------------------------------------------------------
//  4. Vue complète Personnel (embedded into SmartFireStationWindow)
// ---------------------------------------------------------------------
class PersonnelWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PersonnelWidget(QWidget *parent = nullptr);
    ~PersonnelWidget() override;

    void setCurrentUser(const Personnel &user);
    void refreshView();
    void afficherDroits();
    void ouvrirPointage();
    void receiveSharedBadgeFrame(const QString &frame);
    void setSharedSerialState(bool connected, const QString &port);

    // Standalone login dialog helper (returns true on authenticated user)
    static bool execLoginDialog(QWidget *parent, Personnel &authenticatedUser);
    static void execMotDePasseOublieDialog(QWidget *parent);

signals:
    void statusMessage(const QString &message, int timeoutMs = 5000);
    void personnelChanged();

private slots:
    void ajouterPersonnel();
    void modifierPersonnel();
    void supprimerPersonnel();
    void enregistrer();
    void viderFormulaire();
    void rechercher();
    void trier();
    void exporterPdf();
    void rafraichir();

private:
    void construireInterface();
    void ensurePointageDialog();
    bool lireFormulaire(Personnel &p, bool modification);
    int idSelectionne() const;
    void mettreAJourStatistiques();
    bool droit(int numero) const;
    void appliquerDroits();

    QSqlQueryModel *m_model;
    Personnel m_utilisateur;
    int m_idEdition;
    int m_tri;
    QString m_roleEdition;

    QLineEdit *m_recherche;
    QComboBox *m_comboTri;
    QTableView *m_table;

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

    QPushButton *m_btnAjouter;
    QPushButton *m_btnModifier;
    QPushButton *m_btnSupprimer;
    QPushButton *m_btnExport;
    QPushButton *m_btnPointage;
    QPushButton *m_btnEnregistrer;
    QLabel *m_labelDroits;

    // Vehicles-style statistics card
    VehiculeDonutWidget *m_graphique;
    QLabel *m_statDispoCount = nullptr;
    QLabel *m_statMissionCount = nullptr;
    QLabel *m_statOtherCount = nullptr;
    QProgressBar *m_statDispoBar = nullptr;
    QProgressBar *m_statMissionBar = nullptr;
    QProgressBar *m_statOtherBar = nullptr;
    QLabel *m_statAvailabilityValue = nullptr;

    // Pointage Arduino window (reused so USB serial stays connected when reopened)
    QDialog *m_pointageDialog = nullptr;
    PointageWidget *m_pointageWidget = nullptr;
};

#endif // PERSONNEL_H
