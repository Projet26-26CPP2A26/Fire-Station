#include "mission.h"
#include "databasemanager.h"

#include <QDebug>
#include <QMetaType>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QVariant>

static QString s_missionError;

static QVariant nullableInt(int v)
{
    return (v > 0) ? QVariant(v) : QVariant(QMetaType::fromType<int>());
}

static QString missionSelectSql()
{
    return QStringLiteral(
        "SELECT m.ID_MISSION, m.INTITULE, m.TYPE_INTERVENTION, m.LIEU, "
        "TO_CHAR(m.DATE_MISSION, 'YYYY-MM-DD') AS DATE_MISSION, "
        "m.PRIORITE, m.ETAT, m.DESCRIPTION, "
        "CASE WHEN p.ID_PERSONNEL IS NOT NULL "
        "     THEN p.PRENOM || ' ' || p.NOM || ' (P' || LPAD(TO_CHAR(p.ID_PERSONNEL), 3, '0') || ')' "
        "     ELSE '—' END AS RESPONSABLE, "
        "CASE WHEN v.ID_VEHICULE IS NOT NULL "
        "     THEN v.IMMATRICULATION || ' (' || v.TYPE_VEHICULE || ')' "
        "     ELSE '—' END AS VEHICULE, "
        "m.ID_PERSONNEL, m.ID_VEHICULE "
        "FROM MISSION m "
        "LEFT JOIN PERSONNEL p ON p.ID_PERSONNEL = m.ID_PERSONNEL "
        "LEFT JOIN VEHICULE  v ON v.ID_VEHICULE  = m.ID_VEHICULE ");
}

