#include "personnel.h"
#include "databasemanager.h"
#include "donutchartwidget.h"
#include "pointage.h"

#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QDialog>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPdfWriter>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTableView>
#include <QTableWidget>
#include <QTextDocument>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>

static QString s_erreur; // dernier message d'erreur SQL

// =====================================================================
//  1. PERSONNEL (modèle : entité + SQL + métiers + contrôle de saisie)
// =====================================================================
Personnel::Personnel()
    : m_id(0)
{
}

Personnel::Personnel(int id, const QString &nom, const QString &prenom, const QString &grade,
                     const QString &poste, const QString &telephone, const QString &email,
                     const QString &motDePasse, const QString &questionSecrete,
                     const QString &reponseSecrete, const QString &disponibilite,
                     const QString &role, const QString &codeBadge)
    : m_id(id),
      m_nom(nom),
      m_prenom(prenom),
      m_grade(grade),
      m_poste(poste),
      m_telephone(telephone),
      m_email(email),
      m_motDePasse(motDePasse),
      m_questionSecrete(questionSecrete),
      m_reponseSecrete(reponseSecrete),
      m_disponibilite(disponibilite),
      m_role(role),
      m_codeBadge(codeBadge)
{
}

bool Personnel::ajouter() const
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    const bool avecBadge = colonneBadgeDisponible();
    QSqlQuery query(db);
    if (avecBadge) {
        query.prepare(QStringLiteral(
            "INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, "
            "mot_de_passe, question_secrete, reponse_secrete, disponibilite, role, code_badge) "
            "VALUES (:nom, :prenom, :grade, :poste, :telephone, :email, "
            ":mdp, :question, :reponse, :dispo, :role, :badge)"));
    } else {
        query.prepare(QStringLiteral(
            "INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, "
            "mot_de_passe, question_secrete, reponse_secrete, disponibilite, role) "
            "VALUES (:nom, :prenom, :grade, :poste, :telephone, :email, "
            ":mdp, :question, :reponse, :dispo, :role)"));
    }
    query.bindValue(QStringLiteral(":nom"), m_nom);
    query.bindValue(QStringLiteral(":prenom"), m_prenom);
    query.bindValue(QStringLiteral(":grade"), m_grade);
    query.bindValue(QStringLiteral(":poste"), m_poste);
    query.bindValue(QStringLiteral(":telephone"), m_telephone);
    query.bindValue(QStringLiteral(":email"), m_email);
    query.bindValue(QStringLiteral(":mdp"), hacher(m_motDePasse));
    query.bindValue(QStringLiteral(":question"), m_questionSecrete);
    query.bindValue(QStringLiteral(":reponse"), hacher(normaliser(m_reponseSecrete)));
    query.bindValue(QStringLiteral(":dispo"), m_disponibilite);
    query.bindValue(QStringLiteral(":role"), m_role);
    if (avecBadge) {
        const QString badge = m_codeBadge.trimmed();
        query.bindValue(QStringLiteral(":badge"),
                        badge.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(badge));
    }

    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur ajouter personnel :" << s_erreur;
        return false;
    }
    return true;
}

bool Personnel::modifier() const
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    const bool avecBadge = colonneBadgeDisponible();
    QString sql = QStringLiteral(
        "UPDATE personnel SET nom = :nom, prenom = :prenom, grade = :grade, poste = :poste, "
        "telephone = :telephone, email = :email, question_secrete = :question, "
        "disponibilite = :dispo, role = :role");
    if (avecBadge)
        sql += QStringLiteral(", code_badge = :badge");
    if (!m_motDePasse.isEmpty())
        sql += QStringLiteral(", mot_de_passe = :mdp");
    if (!m_reponseSecrete.isEmpty())
        sql += QStringLiteral(", reponse_secrete = :reponse");
    sql += QStringLiteral(" WHERE id_personnel = :id");

    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(QStringLiteral(":nom"), m_nom);
    query.bindValue(QStringLiteral(":prenom"), m_prenom);
    query.bindValue(QStringLiteral(":grade"), m_grade);
    query.bindValue(QStringLiteral(":poste"), m_poste);
    query.bindValue(QStringLiteral(":telephone"), m_telephone);
    query.bindValue(QStringLiteral(":email"), m_email);
    query.bindValue(QStringLiteral(":question"), m_questionSecrete);
    query.bindValue(QStringLiteral(":dispo"), m_disponibilite);
    query.bindValue(QStringLiteral(":role"), m_role);
    if (avecBadge) {
        const QString badge = m_codeBadge.trimmed();
        query.bindValue(QStringLiteral(":badge"),
                        badge.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(badge));
    }
    if (!m_motDePasse.isEmpty())
        query.bindValue(QStringLiteral(":mdp"), hacher(m_motDePasse));
    if (!m_reponseSecrete.isEmpty())
        query.bindValue(QStringLiteral(":reponse"), hacher(normaliser(m_reponseSecrete)));
    query.bindValue(QStringLiteral(":id"), m_id);

    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur modifier personnel :" << s_erreur;
        return false;
    }
    return true;
}

bool Personnel::supprimer(int id)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM personnel WHERE id_personnel = :id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur supprimer personnel :" << s_erreur;
        return false;
    }
    return true;
}

QSqlQueryModel *Personnel::afficher(const QString &recherche, int tri)
{
    PersonnelModel *model = new PersonnelModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return model;
    }

    const bool avecBadge = colonneBadgeDisponible();

    QString ordre = QStringLiteral("ORDER BY p.id_personnel");
    if (tri == 1)
        ordre = QStringLiteral(
            "ORDER BY CASE p.grade WHEN 'Colonel' THEN 1 WHEN 'Commandant' THEN 2 "
            "WHEN 'Capitaine' THEN 3 WHEN 'Lieutenant' THEN 4 WHEN 'Adjudant' THEN 5 "
            "WHEN 'Sergent' THEN 6 WHEN 'Caporal' THEN 7 ELSE 8 END, p.nom");
    else if (tri == 2)
        ordre = QStringLiteral(
            "ORDER BY CASE p.disponibilite WHEN 'Disponible' THEN 1 WHEN 'En mission' THEN 2 "
            "ELSE 3 END, p.nom");
    else if (tri == 3)
        ordre = QStringLiteral("ORDER BY LOWER(p.nom), LOWER(p.prenom)");

    const QString sql = avecBadge
        ? QStringLiteral(
              "SELECT p.id_personnel, p.nom, p.prenom, p.grade, p.poste, p.telephone, p.disponibilite, p.role, p.code_badge "
              "FROM personnel p "
              "WHERE LOWER(p.nom) LIKE :r1 OR LOWER(p.prenom) LIKE :r2 OR LOWER(NVL(p.grade,'')) LIKE :r3 "
              "OR TO_CHAR(p.id_personnel) LIKE :r4 "
              "OR LOWER('P' || LPAD(TO_CHAR(p.id_personnel), 3, '0')) LIKE :r5 "
              "OR LOWER(p.role) LIKE :r6 OR LOWER(NVL(p.code_badge, '')) LIKE :r7 ") + ordre
        : QStringLiteral(
              "SELECT p.id_personnel, p.nom, p.prenom, p.grade, p.poste, p.telephone, p.disponibilite, p.role "
              "FROM personnel p "
              "WHERE LOWER(p.nom) LIKE :r1 OR LOWER(p.prenom) LIKE :r2 OR LOWER(NVL(p.grade,'')) LIKE :r3 "
              "OR TO_CHAR(p.id_personnel) LIKE :r4 "
              "OR LOWER('P' || LPAD(TO_CHAR(p.id_personnel), 3, '0')) LIKE :r5 "
              "OR LOWER(p.role) LIKE :r6 ") + ordre;

    const QString motif = QStringLiteral("%") + recherche.trimmed().toLower() + QStringLiteral("%");
    QSqlQuery query(db);
    query.prepare(sql);
    query.bindValue(QStringLiteral(":r1"), motif);
    query.bindValue(QStringLiteral(":r2"), motif);
    query.bindValue(QStringLiteral(":r3"), motif);
    query.bindValue(QStringLiteral(":r4"), motif);
    query.bindValue(QStringLiteral(":r5"), motif);
    query.bindValue(QStringLiteral(":r6"), motif);
    if (avecBadge)
        query.bindValue(QStringLiteral(":r7"), motif);
    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur afficher personnel :" << s_erreur;
    }

    model->setQuery(std::move(query));
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Nom"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Prénom"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Grade"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Poste"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Téléphone"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Disponibilité"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Rôle"));
    if (avecBadge)
        model->setHeaderData(8, Qt::Horizontal, QObject::tr("Code badge"));
    return model;
}