static void applyMissionHeaders(QSqlQueryModel *model)
{
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Intitulé"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Type"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Lieu"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Priorité"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("État"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Description"));
    model->setHeaderData(8, Qt::Horizontal, QObject::tr("Responsable"));
    model->setHeaderData(9, Qt::Horizontal, QObject::tr("Véhicule"));
}

Mission::Mission()
    : m_id(0),
      m_priorite(QStringLiteral("Moyenne")),
      m_etat(QStringLiteral("Planifiee")),
      m_idPersonnel(0),
      m_idVehicule(0)
{
}

Mission::Mission(int id, const QString &intitule, const QString &typeIntervention,
                 const QString &lieu, const QDate &date, const QString &priorite,
                 const QString &etat, const QString &description,
                 int idPersonnel, int idVehicule)
    : m_id(id),
      m_intitule(intitule),
      m_typeIntervention(typeIntervention),
      m_lieu(lieu),
      m_date(date),
      m_priorite(priorite),
      m_etat(etat),
      m_description(description),
      m_idPersonnel(idPersonnel),
      m_idVehicule(idVehicule)
{
}

// --- Getters ---
int Mission::getId() const { return m_id; }
QString Mission::getIntitule() const { return m_intitule; }
QString Mission::getTypeIntervention() const { return m_typeIntervention; }
QString Mission::getLieu() const { return m_lieu; }
QDate Mission::getDate() const { return m_date; }
QString Mission::getPriorite() const { return m_priorite; }
QString Mission::getEtat() const { return m_etat; }
QString Mission::getDescription() const { return m_description; }
int Mission::getIdPersonnel() const { return m_idPersonnel; }
int Mission::getIdVehicule() const { return m_idVehicule; }

// --- Setters ---
void Mission::setId(int id) { m_id = id; }
void Mission::setIntitule(const QString &intitule) { m_intitule = intitule; }
void Mission::setTypeIntervention(const QString &typeIntervention) { m_typeIntervention = typeIntervention; }
void Mission::setLieu(const QString &lieu) { m_lieu = lieu; }
void Mission::setDate(const QDate &date) { m_date = date; }
void Mission::setPriorite(const QString &priorite) { m_priorite = priorite; }
void Mission::setEtat(const QString &etat) { m_etat = etat; }
void Mission::setDescription(const QString &description) { m_description = description; }
void Mission::setIdPersonnel(int idPersonnel) { m_idPersonnel = idPersonnel; }
void Mission::setIdVehicule(int idVehicule) { m_idVehicule = idVehicule; }

QString Mission::derniereErreur() { return s_missionError; }

// --- CRUD (Oracle, database (1).sql schema with transactions) ---
bool Mission::ajouter()
{
    QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_missionError = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    const bool useTx = db.transaction();
    QSqlQuery query(db);
    if (m_id > 0) {
        query.prepare(QStringLiteral(
            "INSERT INTO MISSION (ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, DATE_MISSION, "
            "PRIORITE, ETAT, DESCRIPTION, ID_PERSONNEL, ID_VEHICULE) "
            "VALUES (:id, :intitule, :type, :lieu, TO_DATE(:date, 'YYYY-MM-DD'), "
            ":priorite, :etat, :desc, :id_pers, :id_veh)"));
        query.bindValue(QStringLiteral(":id"), m_id);
    } else {
        query.prepare(QStringLiteral(
            "INSERT INTO MISSION (INTITULE, TYPE_INTERVENTION, LIEU, DATE_MISSION, "
            "PRIORITE, ETAT, DESCRIPTION, ID_PERSONNEL, ID_VEHICULE) "
            "VALUES (:intitule, :type, :lieu, TO_DATE(:date, 'YYYY-MM-DD'), "
            ":priorite, :etat, :desc, :id_pers, :id_veh)"));
    }

    query.bindValue(QStringLiteral(":intitule"), m_intitule);
    query.bindValue(QStringLiteral(":type"), m_typeIntervention);
    query.bindValue(QStringLiteral(":lieu"), m_lieu);
    query.bindValue(QStringLiteral(":date"), m_date.isValid() ? QVariant(m_date.toString(QStringLiteral("yyyy-MM-dd")))
                                                              : QVariant(QMetaType::fromType<QString>()));
    query.bindValue(QStringLiteral(":priorite"), m_priorite);
    query.bindValue(QStringLiteral(":etat"), m_etat);
    query.bindValue(QStringLiteral(":desc"), m_description);
    query.bindValue(QStringLiteral(":id_pers"), nullableInt(m_idPersonnel));
    query.bindValue(QStringLiteral(":id_veh"), nullableInt(m_idVehicule));

    if (!query.exec()) {
        s_missionError = query.lastError().text();
        if (useTx)
            db.rollback();
        qDebug() << "Erreur ajout mission:" << s_missionError;
        return false;
    }

    // If mission is active ('En cours'), mark assigned resources 'En mission'
    if (m_etat.compare(QStringLiteral("En cours"), Qt::CaseInsensitive) == 0) {
        if (m_idPersonnel > 0) {
            QSqlQuery qp(db);
            qp.prepare(QStringLiteral("UPDATE PERSONNEL SET DISPONIBILITE = 'En mission' WHERE ID_PERSONNEL = :id"));
            qp.bindValue(QStringLiteral(":id"), m_idPersonnel);
            if (!qp.exec()) {
                s_missionError = qp.lastError().text();
                if (useTx)
                    db.rollback();
                return false;
            }
        }
        if (m_idVehicule > 0) {
            QSqlQuery qv(db);
            qv.prepare(QStringLiteral(
                "UPDATE VEHICULE SET DISPONIBILITE = 'En mission' "
                "WHERE ID_VEHICULE = :id AND DISPONIBILITE <> 'En maintenance'"));
            qv.bindValue(QStringLiteral(":id"), m_idVehicule);
            if (!qv.exec()) {
                s_missionError = qv.lastError().text();
                if (useTx)
                    db.rollback();
                return false;
            }
        }
    }

    if (useTx && !db.commit()) {
        s_missionError = db.lastError().text();
        db.rollback();
        return false;
    }
    s_missionError.clear();
    return true;
}

bool Mission::modifier()
{
    QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_missionError = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    const bool useTx = db.transaction();
    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "UPDATE MISSION SET INTITULE=:intitule, TYPE_INTERVENTION=:type, "
        "LIEU=:lieu, DATE_MISSION=TO_DATE(:date, 'YYYY-MM-DD'), PRIORITE=:priorite, "
        "ETAT=:etat, DESCRIPTION=:desc, ID_PERSONNEL=:id_pers, ID_VEHICULE=:id_veh "
        "WHERE ID_MISSION=:id"));
    query.bindValue(QStringLiteral(":id"), m_id);
    query.bindValue(QStringLiteral(":intitule"), m_intitule);
    query.bindValue(QStringLiteral(":type"), m_typeIntervention);
    query.bindValue(QStringLiteral(":lieu"), m_lieu);
    query.bindValue(QStringLiteral(":date"), m_date.isValid() ? QVariant(m_date.toString(QStringLiteral("yyyy-MM-dd")))
                                                              : QVariant(QMetaType::fromType<QString>()));
    query.bindValue(QStringLiteral(":priorite"), m_priorite);
    query.bindValue(QStringLiteral(":etat"), m_etat);
    query.bindValue(QStringLiteral(":desc"), m_description);
    query.bindValue(QStringLiteral(":id_pers"), nullableInt(m_idPersonnel));
    query.bindValue(QStringLiteral(":id_veh"), nullableInt(m_idVehicule));

    if (!query.exec()) {
        s_missionError = query.lastError().text();
        if (useTx)
            db.rollback();
        qDebug() << "Erreur modification mission:" << s_missionError;
        return false;
    }

    if (m_etat.compare(QStringLiteral("En cours"), Qt::CaseInsensitive) == 0) {
        if (m_idPersonnel > 0) {
            QSqlQuery qp(db);
            qp.prepare(QStringLiteral("UPDATE PERSONNEL SET DISPONIBILITE = 'En mission' WHERE ID_PERSONNEL = :id"));
            qp.bindValue(QStringLiteral(":id"), m_idPersonnel);
            if (!qp.exec()) {
                s_missionError = qp.lastError().text();
                if (useTx)
                    db.rollback();
                return false;
            }
        }
        if (m_idVehicule > 0) {
            QSqlQuery qv(db);
            qv.prepare(QStringLiteral(
                "UPDATE VEHICULE SET DISPONIBILITE = 'En mission' "
                "WHERE ID_VEHICULE = :id AND DISPONIBILITE <> 'En maintenance'"));
            qv.bindValue(QStringLiteral(":id"), m_idVehicule);
            if (!qv.exec()) {
                s_missionError = qv.lastError().text();
                if (useTx)
                    db.rollback();
                return false;
            }
        }
    }

    if (useTx && !db.commit()) {
        s_missionError = db.lastError().text();
        db.rollback();
        return false;
    }
    s_missionError.clear();
    return true;
}

bool Mission::supprimer(int id)
{
    QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_missionError = QStringLiteral("Base de données Oracle non connectée.");
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("DELETE FROM MISSION WHERE ID_MISSION=:id"));
    query.bindValue(QStringLiteral(":id"), id);

    if (!query.exec()) {
        s_missionError = query.lastError().text();
        qDebug() << "Erreur suppression mission:" << s_missionError;
        return false;
    }
    s_missionError.clear();
    return true;
}

bool Mission::trouver(int id, Mission &out)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare(QStringLiteral(
        "SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
        "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD'), PRIORITE, ETAT, DESCRIPTION, "
        "ID_PERSONNEL, ID_VEHICULE FROM MISSION WHERE ID_MISSION = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec() || !q.next()) {
        s_missionError = q.lastError().text();
        return false;
    }

    out = Mission(
        q.value(0).toInt(),
        q.value(1).toString(),
        q.value(2).toString(),
        q.value(3).toString(),
        QDate::fromString(q.value(4).toString(), QStringLiteral("yyyy-MM-dd")),
        q.value(5).toString(),
        q.value(6).toString(),
        q.value(7).toString(),
        q.value(8).isNull() ? 0 : q.value(8).toInt(),
        q.value(9).isNull() ? 0 : q.value(9).toInt());
    return true;
}