bool Personnel::trouver(int id, Personnel &resultat)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    const bool avecBadge = colonneBadgeDisponible();
    QSqlQuery query(db);
    query.prepare(avecBadge
        ? QStringLiteral(
              "SELECT nom, prenom, grade, poste, telephone, email, question_secrete, disponibilite, role, code_badge "
              "FROM personnel WHERE id_personnel = :id")
        : QStringLiteral(
              "SELECT nom, prenom, grade, poste, telephone, email, question_secrete, disponibilite, role "
              "FROM personnel WHERE id_personnel = :id"));
    query.bindValue(QStringLiteral(":id"), id);
    if (!query.exec() || !query.next()) {
        s_erreur = query.lastError().text();
        return false;
    }
    const QString badge = avecBadge ? query.value(9).toString() : QString();
    resultat = Personnel(id, query.value(0).toString(), query.value(1).toString(),
                         query.value(2).toString(), query.value(3).toString(),
                         query.value(4).toString(), query.value(5).toString(),
                         QString(), query.value(6).toString(), QString(),
                         query.value(7).toString(), query.value(8).toString(), badge);
    return true;
}

bool Personnel::authentifier(const QString &email, const QString &motDePasse, Personnel &connecte)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "SELECT id_personnel, nom, prenom, grade, poste, email, role FROM personnel "
        "WHERE LOWER(email) = :email AND mot_de_passe = :mdp"));
    query.bindValue(QStringLiteral(":email"), email.trimmed().toLower());
    query.bindValue(QStringLiteral(":mdp"), hacher(motDePasse));
    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur authentifier :" << s_erreur;
        return false;
    }
    if (!query.next())
        return false;
    connecte.setId(query.value(0).toInt());
    connecte.setNom(query.value(1).toString());
    connecte.setPrenom(query.value(2).toString());
    connecte.setGrade(query.value(3).toString());
    connecte.setPoste(query.value(4).toString());
    connecte.setEmail(query.value(5).toString());
    connecte.setRole(query.value(6).toString());
    return true;
}

QString Personnel::questionDe(const QString &email)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return QString();

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT question_secrete FROM personnel WHERE LOWER(email) = :email"));
    query.bindValue(QStringLiteral(":email"), email.trimmed().toLower());
    if (query.exec() && query.next())
        return query.value(0).toString();
    return QString();
}

bool Personnel::reinitialiserMotDePasse(const QString &email, const QString &reponse,
                                        const QString &nouveauMotDePasse)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_erreur = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE personnel SET mot_de_passe = :mdp "
        "WHERE LOWER(email) = :email AND reponse_secrete = :reponse"));
    query.bindValue(QStringLiteral(":mdp"), hacher(nouveauMotDePasse));
    query.bindValue(QStringLiteral(":email"), email.trimmed().toLower());
    query.bindValue(QStringLiteral(":reponse"), hacher(normaliser(reponse)));
    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur reinitialiser :" << s_erreur;
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool Personnel::autorise(const QString &role, int droit)
{
    if (role == QStringLiteral("Administrateur"))
        return true;
    if (droit == VoirPersonnel)
        return true;
    if (role == QStringLiteral("Ressources humaines"))
        return droit == GererPersonnel || droit == ExporterPdf || droit == AttribuerRoles;
    if (role == QStringLiteral("Chef de garde"))
        return droit == GererVehicules;
    return false;
}

QString Personnel::libelleDroit(int droit)
{
    switch (droit) {
    case VoirPersonnel:   return QStringLiteral("Consulter la liste du personnel");
    case GererPersonnel:  return QStringLiteral("Ajouter / modifier / supprimer le personnel");
    case ExporterPdf:     return QStringLiteral("Exporter la liste en PDF");
    case AttribuerRoles:  return QStringLiteral("Attribuer les rôles");
    case GererAdmins:     return QStringLiteral("Gérer les comptes Administrateur");
    case GererVehicules:  return QStringLiteral("Gérer les véhicules");
    default:              return QString();
    }
}

QList<int> Personnel::statistiquesParGrade()
{
    const QStringList liste = grades();
    QList<int> resultat;
    resultat.fill(0, liste.size());

    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return resultat;

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT grade, COUNT(*) FROM personnel GROUP BY grade"));
    if (!query.exec()) {
        s_erreur = query.lastError().text();
        qDebug() << "Erreur statistiques personnel :" << s_erreur;
        return resultat;
    }
    while (query.next()) {
        const int position = liste.indexOf(query.value(0).toString());
        if (position >= 0)
            resultat[position] = query.value(1).toInt();
    }
    return resultat;
}

void Personnel::statistiquesDisponibilite(int &disponibles, int &enMission, int &autres, int &total)
{
    disponibles = 0;
    enMission = 0;
    autres = 0;
    total = 0;

    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return;

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral(
            "SELECT COUNT(*), "
            "SUM(CASE WHEN LOWER(disponibilite) = 'disponible' THEN 1 ELSE 0 END), "
            "SUM(CASE WHEN LOWER(disponibilite) = 'en mission' THEN 1 ELSE 0 END) "
            "FROM personnel"))
        || !query.next()) {
        s_erreur = query.lastError().text();
        return;
    }

    total = query.value(0).toInt();
    disponibles = query.value(1).toInt();
    enMission = query.value(2).toInt();
    autres = qMax(0, total - disponibles - enMission);
}

bool Personnel::nomValide(const QString &texte)
{
    static const QRegularExpression re(QStringLiteral("^[\\p{L}][\\p{L} '\\-]*$"),
                                       QRegularExpression::UseUnicodePropertiesOption);
    return re.match(texte.trimmed()).hasMatch();
}

bool Personnel::telephoneValide(const QString &texte)
{
    QString chiffres = texte;
    chiffres.remove(' ').remove('-');
    static const QRegularExpression re(QStringLiteral("^[0-9]{8}$"));
    return re.match(chiffres).hasMatch();
}

bool Personnel::emailValide(const QString &texte)
{
    static const QRegularExpression re(QStringLiteral("^[^@\\s]+@[^@\\s]+\\.[^@\\s]+$"));
    return re.match(texte.trimmed()).hasMatch();
}

bool Personnel::motDePasseValide(const QString &texte)
{
    if (texte.length() < 6)
        return false;
    bool lettre = false, chiffre = false;
    for (const QChar &c : texte) {
        if (c.isLetter())
            lettre = true;
        else if (c.isDigit())
            chiffre = true;
    }
    return lettre && chiffre;
}

bool Personnel::codeBadgeValide(const QString &texte)
{
    const QString propre = texte.trimmed();
    if (propre.isEmpty())
        return true;
    static const QRegularExpression re(QStringLiteral("^[0-9]{1,6}$"));
    return re.match(propre).hasMatch();
}

QString Personnel::hacher(const QString &texte)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(texte.toUtf8(), QCryptographicHash::Sha256).toHex());
}

QString Personnel::normaliser(const QString &reponse)
{
    return reponse.trimmed().toLower();
}

QString Personnel::derniereErreur()
{
    return s_erreur;
}

bool Personnel::colonneBadgeDisponible()
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral(
            "SELECT COUNT(*) FROM all_tab_columns "
            "WHERE owner = SYS_CONTEXT('USERENV', 'CURRENT_SCHEMA') "
            "AND table_name = 'PERSONNEL' AND column_name = 'CODE_BADGE'")))
        return false;
    return query.next() && query.value(0).toInt() > 0;
}

QStringList Personnel::grades()
{
    return QStringList() << QStringLiteral("Colonel") << QStringLiteral("Commandant")
                         << QStringLiteral("Capitaine") << QStringLiteral("Lieutenant")
                         << QStringLiteral("Adjudant") << QStringLiteral("Sergent")
                         << QStringLiteral("Caporal") << QStringLiteral("Sapeur");
}

QStringList Personnel::postes()
{
    return QStringList() << QStringLiteral("Chef de garde") << QStringLiteral("Intervention")
                         << QStringLiteral("Secours") << QStringLiteral("Logistique")
                         << QStringLiteral("Administration");
}