QSqlQueryModel *Mission::afficher()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QSqlQuery query(db);
    query.prepare(missionSelectSql() + QStringLiteral("ORDER BY m.ID_MISSION"));
    if (!query.exec())
        s_missionError = query.lastError().text();
    model->setQuery(std::move(query));
    applyMissionHeaders(model);
    return model;
}

QSqlQueryModel *Mission::rechercher(const QString &text)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QSqlQuery query(db);
    query.prepare(missionSelectSql()
                  + QStringLiteral("WHERE TO_CHAR(m.ID_MISSION) LIKE :s1 "
                                   "OR UPPER(m.TYPE_INTERVENTION) LIKE UPPER(:s2) "
                                   "OR UPPER(NVL(m.LIEU, '')) LIKE UPPER(:s3) "
                                   "OR UPPER(m.INTITULE) LIKE UPPER(:s4) "
                                   "OR UPPER(NVL(p.NOM, '')) LIKE UPPER(:s5) "
                                   "OR UPPER(NVL(v.IMMATRICULATION, '')) LIKE UPPER(:s6) "
                                   "ORDER BY m.ID_MISSION"));
    const QString searchTerm = QStringLiteral("%") + text.trimmed() + QStringLiteral("%");
    query.bindValue(QStringLiteral(":s1"), searchTerm);
    query.bindValue(QStringLiteral(":s2"), searchTerm);
    query.bindValue(QStringLiteral(":s3"), searchTerm);
    query.bindValue(QStringLiteral(":s4"), searchTerm);
    query.bindValue(QStringLiteral(":s5"), searchTerm);
    query.bindValue(QStringLiteral(":s6"), searchTerm);
    if (!query.exec())
        s_missionError = query.lastError().text();
    model->setQuery(std::move(query));
    applyMissionHeaders(model);
    return model;
}

QSqlQueryModel *Mission::trier(int critere)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QString orderBy;
    switch (critere) {
    case 0: orderBy = QStringLiteral("ORDER BY m.ID_MISSION ASC"); break;
    case 1: orderBy = QStringLiteral("ORDER BY CASE m.PRIORITE WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END ASC"); break;
    case 2: orderBy = QStringLiteral("ORDER BY CASE m.PRIORITE WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END DESC"); break;
    case 3: orderBy = QStringLiteral("ORDER BY m.ETAT ASC"); break;
    case 4: orderBy = QStringLiteral("ORDER BY m.DATE_MISSION DESC"); break;
    case 5: orderBy = QStringLiteral("ORDER BY m.DATE_MISSION ASC"); break;
    default: orderBy = QStringLiteral("ORDER BY m.ID_MISSION ASC"); break;
    }

    QSqlQuery query(db);
    query.prepare(missionSelectSql() + orderBy);
    if (!query.exec())
        s_missionError = query.lastError().text();
    model->setQuery(std::move(query));
    applyMissionHeaders(model);
    return model;
}

QSqlQueryModel *Mission::priorisation()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QSqlQuery query(db);
    query.prepare(missionSelectSql()
                  + QStringLiteral("ORDER BY "
                                   "CASE m.PRIORITE WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END, "
                                   "CASE m.ETAT WHEN 'En cours' THEN 1 WHEN 'Planifiee' THEN 2 "
                                   "WHEN 'Terminee' THEN 3 WHEN 'Annulee' THEN 4 END"));
    if (!query.exec())
        s_missionError = query.lastError().text();
    model->setQuery(std::move(query));
    applyMissionHeaders(model);
    return model;
}