QStringList Personnel::disponibilites()
{
    return QStringList() << QStringLiteral("Disponible") << QStringLiteral("En mission")
                         << QStringLiteral("En congé");
}

QStringList Personnel::questions()
{
    return QStringList() << QStringLiteral("Quelle est votre ville de naissance ?")
                         << QStringLiteral("Quel est le nom de votre premier animal ?")
                         << QStringLiteral("Quel est le nom de votre premier professeur ?")
                         << QStringLiteral("Quel est le nom de votre meilleur ami d'enfance ?");
}

QStringList Personnel::roles()
{
    return QStringList() << QStringLiteral("Administrateur")
                         << QStringLiteral("Ressources humaines")
                         << QStringLiteral("Chef de garde")
                         << QStringLiteral("Pompier");
}

// =====================================================================
//  2. PERSONNELMODEL (affichage du tableau)
// =====================================================================
QVariant PersonnelModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const int colonne = index.column();
    const QVariant brut = QSqlQueryModel::data(index, Qt::DisplayRole);

    if (role == Qt::UserRole)
        return brut;

    if (role == Qt::DisplayRole) {
        if (colonne == 0)
            return QStringLiteral("P%1").arg(brut.toInt(), 3, 10, QChar('0'));
        if (colonne == 5) {
            QString tel = brut.toString();
            tel.remove(' ').remove('-');
            if (tel.length() == 8)
                return tel.left(2) + QStringLiteral(" ") + tel.mid(2, 3) + QStringLiteral(" ") + tel.mid(5);
        }
        if (colonne == 8 && brut.toString().trimmed().isEmpty())
            return QStringLiteral("—");
        return brut;
    }

    if (colonne == 6 && role == Qt::ForegroundRole) {
        const QString dispo = brut.toString();
        if (dispo == QStringLiteral("Disponible"))
            return QColor(QStringLiteral("#2E7D32"));
        if (dispo == QStringLiteral("En mission"))
            return QColor(QStringLiteral("#B45309"));
        return QColor(QStringLiteral("#6B7280"));
    }
    if (colonne == 6 && role == Qt::FontRole) {
        QFont police;
        police.setBold(true);
        return police;
    }
    return QSqlQueryModel::data(index, role);
}

// =====================================================================
//  3. PERSONNELPIECHARTWIDGET (diagramme circulaire avec légende)
// =====================================================================
PersonnelPieChartWidget::PersonnelPieChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(235);
    setMinimumWidth(250);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void PersonnelPieChartWidget::setData(const QStringList &labels, const QList<int> &values)
{
    m_labels = labels;
    m_values = values;
    update();
}

void PersonnelPieChartWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor colors[] = {
        QColor(QStringLiteral("#1F4E79")), QColor(QStringLiteral("#DC3C2D")),
        QColor(QStringLiteral("#2E7D32")), QColor(QStringLiteral("#E6A23C")),
        QColor(QStringLiteral("#7C3AED")), QColor(QStringLiteral("#0891B2")),
        QColor(QStringLiteral("#64748B")), QColor(QStringLiteral("#DB2777"))
    };
    int total = 0;
    for (int v : m_values)
        total += qMax(0, v);

    const int legendWidth = qMin(190, qMax(112, width() * 46 / 100));
    const int availablePie = qMax(90, width() - legendWidth - 24);
    const int diameter = qMax(90, qMin(170, qMin(availablePie - 8, height() - 24)));
    const int px = 8;
    const int py = qMax(8, (height() - diameter) / 2);
    QRectF pie(px, py, diameter, diameter);

    if (total <= 0) {
        p.setPen(QPen(QColor(QStringLiteral("#E5E7EB")), 18));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(pie.adjusted(10, 10, -10, -10));
        p.setPen(QColor(QStringLiteral("#64748B")));
        p.drawText(pie, Qt::AlignCenter, QStringLiteral("Aucune donnée"));
        return;
    }

    int start = 90 * 16;
    for (int i = 0; i < m_values.size(); ++i) {
        const int val = qMax(0, m_values[i]);
        if (!val)
            continue;
        const int span = -qRound(360.0 * 16 * val / total);
        p.setPen(QPen(Qt::white, 1.5));
        p.setBrush(colors[i % 8]);
        p.drawPie(pie, start, span);
        start += span;
    }

    const int hole = diameter / 3;
    p.setPen(Qt::white);
    p.setBrush(Qt::white);
    p.drawEllipse(pie.adjusted(hole, hole, -hole, -hole));
    p.setPen(QColor(QStringLiteral("#1F2937")));
    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(17);
    p.setFont(f);
    p.drawText(QRectF(pie.x() + diameter / 4, pie.y() + diameter / 2 - 18, diameter / 2, 24),
               Qt::AlignCenter, QString::number(total));
    f.setBold(false);
    f.setPointSize(8);
    p.setFont(f);
    p.setPen(QColor(QStringLiteral("#64748B")));
    p.drawText(QRectF(pie.x() + diameter / 4, pie.y() + diameter / 2 + 5, diameter / 2, 18),
               Qt::AlignCenter, QStringLiteral("Total"));

    const int legendX = px + diameter + 12;
    const int lineHeight = qMin(28, qMax(20, (height() - 16) / qMax(1, m_labels.size())));
    f = p.font();
    f.setPointSize(8);
    p.setFont(f);
    for (int i = 0; i < m_labels.size() && i < m_values.size(); ++i) {
        const int y = 8 + i * lineHeight;
        p.setPen(Qt::NoPen);
        p.setBrush(colors[i % 8]);
        p.drawRoundedRect(QRectF(legendX, y + 5, 9, 9), 2, 2);
        const double pct = total ? (100.0 * m_values[i] / total) : 0;
        p.setPen(QColor(QStringLiteral("#334155")));
        const QString line = QStringLiteral("%1  %2 (%3%)").arg(m_labels[i]).arg(m_values[i]).arg(qRound(pct));
        QRectF textRect(legendX + 14, y, width() - legendX - 17, lineHeight);
        p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextWordWrap, line);
    }
}

// =====================================================================
//  4. PERSONNELWIDGET (Vue complete du module Personnel)
// =====================================================================
PersonnelWidget::PersonnelWidget(QWidget *parent)
    : QWidget(parent),
      m_model(nullptr),
      m_idEdition(0),
      m_tri(0)
{
    setObjectName(QStringLiteral("pagePersonnel"));
    construireInterface();
    viderFormulaire();
    rafraichir();
}

PersonnelWidget::~PersonnelWidget()
{
    delete m_model;
}

void PersonnelWidget::setCurrentUser(const Personnel &user)
{
    m_utilisateur = user;
    appliquerDroits();
}

void PersonnelWidget::refreshView()
{
    viderFormulaire();
    rafraichir();
}

void PersonnelWidget::construireInterface()
{
    QVBoxLayout *vPage = new QVBoxLayout(this);
    vPage->setSpacing(12);
    vPage->setContentsMargins(24, 20, 24, 16);

    QLabel *titre = new QLabel(QStringLiteral("Gestion du personnel"));
    titre->setProperty("class", QStringLiteral("pageTitle"));
    titre->setMinimumHeight(34);
    QHBoxLayout *entete = new QHBoxLayout();
    entete->addWidget(titre);
    entete->addStretch();
    vPage->addLayout(entete);

    m_labelDroits = new QLabel(QStringLiteral("CRUD, recherche, tri, export PDF, rôles et statistiques"));
    m_labelDroits->setProperty("class", QStringLiteral("pageSubtitle"));
    vPage->addWidget(m_labelDroits);

    QFrame *separateur = new QFrame();
    separateur->setFrameShape(QFrame::HLine);
    separateur->setFrameShadow(QFrame::Plain);
    separateur->setProperty("class", QStringLiteral("separator"));
    vPage->addWidget(separateur);

    // ----- Barre d'outils -----
    QFrame *barre = new QFrame();
    barre->setProperty("class", QStringLiteral("card"));
    barre->setFrameShape(QFrame::StyledPanel);
    QHBoxLayout *laBarreOutils = new QHBoxLayout(barre);
    laBarreOutils->setSpacing(10);
    laBarreOutils->setContentsMargins(16, 10, 16, 10);

    m_recherche = new QLineEdit();
    m_recherche->setPlaceholderText(QStringLiteral("Nom / ID / Grade / Rôle / Badge"));
    m_recherche->setClearButtonEnabled(true);
    m_recherche->setMinimumWidth(210);
    m_comboTri = new QComboBox();
    m_comboTri->setMinimumWidth(140);
    m_comboTri->addItems(QStringList() << QStringLiteral("Grade")
                                       << QStringLiteral("Disponibilité")
                                       << QStringLiteral("Nom"));

    QPushButton *btnRechercher = new QPushButton(QStringLiteral("Rechercher"));
    btnRechercher->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *btnTrier = new QPushButton(QStringLiteral("Trier"));
    btnTrier->setProperty("class", QStringLiteral("btnSecondary"));
    m_btnExport = new QPushButton(QStringLiteral("Exporter PDF"));
    m_btnExport->setProperty("class", QStringLiteral("btnSecondary"));
    QPushButton *btnDroits = new QPushButton(QStringLiteral("Droits d'accès"));
    btnDroits->setProperty("class", QStringLiteral("btnSecondary"));
    for (QPushButton *b : {btnRechercher, btnTrier, m_btnExport, btnDroits})
        b->setCursor(Qt::PointingHandCursor);

    laBarreOutils->addWidget(new QLabel(QStringLiteral("Recherche :")));
    laBarreOutils->addWidget(m_recherche);
    laBarreOutils->addWidget(new QLabel(QStringLiteral("Trier par :")));
    laBarreOutils->addWidget(m_comboTri);
    laBarreOutils->addWidget(btnRechercher);
    laBarreOutils->addWidget(btnTrier);
    laBarreOutils->addWidget(m_btnExport);
    laBarreOutils->addWidget(btnDroits);
    laBarreOutils->addStretch();
    vPage->addWidget(barre);

    // ----- Corps -----
    QHBoxLayout *corps = new QHBoxLayout();
    corps->setSpacing(16);
    vPage->addLayout(corps, 1);

    QVBoxLayout *gauche = new QVBoxLayout();
    gauche->setSpacing(10);
    corps->addLayout(gauche, 1);

    m_table = new QTableView();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(29);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    gauche->addWidget(m_table, 1);

    QWidget *actions = new QWidget();
    QHBoxLayout *laActions = new QHBoxLayout(actions);
    laActions->setContentsMargins(0, 4, 0, 0);
    laActions->setSpacing(10);
    m_btnAjouter = new QPushButton(QStringLiteral("Ajouter"));
    m_btnAjouter->setProperty("class", QStringLiteral("btnSuccess"));
    m_btnModifier = new QPushButton(QStringLiteral("Modifier"));
    m_btnModifier->setProperty("class", QStringLiteral("btnSecondary"));
    m_btnSupprimer = new QPushButton(QStringLiteral("Supprimer"));
    m_btnSupprimer->setProperty("class", QStringLiteral("btnDanger"));
    for (QPushButton *b : {m_btnAjouter, m_btnModifier, m_btnSupprimer}) {
        b->setCursor(Qt::PointingHandCursor);
        laActions->addWidget(b);
    }
    m_btnPointage = new QPushButton(QStringLiteral("⏱  Pointage (Arduino)"));
    m_btnPointage->setProperty("class", QStringLiteral("btnPrimary"));
    m_btnPointage->setCursor(Qt::PointingHandCursor);
    m_btnPointage->setToolTip(QStringLiteral("Ouvrir la fenêtre du registre de présence Arduino (clavier 4×4)"));
    laActions->addWidget(m_btnPointage);
    laActions->addStretch(1);
    gauche->addWidget(actions);

    m_formulaire = new QGroupBox(QStringLiteral("Fiche du personnel — remplissez les champs puis validez"));
    m_formulaire->setObjectName(QStringLiteral("formPersonnelInline"));
    m_formulaire->setStyleSheet(QStringLiteral(
        "QGroupBox { border: 1px solid #D7DEE8; border-radius: 8px; margin-top: 8px; padding: 8px; font-weight: 600; background: #FFFFFF; } "
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; color: #1F4E79; }"));

    m_labelId = new QLabel();
    m_nom = new QLineEdit();
    m_nom->setPlaceholderText(QStringLiteral("Nom"));
    m_prenom = new QLineEdit();
    m_prenom->setPlaceholderText(QStringLiteral("Prénom"));
    m_grade = new QComboBox();
    m_grade->addItems(Personnel::grades());
    m_poste = new QComboBox();
    m_poste->addItems(Personnel::postes());
    m_telephone = new QLineEdit();
    m_telephone->setPlaceholderText(QStringLiteral("8 chiffres"));
    m_email = new QLineEdit();
    m_email->setPlaceholderText(QStringLiteral("prenom.nom@station.tn"));
    m_motDePasse = new QLineEdit();
    m_motDePasse->setEchoMode(QLineEdit::Password);
    m_motDePasse->setToolTip(QStringLiteral("6 caractères minimum, avec au moins une lettre et un chiffre"));
    m_disponibilite = new QComboBox();
    m_disponibilite->addItems(Personnel::disponibilites());
    m_reponse = new QLineEdit();
    m_question = new QComboBox();
    m_question->addItems(Personnel::questions());
    m_role = new QComboBox();
    m_role->addItems(Personnel::roles());
    m_codeBadge = new QLineEdit();
    m_codeBadge->setPlaceholderText(QStringLiteral("Ex: 001"));
    m_codeBadge->setMaxLength(6);

    QGridLayout *grille = new QGridLayout(m_formulaire);
    grille->setContentsMargins(8, 12, 8, 8);
    grille->setHorizontalSpacing(8);
    grille->setVerticalSpacing(5);
    auto ajouterChamp = [&](int ligne, int colonne, int largeur, const QString &nom, QWidget *champ) {
        QLabel *label = new QLabel(nom);
        label->setStyleSheet(QStringLiteral("font-weight: normal; font-size: 11px;"));
        QVBoxLayout *cellule = new QVBoxLayout();
        cellule->setContentsMargins(0, 0, 0, 0);
        cellule->setSpacing(2);
        cellule->addWidget(label);
        cellule->addWidget(champ);
        QWidget *enveloppe = new QWidget();
        enveloppe->setLayout(cellule);
        grille->addWidget(enveloppe, ligne, colonne, 1, largeur);
    };
    ajouterChamp(0, 0, 1, QStringLiteral("ID"), m_labelId);
    ajouterChamp(0, 1, 1, QStringLiteral("Nom"), m_nom);
    ajouterChamp(0, 2, 1, QStringLiteral("Prénom"), m_prenom);
    ajouterChamp(0, 3, 1, QStringLiteral("Grade"), m_grade);
    ajouterChamp(0, 4, 1, QStringLiteral("Poste"), m_poste);
    ajouterChamp(0, 5, 1, QStringLiteral("Disponibilité"), m_disponibilite);
    ajouterChamp(1, 0, 1, QStringLiteral("Téléphone"), m_telephone);
    ajouterChamp(1, 1, 1, QStringLiteral("Email"), m_email);
    ajouterChamp(1, 2, 1, QStringLiteral("Mot de passe"), m_motDePasse);
    ajouterChamp(1, 3, 2, QStringLiteral("Question secrète"), m_question);
    ajouterChamp(1, 5, 1, QStringLiteral("Réponse secrète"), m_reponse);
    ajouterChamp(2, 0, 1, QStringLiteral("Rôle"), m_role);
    ajouterChamp(2, 1, 1, QStringLiteral("Code badge (Arduino)"), m_codeBadge);
    for (int c = 0; c < 6; ++c)
        grille->setColumnStretch(c, 1);

    m_btnEnregistrer = new QPushButton(QStringLiteral("Enregistrer"));
    m_btnEnregistrer->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *btnEffacer = new QPushButton(QStringLiteral("Effacer"));
    btnEffacer->setProperty("class", QStringLiteral("btnSecondary"));
    QHBoxLayout *boutonsForm = new QHBoxLayout();
    boutonsForm->addWidget(m_btnEnregistrer);
    boutonsForm->addWidget(btnEffacer);
    grille->addLayout(boutonsForm, 2, 2, 1, 4, Qt::AlignBottom);
    gauche->addWidget(m_formulaire);

    // ----- Colonne droite : statistiques (style identique au module Véhicules) -----
    QVBoxLayout *droite = new QVBoxLayout();
    droite->setSpacing(0);
    corps->addLayout(droite);

    QFrame *cadreStats = new QFrame();
    cadreStats->setProperty("class", QStringLiteral("card"));
    cadreStats->setFrameShape(QFrame::StyledPanel);
    cadreStats->setMinimumWidth(295);
    cadreStats->setMaximumWidth(345);
    cadreStats->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);

    QVBoxLayout *laStats = new QVBoxLayout(cadreStats);
    laStats->setSpacing(0);
    laStats->setContentsMargins(0, 0, 0, 0);

    QLabel *titreStats = new QLabel(QStringLiteral("Statistiques personnel"));
    titreStats->setStyleSheet(QStringLiteral(
        "QLabel { background:#1F4E79; color:white; font-size:15px; font-weight:700; "
        "padding:14px 16px; border-top-left-radius:11px; border-top-right-radius:11px; }"));
    laStats->addWidget(titreStats);

    m_graphique = new VehiculeDonutWidget(QStringLiteral("PERSONNEL"), cadreStats);
    QWidget *chartWrap = new QWidget(cadreStats);
    QVBoxLayout *chartLayout = new QVBoxLayout(chartWrap);
    chartLayout->setContentsMargins(14, 10, 14, 8);
    chartLayout->addWidget(m_graphique);
    laStats->addWidget(chartWrap);

    QFrame *sepStats = new QFrame(cadreStats);
    sepStats->setFrameShape(QFrame::HLine);
    sepStats->setStyleSheet(QStringLiteral("color:#E1E6ED; background:#E1E6ED; max-height:1px;"));
    laStats->addWidget(sepStats);

    QWidget *etatBox = new QWidget(cadreStats);
    QVBoxLayout *etatLay = new QVBoxLayout(etatBox);
    etatLay->setContentsMargins(16, 10, 16, 8);
    etatLay->setSpacing(6);

    QLabel *etatTitle = new QLabel(QString::fromUtf8("⌁  État de l'effectif"), etatBox);
    etatTitle->setStyleSheet(QStringLiteral("color:#1F2937; font-weight:600; font-size:13px;"));
    etatLay->addWidget(etatTitle);

    auto makeStatRow = [&](const QString &name, const QString &colorHex,
                           QLabel *&countOut, QProgressBar *&barOut) {
        QWidget *row = new QWidget(etatBox);
        QHBoxLayout *rl = new QHBoxLayout(row);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(7);

        QLabel *dot = new QLabel(QString::fromUtf8("●"), row);
        dot->setStyleSheet(QStringLiteral("color:%1; font-size:17px;").arg(colorHex));
        QLabel *nm = new QLabel(name, row);
        nm->setStyleSheet(QStringLiteral("color:#334155; font-size:12px;"));
        countOut = new QLabel(QStringLiteral("0"), row);
        countOut->setStyleSheet(QStringLiteral("color:#1F2937; font-weight:600; font-size:12px;"));

        rl->addWidget(dot);
        rl->addWidget(nm);
        rl->addStretch(1);
        rl->addWidget(countOut);
        etatLay->addWidget(row);

        barOut = new QProgressBar(etatBox);
        barOut->setRange(0, 100);
        barOut->setValue(0);
        barOut->setTextVisible(false);
        barOut->setFixedHeight(8);
        barOut->setStyleSheet(QStringLiteral(
            "QProgressBar { background:#E7ECF2; border:0; border-radius:4px; }"
            "QProgressBar::chunk { background:%1; border-radius:4px; }").arg(colorHex));
        etatLay->addWidget(barOut);
    };

    makeStatRow(QStringLiteral("Disponibles"),       QStringLiteral("#2E7D32"), m_statDispoCount,   m_statDispoBar);
    makeStatRow(QStringLiteral("En mission"),        QStringLiteral("#C56A0A"), m_statMissionCount, m_statMissionBar);
    makeStatRow(QStringLiteral("En congé / autres"), QStringLiteral("#C00000"), m_statOtherCount,   m_statOtherBar);
    laStats->addWidget(etatBox);

    QFrame *kpi = new QFrame(cadreStats);
    kpi->setStyleSheet(QStringLiteral("QFrame { background:#EAF2FB; border:1px solid #D4E2F2; border-radius:9px; }"));
    QHBoxLayout *kl = new QHBoxLayout(kpi);
    kl->setContentsMargins(12, 9, 12, 9);
    QLabel *ki = new QLabel(QString::fromUtf8("◉"), kpi);
    ki->setStyleSheet(QStringLiteral("color:#1F4E79; font-size:20px; background:transparent; border:0;"));
    QLabel *kt = new QLabel(QStringLiteral("Taux de disponibilité"), kpi);
    kt->setStyleSheet(QStringLiteral("color:#1F4E79; font-size:11px; background:transparent; border:0;"));
    m_statAvailabilityValue = new QLabel(QStringLiteral("0 %"), kpi);
    m_statAvailabilityValue->setStyleSheet(QStringLiteral("color:#1F4E79; font-size:21px; font-weight:700; background:transparent; border:0;"));
    kl->addWidget(ki);
    kl->addWidget(kt);
    kl->addStretch(1);
    kl->addWidget(m_statAvailabilityValue);

    QWidget *kpiWrap = new QWidget(cadreStats);
    QVBoxLayout *kpiWrapLay = new QVBoxLayout(kpiWrap);
    kpiWrapLay->setContentsMargins(16, 8, 16, 14);
    kpiWrapLay->addWidget(kpi);
    laStats->addWidget(kpiWrap);
    laStats->addStretch(1);

    droite->addWidget(cadreStats);

    // ----- Connexions signaux / slots -----
    connect(m_btnAjouter, &QPushButton::clicked, this, &PersonnelWidget::ajouterPersonnel);
    connect(m_btnModifier, &QPushButton::clicked, this, &PersonnelWidget::modifierPersonnel);
    connect(m_btnSupprimer, &QPushButton::clicked, this, &PersonnelWidget::supprimerPersonnel);
    connect(m_btnPointage, &QPushButton::clicked, this, &PersonnelWidget::ouvrirPointage);
    connect(m_btnEnregistrer, &QPushButton::clicked, this, &PersonnelWidget::enregistrer);
    connect(btnEffacer, &QPushButton::clicked, this, &PersonnelWidget::viderFormulaire);
    connect(btnRechercher, &QPushButton::clicked, this, &PersonnelWidget::rechercher);
    connect(m_recherche, &QLineEdit::textChanged, this, &PersonnelWidget::rechercher);
    connect(btnTrier, &QPushButton::clicked, this, &PersonnelWidget::trier);
    connect(m_btnExport, &QPushButton::clicked, this, &PersonnelWidget::exporterPdf);
    connect(btnDroits, &QPushButton::clicked, this, &PersonnelWidget::afficherDroits);
    connect(m_table, &QTableView::doubleClicked, this, &PersonnelWidget::modifierPersonnel);
}

// ------------------------------------------------------------------
//  Authentification (dialogue reutilisable au demarrage et deconnexion)
// ------------------------------------------------------------------
bool PersonnelWidget::execLoginDialog(QWidget *parent, Personnel &authenticatedUser)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Authentification — Smart Fire Station"));
    dlg.setFixedWidth(390);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(26, 22, 26, 22);
    lay->setSpacing(9);

    QLabel *logo = new QLabel();
    logo->setPixmap(QPixmap(QStringLiteral(":/images/logo.png"))
                        .scaled(110, 110, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);

    QLabel *titre = new QLabel(QStringLiteral("Smart Fire Station"));
    titre->setAlignment(Qt::AlignCenter);
    titre->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: bold; color: #1F4E79;"));

    QLabel *sous = new QLabel(QStringLiteral("Connexion à votre compte"));
    sous->setAlignment(Qt::AlignCenter);
    sous->setProperty("class", QStringLiteral("pageSubtitle"));

    QLineEdit *email = new QLineEdit();
    email->setPlaceholderText(QStringLiteral("Email (ex. admin@station.tn)"));
    QLineEdit *mdp = new QLineEdit();
    mdp->setPlaceholderText(QStringLiteral("Mot de passe"));
    mdp->setEchoMode(QLineEdit::Password);

    QLabel *erreur = new QLabel();
    erreur->setProperty("class", QStringLiteral("textDanger"));
    erreur->setAlignment(Qt::AlignCenter);
    erreur->setWordWrap(true);

    QPushButton *btnConnexion = new QPushButton(QStringLiteral("Se connecter"));
    btnConnexion->setProperty("class", QStringLiteral("btnPrimary"));
    btnConnexion->setDefault(true);
    QPushButton *btnOublie = new QPushButton(QStringLiteral("Mot de passe oublié ?"));
    btnOublie->setFlat(true);
    btnOublie->setCursor(Qt::PointingHandCursor);
    btnOublie->setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; color: #1F4E79; text-decoration: underline; }"));
    QPushButton *btnAnnuler = new QPushButton(QStringLiteral("Quitter"));
    btnAnnuler->setProperty("class", QStringLiteral("btnDanger"));

    lay->addWidget(logo);
    lay->addWidget(titre);
    lay->addWidget(sous);
    lay->addSpacing(6);
    lay->addWidget(email);
    lay->addWidget(mdp);
    lay->addWidget(erreur);
    lay->addWidget(btnConnexion);
    lay->addWidget(btnOublie);
    lay->addWidget(btnAnnuler);

    int tentatives = 0;
    connect(btnConnexion, &QPushButton::clicked, &dlg, [&]() {
        if (email->text().trimmed().isEmpty() || mdp->text().isEmpty()) {
            erreur->setText(QStringLiteral("Saisissez votre email et votre mot de passe."));
            return;
        }
        Personnel p;
        if (Personnel::authentifier(email->text(), mdp->text(), p)) {
            authenticatedUser = p;
            dlg.accept();
            return;
        }
        tentatives++;
        mdp->clear();
        if (tentatives >= 5) {
            QMessageBox::warning(&dlg, QStringLiteral("Authentification"),
                                 QStringLiteral("Trop de tentatives échouées."));
            dlg.reject();
            return;
        }
        erreur->setText(QStringLiteral("Email ou mot de passe incorrect (%1/5).").arg(tentatives));
    });
    connect(btnOublie, &QPushButton::clicked, &dlg, [&]() { execMotDePasseOublieDialog(&dlg); });
    connect(btnAnnuler, &QPushButton::clicked, &dlg, &QDialog::reject);

    return dlg.exec() == QDialog::Accepted;
}

void PersonnelWidget::execMotDePasseOublieDialog(QWidget *parent)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Mot de passe oublié"));
    dlg.setFixedWidth(410);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(8);

    QLineEdit *email = new QLineEdit();
    email->setPlaceholderText(QStringLiteral("Votre email"));
    QPushButton *btnQuestion = new QPushButton(QStringLiteral("Afficher ma question secrète"));
    btnQuestion->setProperty("class", QStringLiteral("btnSecondary"));
    QLabel *question = new QLabel();
    question->setWordWrap(true);
    question->setProperty("class", QStringLiteral("textPrimaryBold"));
    QLineEdit *reponse = new QLineEdit();
    reponse->setPlaceholderText(QStringLiteral("Votre réponse"));
    QLineEdit *nouveau = new QLineEdit();
    nouveau->setPlaceholderText(QStringLiteral("Nouveau mot de passe"));
    nouveau->setEchoMode(QLineEdit::Password);
    QLineEdit *confirmation = new QLineEdit();
    confirmation->setPlaceholderText(QStringLiteral("Confirmer le nouveau mot de passe"));
    confirmation->setEchoMode(QLineEdit::Password);
    QPushButton *btnReinit = new QPushButton(QStringLiteral("Réinitialiser le mot de passe"));
    btnReinit->setProperty("class", QStringLiteral("btnPrimary"));
    QLabel *message = new QLabel();
    message->setWordWrap(true);
    message->setProperty("class", QStringLiteral("textDanger"));

    reponse->setEnabled(false);
    nouveau->setEnabled(false);
    confirmation->setEnabled(false);
    btnReinit->setEnabled(false);

    lay->addWidget(new QLabel(QStringLiteral("Saisissez votre email pour retrouver votre question secrète.")));
    lay->addWidget(email);
    lay->addWidget(btnQuestion);
    lay->addWidget(question);
    lay->addWidget(reponse);
    lay->addWidget(nouveau);
    lay->addWidget(confirmation);
    lay->addWidget(message);
    lay->addWidget(btnReinit);

    connect(btnQuestion, &QPushButton::clicked, &dlg, [&]() {
        const QString q = Personnel::questionDe(email->text());
        if (q.isEmpty()) {
            message->setText(QStringLiteral("Aucun compte ne correspond à cet email."));
            return;
        }
        message->clear();
        question->setText(q);
        reponse->setEnabled(true);
        nouveau->setEnabled(true);
        confirmation->setEnabled(true);
        btnReinit->setEnabled(true);
    });
    connect(btnReinit, &QPushButton::clicked, &dlg, [&]() {
        if (reponse->text().trimmed().isEmpty()) {
            message->setText(QStringLiteral("Saisissez votre réponse secrète."));
            return;
        }
        if (!Personnel::motDePasseValide(nouveau->text())) {
            message->setText(QStringLiteral("Mot de passe : 6 caractères minimum, avec au moins une lettre et un chiffre."));
            return;
        }
        if (nouveau->text() != confirmation->text()) {
            message->setText(QStringLiteral("Les deux mots de passe sont différents."));
            return;
        }
        if (Personnel::reinitialiserMotDePasse(email->text(), reponse->text(), nouveau->text())) {
            QMessageBox::information(&dlg, QStringLiteral("Mot de passe oublié"),
                                     QStringLiteral("Mot de passe réinitialisé. Vous pouvez vous connecter."));
            dlg.accept();
        } else {
            message->setText(QStringLiteral("Réponse incorrecte."));
        }
    });

    dlg.exec();
}