// AUTHORITATIVE SCHEMA: queries MISSION.ID_PERSONNEL & MISSION.ID_VEHICULE directly
QString Mission::proposerAffectation(int idMission)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return QStringLiteral("Base de données Oracle déconnectée.");

    QSqlQuery qType(db);
    qType.prepare(QStringLiteral("SELECT INTITULE, TYPE_INTERVENTION FROM MISSION WHERE ID_MISSION=:id"));
    qType.bindValue(QStringLiteral(":id"), idMission);
    qType.exec();

    QString intitule = QStringLiteral("Inconnue");
    QString type = QStringLiteral("Autre");
    if (qType.next()) {
        intitule = qType.value(0).toString();
        type = qType.value(1).toString();
    }

    QString message = QStringLiteral("Proposition d'affectation — Mission #%1 (%2)\n").arg(idMission).arg(intitule);
    message += QStringLiteral("Type : %1\n\n").arg(type);

    // Available personnel not already assigned to another active mission
    message += QStringLiteral("Personnel disponible :\n");
    QSqlQuery qPers(db);
    qPers.prepare(QStringLiteral(
        "SELECT ID_PERSONNEL, NOM, PRENOM, GRADE, ROLE FROM PERSONNEL "
        "WHERE DISPONIBILITE = 'Disponible' "
        "AND ID_PERSONNEL NOT IN ("
        "    SELECT ID_PERSONNEL FROM MISSION "
        "    WHERE ID_PERSONNEL IS NOT NULL AND ETAT = 'En cours' AND ID_MISSION <> :m"
        ") ORDER BY ID_PERSONNEL"));
    qPers.bindValue(QStringLiteral(":m"), idMission);
    qPers.exec();
    int count = 0;
    while (qPers.next() && count < 8) {
        message += QStringLiteral("  • P%1 — %2 %3 (%4, %5)\n")
                       .arg(qPers.value(0).toInt(), 3, 10, QChar('0'))
                       .arg(qPers.value(2).toString(), qPers.value(1).toString(),
                            qPers.value(3).toString(), qPers.value(4).toString());
        count++;
    }
    if (count == 0)
        message += QStringLiteral("  (aucun personnel disponible)\n");

    // Available operational vehicles
    message += QStringLiteral("\nVéhicules disponibles et opérationnels :\n");
    QSqlQuery qVeh(db);
    qVeh.prepare(QStringLiteral(
        "SELECT ID_VEHICULE, IMMATRICULATION, TYPE_VEHICULE, MODELE FROM VEHICULE "
        "WHERE DISPONIBILITE = 'Disponible' AND LOWER(ETAT) IN ('operationnel', 'bon') "
        "ORDER BY ID_VEHICULE"));
    qVeh.exec();
    count = 0;
    while (qVeh.next() && count < 6) {
        message += QStringLiteral("  • V%1 — %2 | %3 | %4\n")
                       .arg(qVeh.value(0).toInt(), 3, 10, QChar('0'))
                       .arg(qVeh.value(1).toString(), qVeh.value(2).toString(), qVeh.value(3).toString());
        count++;
    }
    if (count == 0)
        message += QStringLiteral("  (aucun véhicule disponible)\n");

    return message;
}

int Mission::compterTotal()
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return 0;
    QSqlQuery q(db);
    if (q.exec(QStringLiteral("SELECT COUNT(*) FROM MISSION")) && q.next())
        return q.value(0).toInt();
    return 0;
}

int Mission::compterParEtat(const QString &etat)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return 0;
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM MISSION WHERE LOWER(ETAT) = LOWER(:e)"));
    q.bindValue(QStringLiteral(":e"), etat);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