// ------------------------------------------------------------------
//  Contrôle de saisie
// ------------------------------------------------------------------
bool PersonnelWidget::lireFormulaire(Personnel &p, bool modification)
{
    QString erreur;
    if (!Personnel::nomValide(m_nom->text()))
        erreur = QStringLiteral("Nom invalide (lettres uniquement).");
    else if (!Personnel::nomValide(m_prenom->text()))
        erreur = QStringLiteral("Prénom invalide (lettres uniquement).");
    else if (!Personnel::telephoneValide(m_telephone->text()))
        erreur = QStringLiteral("Le téléphone doit contenir exactement 8 chiffres.");
    else if (!Personnel::emailValide(m_email->text()))
        erreur = QStringLiteral("L'adresse email n'est pas valide.");
    else if (!modification && !Personnel::motDePasseValide(m_motDePasse->text()))
        erreur = QStringLiteral("Mot de passe : 6 caractères minimum, avec au moins une lettre et un chiffre.");
    else if (modification && !m_motDePasse->text().isEmpty() && !Personnel::motDePasseValide(m_motDePasse->text()))
        erreur = QStringLiteral("Mot de passe : 6 caractères minimum, avec au moins une lettre et un chiffre.");
    else if (!modification && m_reponse->text().trimmed().length() < 2)
        erreur = QStringLiteral("Réponse secrète obligatoire (2 caractères minimum).");
    else if (!Personnel::codeBadgeValide(m_codeBadge->text()))
        erreur = QStringLiteral("Le code badge doit contenir entre 1 et 6 chiffres (ex: 001).");

    if (!erreur.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Saisie incorrecte"), erreur);
        return false;
    }

    QString tel = m_telephone->text();
    tel.remove(' ').remove('-');

    p.setNom(m_nom->text().trimmed());
    p.setPrenom(m_prenom->text().trimmed());
    p.setGrade(m_grade->currentText());
    p.setPoste(m_poste->currentText());
    p.setTelephone(tel);
    p.setEmail(m_email->text().trimmed());
    p.setMotDePasse(m_motDePasse->text());
    p.setQuestionSecrete(m_question->currentText());
    p.setReponseSecrete(m_reponse->text());
    p.setDisponibilite(m_disponibilite->currentText());
    p.setRole(m_role->currentText());
    p.setCodeBadge(m_codeBadge->text().trimmed());
    return true;
}