int Mission::compterParPriorite(const QString &priorite)
{
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return 0;
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM MISSION WHERE LOWER(PRIORITE) = LOWER(:p)"));
    q.bindValue(QStringLiteral(":p"), priorite);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

// --- Affectations via MISSION.ID_PERSONNEL / MISSION.ID_VEHICULE + Transactions ---
bool Mission::affecterPersonnel(int idMission, int idPersonnel)
{
    QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_missionError = QStringLiteral("Oracle déconnecté.");
        return false;
    }

    const bool useTx = db.transaction();
    QSqlQuery qm(db);
    qm.prepare(QStringLiteral("UPDATE MISSION SET ID_PERSONNEL = :p WHERE ID_MISSION = :m"));
    qm.bindValue(QStringLiteral(":p"), nullableInt(idPersonnel));
    qm.bindValue(QStringLiteral(":m"), idMission);
    if (!qm.exec()) {
        s_missionError = qm.lastError().text();
        if (useTx)
            db.rollback();
        return false;
    }

    if (idPersonnel > 0) {
        QSqlQuery qp(db);
        qp.prepare(QStringLiteral(
            "UPDATE PERSONNEL SET DISPONIBILITE = 'En mission' WHERE ID_PERSONNEL = :p"));
        qp.bindValue(QStringLiteral(":p"), idPersonnel);
        if (!qp.exec()) {
            s_missionError = qp.lastError().text();
            if (useTx)
                db.rollback();
            return false;
        }
    }

    if (useTx && !db.commit()) {
        s_missionError = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

bool Mission::affecterVehicule(int idMission, int idVehicule)
{
    QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen()) {
        s_missionError = QStringLiteral("Oracle déconnecté.");
        return false;
    }

    const bool useTx = db.transaction();
    QSqlQuery qm(db);
    qm.prepare(QStringLiteral("UPDATE MISSION SET ID_VEHICULE = :v WHERE ID_MISSION = :m"));
    qm.bindValue(QStringLiteral(":v"), nullableInt(idVehicule));
    qm.bindValue(QStringLiteral(":m"), idMission);
    if (!qm.exec()) {
        s_missionError = qm.lastError().text();
        if (useTx)
            db.rollback();
        return false;
    }

    if (idVehicule > 0) {
        QSqlQuery qv(db);
        qv.prepare(QStringLiteral(
            "UPDATE VEHICULE SET DISPONIBILITE = 'En mission' "
            "WHERE ID_VEHICULE = :v AND DISPONIBILITE <> 'En maintenance'"));
        qv.bindValue(QStringLiteral(":v"), idVehicule);
        if (!qv.exec()) {
            s_missionError = qv.lastError().text();
            if (useTx)
                db.rollback();
            return false;
        }
    }

    if (useTx && !db.commit()) {
        s_missionError = db.lastError().text();
        db.rollback();
        return false;
    }
    return true;
}

bool Mission::desaffecterPersonnel(int idMission)
{
    return affecterPersonnel(idMission, 0);
}

bool Mission::desaffecterVehicule(int idMission)
{
    return affecterVehicule(idMission, 0);
}

QSqlQueryModel *Mission::getPersonnelAffecte(int idMission)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "SELECT p.ID_PERSONNEL, p.NOM, p.PRENOM, p.GRADE, p.POSTE, p.ROLE "
        "FROM MISSION m JOIN PERSONNEL p ON p.ID_PERSONNEL = m.ID_PERSONNEL "
        "WHERE m.ID_MISSION = :id"));
    query.bindValue(QStringLiteral(":id"), idMission);
    query.exec();
    model->setQuery(std::move(query));
    return model;
}

QSqlQueryModel *Mission::getVehiculesAffectes(int idMission)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return model;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "SELECT v.ID_VEHICULE, v.IMMATRICULATION, v.TYPE_VEHICULE, v.MODELE, v.ETAT "
        "FROM MISSION m JOIN VEHICULE v ON v.ID_VEHICULE = m.ID_VEHICULE "
        "WHERE m.ID_MISSION = :id"));
    query.bindValue(QStringLiteral(":id"), idMission);
    query.exec();
    model->setQuery(std::move(query));
    return model;
}