void PersonnelWidget::ajouterPersonnel()
{
    if (!droit(Personnel::GererPersonnel)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas d'ajouter du personnel."));
        return;
    }
    viderFormulaire();
    m_formulaire->setTitle(QStringLiteral("Ajouter un personnel — remplissez la fiche ci-dessous"));
    m_nom->setFocus();
    emit statusMessage(QStringLiteral("Remplissez le formulaire visible puis cliquez sur Enregistrer."), 5000);
}

void PersonnelWidget::modifierPersonnel()
{
    const int id = idSelectionne();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Modifier un personnel"),
                                 QStringLiteral("Sélectionnez d'abord un personnel dans la liste."));
        return;
    }
    if (!droit(Personnel::GererPersonnel)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas de modifier le personnel."));
        return;
    }
    Personnel p;
    if (!Personnel::trouver(id, p)) {
        QMessageBox::critical(this, QStringLiteral("Base de données"),
                              QStringLiteral("Impossible de lire ce membre du personnel."));
        return;
    }
    if (p.role() == QStringLiteral("Administrateur") && !droit(Personnel::GererAdmins)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Seul un Administrateur peut modifier un compte Administrateur."));
        return;
    }

    m_idEdition = id;
    m_roleEdition = p.role();
    m_labelId->setText(QStringLiteral("P%1").arg(id, 3, 10, QChar('0')));
    m_nom->setText(p.nom());
    m_prenom->setText(p.prenom());
    m_telephone->setText(p.telephone());
    m_email->setText(p.email());
    m_grade->setCurrentText(p.grade());
    m_poste->setCurrentText(p.poste());
    m_question->setCurrentText(p.questionSecrete());
    m_disponibilite->setCurrentText(p.disponibilite());
    m_role->setCurrentText(p.role());
    m_codeBadge->setText(p.codeBadge());
    m_motDePasse->clear();
    m_motDePasse->setPlaceholderText(QStringLiteral("Laisser vide = inchangé"));
    m_reponse->clear();
    m_reponse->setPlaceholderText(QStringLiteral("Laisser vide = inchangée"));
    m_formulaire->setTitle(QStringLiteral("Modifier P%1 — modifiez les champs puis enregistrez")
                               .arg(id, 3, 10, QChar('0')));
    m_nom->setFocus();
}

void PersonnelWidget::enregistrer()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour enregistrer du personnel."));
        return;
    }
    if (!droit(Personnel::GererPersonnel)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas d'enregistrer du personnel."));
        return;
    }

    const bool modification = (m_idEdition != 0);
    Personnel p;
    if (!lireFormulaire(p, modification))
        return;

    const QString nouveauRole = p.role();
    const QString ancienRole = modification ? m_roleEdition : QString();
    if (nouveauRole != ancienRole) {
        if (!droit(Personnel::AttribuerRoles)) {
            QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                                 QStringLiteral("Votre rôle ne permet pas d'attribuer un rôle."));
            return;
        }
        if (nouveauRole == QStringLiteral("Administrateur") && !droit(Personnel::GererAdmins)) {
            QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                                 QStringLiteral("Seul un Administrateur peut donner le rôle Administrateur."));
            return;
        }
        if (modification && m_idEdition == m_utilisateur.id()) {
            QMessageBox::warning(this, QStringLiteral("Rôle"),
                                 QStringLiteral("Vous ne pouvez pas changer votre propre rôle."));
            return;
        }
    }

    if (modification) {
        p.setId(m_idEdition);
        if (!p.modifier()) {
            QMessageBox::critical(this, QStringLiteral("Base de données"),
                                  QStringLiteral("La modification a échoué :\n") + Personnel::derniereErreur());
            return;
        }
        emit statusMessage(QStringLiteral("Personnel modifié avec succès."), 4000);
    } else {
        if (!p.ajouter()) {
            QMessageBox::critical(this, QStringLiteral("Base de données"),
                                  QStringLiteral("L'ajout a échoué :\n") + Personnel::derniereErreur());
            return;
        }
        emit statusMessage(QStringLiteral("Personnel ajouté avec succès."), 4000);
    }
    viderFormulaire();
    rafraichir();
    emit personnelChanged();
}

void PersonnelWidget::supprimerPersonnel()
{
    const int id = idSelectionne();
    if (id == 0) {
        QMessageBox::information(this, QStringLiteral("Supprimer un personnel"),
                                 QStringLiteral("Sélectionnez d'abord un personnel dans la liste."));
        return;
    }
    if (m_utilisateur.id() > 0 && id == m_utilisateur.id()) {
        QMessageBox::warning(this, QStringLiteral("Supprimer un personnel"),
                             QStringLiteral("Vous ne pouvez pas supprimer le compte connecté."));
        return;
    }
    if (!droit(Personnel::GererPersonnel)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas de supprimer du personnel."));
        return;
    }
    Personnel p;
    Personnel::trouver(id, p);
    if (p.role() == QStringLiteral("Administrateur") && !droit(Personnel::GererAdmins)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Seul un Administrateur peut supprimer un compte Administrateur."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Supprimer un personnel"),
                              QStringLiteral("Voulez-vous vraiment supprimer ") + p.nomComplet() + QStringLiteral(" ?"))
        != QMessageBox::Yes)
        return;
    if (!Personnel::supprimer(id)) {
        QMessageBox::critical(this, QStringLiteral("Base de données"),
                              QStringLiteral("La suppression a échoué :\n") + Personnel::derniereErreur());
        return;
    }
    emit statusMessage(QStringLiteral("Personnel supprimé."), 5000);
    viderFormulaire();
    rafraichir();
    emit personnelChanged();
}

void PersonnelWidget::viderFormulaire()
{
    m_idEdition = 0;
    m_roleEdition.clear();
    m_labelId->setText(QStringLiteral("(automatique)"));
    m_nom->clear();
    m_prenom->clear();
    m_telephone->clear();
    m_email->clear();
    m_motDePasse->clear();
    m_motDePasse->setPlaceholderText(QStringLiteral("6 caractères min."));
    m_reponse->clear();
    m_reponse->setPlaceholderText(QStringLiteral("Réponse"));
    m_grade->setCurrentIndex(0);
    m_poste->setCurrentIndex(0);
    m_question->setCurrentIndex(0);
    m_disponibilite->setCurrentText(QStringLiteral("Disponible"));
    m_role->setCurrentText(QStringLiteral("Pompier"));
    m_codeBadge->clear();
    const bool badgeDispo = Personnel::colonneBadgeDisponible();
    m_codeBadge->setEnabled(badgeDispo);
    m_codeBadge->setToolTip(badgeDispo
        ? QStringLiteral("Identifiant numérique (1 à 6 chiffres) utilisé sur le clavier Arduino")
        : QStringLiteral("Colonne CODE_BADGE non détectée ou Oracle déconnecté"));
    m_formulaire->setTitle(QStringLiteral("Fiche du personnel — remplissez les champs puis validez"));
    if (m_table)
        m_table->clearSelection();
}

void PersonnelWidget::rechercher()
{
    rafraichir();
    const QString texte = m_recherche->text().trimmed();
    if (!texte.isEmpty() && m_model)
        emit statusMessage(QStringLiteral("%1 résultat(s)").arg(m_model->rowCount()), 4000);
}

void PersonnelWidget::trier()
{
    m_tri = m_comboTri->currentIndex() + 1;
    rafraichir();
    emit statusMessage(QStringLiteral("Liste du personnel triée."), 4000);
}

void PersonnelWidget::rafraichir()
{
    QSqlQueryModel *nouveau = Personnel::afficher(m_recherche->text(), m_tri);
    while (nouveau->canFetchMore())
        nouveau->fetchMore();
    m_table->setModel(nouveau);
    delete m_model;
    m_model = nouveau;

    if (m_model->columnCount() > 0) {
        QHeaderView *entete = m_table->horizontalHeader();
        entete->setSectionResizeMode(QHeaderView::Stretch);
        entete->setSectionResizeMode(0, QHeaderView::Fixed);
        entete->resizeSection(0, 70);
    }

    mettreAJourStatistiques();
}

int PersonnelWidget::idSelectionne() const
{
    const QModelIndex ligne = m_table->currentIndex();
    if (!ligne.isValid() || !m_table->selectionModel()->isRowSelected(ligne.row(), QModelIndex()))
        return 0;
    return m_model->data(m_model->index(ligne.row(), 0), Qt::UserRole).toInt();
}

void PersonnelWidget::mettreAJourStatistiques()
{
    const QList<int> valeurs = Personnel::statistiquesParGrade();
    m_graphique->setData(Personnel::grades(), valeurs);

    int dispo = 0, enMission = 0, autres = 0, total = 0;
    Personnel::statistiquesDisponibilite(dispo, enMission, autres, total);

    const int pctDispo = total > 0 ? qRound(100.0 * dispo / total) : 0;
    const int pctMission = total > 0 ? qRound(100.0 * enMission / total) : 0;
    const int pctAutres = total > 0 ? qRound(100.0 * autres / total) : 0;

    if (m_statDispoCount) m_statDispoCount->setText(QString::number(dispo));
    if (m_statMissionCount) m_statMissionCount->setText(QString::number(enMission));
    if (m_statOtherCount) m_statOtherCount->setText(QString::number(autres));
    if (m_statDispoBar) m_statDispoBar->setValue(pctDispo);
    if (m_statMissionBar) m_statMissionBar->setValue(pctMission);
    if (m_statOtherBar) m_statOtherBar->setValue(pctAutres);
    if (m_statAvailabilityValue) m_statAvailabilityValue->setText(QStringLiteral("%1 %").arg(pctDispo));
}

void PersonnelWidget::ensurePointageDialog()
{
    if (m_pointageDialog)
        return;

    m_pointageDialog = new QDialog(this);
    m_pointageDialog->setWindowTitle(QStringLiteral("Registre de présence — Pointage Arduino"));
    m_pointageDialog->resize(1020, 680);
    m_pointageDialog->setMinimumSize(860, 560);

    QVBoxLayout *lay = new QVBoxLayout(m_pointageDialog);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    m_pointageWidget = new PointageWidget(m_pointageDialog);
    lay->addWidget(m_pointageWidget, 1);

    QHBoxLayout *footer = new QHBoxLayout();
    footer->setContentsMargins(20, 8, 20, 12);
    footer->addStretch();
    QPushButton *btnFermer = new QPushButton(QStringLiteral("Fermer"));
    btnFermer->setProperty("class", QStringLiteral("btnSecondary"));
    btnFermer->setCursor(Qt::PointingHandCursor);
    connect(btnFermer, &QPushButton::clicked, m_pointageDialog, &QDialog::hide);
    footer->addWidget(btnFermer);
    lay->addLayout(footer);

    connect(m_pointageWidget, &PointageWidget::statusMessage, this, &PersonnelWidget::statusMessage);
    connect(m_pointageWidget, &PointageWidget::pointageRecorded, this, [this]() {
        rafraichir();
        emit personnelChanged();
    });
}

void PersonnelWidget::ouvrirPointage()
{
    ensurePointageDialog();
    m_pointageWidget->refreshView();
    m_pointageDialog->show();
    m_pointageDialog->raise();
    m_pointageDialog->activateWindow();
}

void PersonnelWidget::receiveSharedBadgeFrame(const QString &frame)
{
    ensurePointageDialog();
    m_pointageWidget->traiterTrameSerie(frame);
}

void PersonnelWidget::setSharedSerialState(bool connected, const QString &port)
{
    ensurePointageDialog();
    m_pointageWidget->setSharedSerialState(connected, port);
}

void PersonnelWidget::exporterPdf()
{
    if (!droit(Personnel::ExporterPdf)) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas d'exporter la liste en PDF."));
        return;
    }
    const int colonnes = m_model->columnCount();
    const int lignes = m_model->rowCount();
    if (lignes == 0) {
        QMessageBox::information(this, QStringLiteral("Export PDF"),
                                 QStringLiteral("Aucune donnée à exporter."));
        return;
    }

    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString chemin = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter en PDF"),
                                                  dossier + QStringLiteral("/personnel.pdf"),
                                                  QStringLiteral("Fichiers PDF (*.pdf)"));
    if (chemin.isEmpty())
        return;
    if (!chemin.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive))
        chemin += QStringLiteral(".pdf");

    QString html = QStringLiteral("<h2 style='color:#1F4E79;'>Smart Fire Station Management</h2>"
                                  "<h3>Liste du personnel</h3>"
                                  "<p>Exporté le ")
                   + QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy HH:mm"))
                   + QStringLiteral("</p><table border='1' cellspacing='0' cellpadding='5' width='100%'><tr>");
    for (int c = 0; c < colonnes; ++c)
        html += QStringLiteral("<th bgcolor='#1F4E79' style='color:white;'>")
                + m_model->headerData(c, Qt::Horizontal).toString().toHtmlEscaped()
                + QStringLiteral("</th>");
    html += QStringLiteral("</tr>");
    for (int l = 0; l < lignes; ++l) {
        html += QStringLiteral("<tr>");
        for (int c = 0; c < colonnes; ++c)
            html += QStringLiteral("<td>")
                    + m_model->data(m_model->index(l, c)).toString().toHtmlEscaped()
                    + QStringLiteral("</td>");
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table>");

    QPdfWriter writer(chemin);
    QTextDocument document;
    document.setHtml(html);
    document.print(&writer);

    emit statusMessage(QStringLiteral("PDF exporté : ") + chemin, 6000);
    if (QMessageBox::question(this, QStringLiteral("Export PDF"),
                              QStringLiteral("Le PDF a été créé.\nVoulez-vous l'ouvrir maintenant ?"))
        == QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
}

bool PersonnelWidget::droit(int numero) const
{
    if (m_utilisateur.role().isEmpty())
        return false;
    return Personnel::autorise(m_utilisateur.role(), numero);
}

void PersonnelWidget::appliquerDroits()
{
    const bool gerer = droit(Personnel::GererPersonnel);
    m_btnAjouter->setEnabled(gerer);
    m_btnModifier->setEnabled(gerer);
    m_btnSupprimer->setEnabled(gerer);
    m_formulaire->setEnabled(gerer);
    m_btnExport->setEnabled(droit(Personnel::ExporterPdf));
    m_role->setEnabled(droit(Personnel::AttribuerRoles));

    if (!DatabaseManager::isConnected())
        m_labelDroits->setText(QStringLiteral("Oracle déconnecté — connectez-vous depuis Paramètres pour charger et gérer le personnel"));
    else if (gerer)
        m_labelDroits->setText(QStringLiteral("Rôle : ") + m_utilisateur.role() + QStringLiteral(" — vous pouvez gérer le personnel"));
    else
        m_labelDroits->setText(QStringLiteral("Rôle : ") + m_utilisateur.role() + QStringLiteral(" — consultation uniquement"));
}

void PersonnelWidget::afficherDroits()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Droits d'accès par rôle"));
    dlg.setMinimumWidth(860);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QLabel *titre = new QLabel(QStringLiteral("Votre rôle : ")
                               + (m_utilisateur.role().isEmpty() ? QStringLiteral("(hors ligne)") : m_utilisateur.role()));
    titre->setProperty("class", QStringLiteral("textPrimaryBold"));
    lay->addWidget(titre);

    const QStringList rolesList = Personnel::roles();
    QTableWidget *tableau = new QTableWidget(Personnel::NbDroits, rolesList.size());
    QStringList titres = rolesList;
    for (int i = 0; i < titres.size(); ++i)
        if (titres[i].length() > 14)
            titres[i].replace(QStringLiteral(" "), QStringLiteral("\n"));
    tableau->setHorizontalHeaderLabels(titres);
    tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableau->setSelectionMode(QAbstractItemView::NoSelection);
    tableau->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tableau->horizontalHeader()->setFixedHeight(52);
    tableau->verticalHeader()->setDefaultSectionSize(34);
    tableau->verticalHeader()->setMinimumWidth(330);
    tableau->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QStringList lignes;
    for (int d = 0; d < Personnel::NbDroits; ++d)
        lignes << Personnel::libelleDroit(d);
    tableau->setVerticalHeaderLabels(lignes);

    for (int d = 0; d < Personnel::NbDroits; ++d) {
        for (int r = 0; r < rolesList.size(); ++r) {
            const bool ok = Personnel::autorise(rolesList[r], d);
            QTableWidgetItem *item = new QTableWidgetItem(ok ? QStringLiteral("✔") : QStringLiteral("✘"));
            item->setTextAlignment(Qt::AlignCenter);
            item->setForeground(QColor(ok ? QStringLiteral("#2E7D32") : QStringLiteral("#B91C1C")));
            tableau->setItem(d, r, item);
        }
    }
    tableau->setMinimumHeight(34 * Personnel::NbDroits + 52 + 12);
    lay->addWidget(tableau);

    QPushButton *btnFermer = new QPushButton(QStringLiteral("Fermer"));
    btnFermer->setProperty("class", QStringLiteral("btnPrimary"));
    connect(btnFermer, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(btnFermer);
    dlg.exec();
}
