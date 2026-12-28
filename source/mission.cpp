#include "mission.h"
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlError>
#include <QDebug>

Mission::Mission()
    : m_id(0), m_priorite("Moyenne"), m_etat("Planifiee")
{
}

Mission::Mission(int id, const QString &intitule, const QString &typeIntervention,
                 const QString &lieu, const QDate &date, const QString &priorite,
                 const QString &etat, const QString &description)
    : m_id(id), m_intitule(intitule), m_typeIntervention(typeIntervention),
      m_lieu(lieu), m_date(date), m_priorite(priorite), m_etat(etat),
      m_description(description)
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

// --- Setters ---
void Mission::setId(int id) { m_id = id; }
void Mission::setIntitule(const QString &intitule) { m_intitule = intitule; }
void Mission::setTypeIntervention(const QString &typeIntervention) { m_typeIntervention = typeIntervention; }
void Mission::setLieu(const QString &lieu) { m_lieu = lieu; }
void Mission::setDate(const QDate &date) { m_date = date; }
void Mission::setPriorite(const QString &priorite) { m_priorite = priorite; }
void Mission::setEtat(const QString &etat) { m_etat = etat; }
void Mission::setDescription(const QString &description) { m_description = description; }

// --- CRUD (Oracle - nouvelle base) ---
bool Mission::ajouter()
{
    QSqlQuery query;

    if (m_id > 0) {
        // ID fourni manuellement par l'utilisateur
        query.prepare("INSERT INTO MISSION (ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, DATE_MISSION, "
                      "PRIORITE, ETAT, DESCRIPTION) "
                      "VALUES (:id, :intitule, :type, :lieu, TO_DATE(:date, 'YYYY-MM-DD'), "
                      ":priorite, :etat, :desc)");
        query.bindValue(":id", m_id);
    } else {
        // ID auto-genere par le trigger Oracle (SEQ_MISSION)
        query.prepare("INSERT INTO MISSION (INTITULE, TYPE_INTERVENTION, LIEU, DATE_MISSION, "
                      "PRIORITE, ETAT, DESCRIPTION) "
                      "VALUES (:intitule, :type, :lieu, TO_DATE(:date, 'YYYY-MM-DD'), "
                      ":priorite, :etat, :desc)");
    }

    query.bindValue(":intitule", m_intitule);
    query.bindValue(":type", m_typeIntervention);
    query.bindValue(":lieu", m_lieu);
    query.bindValue(":date", m_date.toString("yyyy-MM-dd"));
    query.bindValue(":priorite", m_priorite);
    query.bindValue(":etat", m_etat);
    query.bindValue(":desc", m_description);

    if (!query.exec()) {
        qDebug() << "Erreur ajout mission:" << query.lastError().text();
        return false;
    }
    return true;
}

bool Mission::modifier()
{
    QSqlQuery query;
    query.prepare("UPDATE MISSION SET INTITULE=:intitule, TYPE_INTERVENTION=:type, "
                  "LIEU=:lieu, DATE_MISSION=TO_DATE(:date, 'YYYY-MM-DD'), PRIORITE=:priorite, "
                  "ETAT=:etat, DESCRIPTION=:desc WHERE ID_MISSION=:id");
    query.bindValue(":id", m_id);
    query.bindValue(":intitule", m_intitule);
    query.bindValue(":type", m_typeIntervention);
    query.bindValue(":lieu", m_lieu);
    query.bindValue(":date", m_date.toString("yyyy-MM-dd"));
    query.bindValue(":priorite", m_priorite);
    query.bindValue(":etat", m_etat);
    query.bindValue(":desc", m_description);

    if (!query.exec()) {
        qDebug() << "Erreur modification mission:" << query.lastError().text();
        return false;
    }
    return true;
}

bool Mission::supprimer(int id)
{
    QSqlQuery query;
    // Les tables d'association sont en ON DELETE CASCADE
    query.prepare("DELETE FROM MISSION WHERE ID_MISSION=:id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qDebug() << "Erreur suppression mission:" << query.lastError().text();
        return false;
    }
    return true;
}

QSqlQueryModel* Mission::afficher()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
                    "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD') AS DATE_MISSION, "
                    "PRIORITE, ETAT, DESCRIPTION FROM MISSION ORDER BY ID_MISSION");
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Intitule"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Type"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Lieu"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date"));
    model->setHeaderData(5, Qt::Horizontal, QObject::tr("Priorite"));
    model->setHeaderData(6, Qt::Horizontal, QObject::tr("Etat"));
    model->setHeaderData(7, Qt::Horizontal, QObject::tr("Description"));
    return model;
}

// --- Recherche ---
QSqlQueryModel* Mission::rechercher(const QString &text)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QSqlQuery query;
    query.prepare("SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
                  "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD') AS DATE_MISSION, "
                  "PRIORITE, ETAT, DESCRIPTION FROM MISSION WHERE "
                  "TO_CHAR(ID_MISSION) LIKE :s1 OR "
                  "UPPER(TYPE_INTERVENTION) LIKE UPPER(:s2) OR "
                  "UPPER(LIEU) LIKE UPPER(:s3) OR "
                  "UPPER(INTITULE) LIKE UPPER(:s4)");
    QString searchTerm = "%" + text + "%";
    query.bindValue(":s1", searchTerm);
    query.bindValue(":s2", searchTerm);
    query.bindValue(":s3", searchTerm);
    query.bindValue(":s4", searchTerm);
    query.exec();
    model->setQuery(std::move(query));

    model->setHeaderData(0, Qt::Horizontal, "ID");
    model->setHeaderData(1, Qt::Horizontal, "Intitule");
    model->setHeaderData(2, Qt::Horizontal, "Type");
    model->setHeaderData(3, Qt::Horizontal, "Lieu");
    model->setHeaderData(4, Qt::Horizontal, "Date");
    model->setHeaderData(5, Qt::Horizontal, "Priorite");
    model->setHeaderData(6, Qt::Horizontal, "Etat");
    model->setHeaderData(7, Qt::Horizontal, "Description");
    return model;
}

// --- Tri ---
QSqlQueryModel* Mission::trier(int critere)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QString baseQuery = "SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
                        "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD') AS DATE_MISSION, "
                        "PRIORITE, ETAT, DESCRIPTION FROM MISSION ";
    QString orderBy;

    switch (critere) {
    case 0: orderBy = "ORDER BY ID_MISSION ASC"; break;
    case 1: orderBy = "ORDER BY CASE PRIORITE "
                      "WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END ASC"; break;
    case 2: orderBy = "ORDER BY CASE PRIORITE "
                      "WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END DESC"; break;
    case 3: orderBy = "ORDER BY ETAT ASC"; break;
    case 4: orderBy = "ORDER BY DATE_MISSION DESC"; break;
    case 5: orderBy = "ORDER BY DATE_MISSION ASC"; break;
    default: orderBy = "ORDER BY ID_MISSION ASC"; break;
    }

    model->setQuery(baseQuery + orderBy);

    model->setHeaderData(0, Qt::Horizontal, "ID");
    model->setHeaderData(1, Qt::Horizontal, "Intitule");
    model->setHeaderData(2, Qt::Horizontal, "Type");
    model->setHeaderData(3, Qt::Horizontal, "Lieu");
    model->setHeaderData(4, Qt::Horizontal, "Date");
    model->setHeaderData(5, Qt::Horizontal, "Priorite");
    model->setHeaderData(6, Qt::Horizontal, "Etat");
    model->setHeaderData(7, Qt::Horizontal, "Description");
    return model;
}

// --- Priorisation automatique ---
QSqlQueryModel* Mission::priorisation()
{
    QSqlQueryModel *model = new QSqlQueryModel();
    model->setQuery("SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
                    "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD') AS DATE_MISSION, "
                    "PRIORITE, ETAT, DESCRIPTION FROM MISSION ORDER BY "
                    "CASE PRIORITE WHEN 'Haute' THEN 1 WHEN 'Moyenne' THEN 2 WHEN 'Basse' THEN 3 END, "
                    "CASE ETAT WHEN 'En cours' THEN 1 WHEN 'Planifiee' THEN 2 "
                    "WHEN 'Terminee' THEN 3 WHEN 'Annulee' THEN 4 END");

    model->setHeaderData(0, Qt::Horizontal, "ID");
    model->setHeaderData(1, Qt::Horizontal, "Intitule");
    model->setHeaderData(2, Qt::Horizontal, "Type");
    model->setHeaderData(3, Qt::Horizontal, "Lieu");
    model->setHeaderData(4, Qt::Horizontal, "Date");
    model->setHeaderData(5, Qt::Horizontal, "Priorite");
    model->setHeaderData(6, Qt::Horizontal, "Etat");
    model->setHeaderData(7, Qt::Horizontal, "Description");
    return model;
}

// --- Proposition d'affectation ---
QString Mission::proposerAffectation(int idMission)
{
    // Recuperer le type de la mission
    QSqlQuery qType;
    qType.prepare("SELECT TYPE_INTERVENTION FROM MISSION WHERE ID_MISSION=:id");
    qType.bindValue(":id", idMission);
    qType.exec();

    QString type = "Autre";
    if (qType.next()) type = qType.value(0).toString();

    QString message = "Proposition d'affectation pour la mission #" + QString::number(idMission) + "\n";
    message += "Type : " + type + "\n\n";

    // Personnel disponible
    message += "Personnel disponible :\n";
    QSqlQuery qPers("SELECT ID_PERSONNEL, NOM, PRENOM, GRADE FROM PERSONNEL "
                    "WHERE DISPONIBILITE = 'Disponible' AND ID_PERSONNEL NOT IN "
                    "(SELECT ID_PERSONNEL FROM MISSION_PERSONNEL WHERE ID_MISSION IN "
                    "(SELECT ID_MISSION FROM MISSION WHERE ETAT IN ('Planifiee','En cours')))");
    int count = 0;
    while (qPers.next() && count < 6) {
        message += "  - " + qPers.value(1).toString() + " " + qPers.value(2).toString()
                 + " (" + qPers.value(3).toString() + ")\n";
        count++;
    }
    if (count == 0) message += "  (aucun disponible)\n";

    // Vehicules disponibles
    message += "\nVehicules disponibles :\n";
    QSqlQuery qVeh("SELECT ID_VEHICULE, IMMATRICULATION, TYPE_VEHICULE, MODELE FROM VEHICULE "
                   "WHERE DISPONIBILITE = 'Disponible' AND ETAT = 'Operationnel'");
    count = 0;
    while (qVeh.next() && count < 4) {
        message += "  - " + qVeh.value(1).toString() + " | " + qVeh.value(2).toString()
                 + " | " + qVeh.value(3).toString() + "\n";
        count++;
    }
    if (count == 0) message += "  (aucun disponible)\n";

    return message;
}

// --- Statistiques ---
int Mission::compterTotal()
{
    QSqlQuery q("SELECT COUNT(*) FROM MISSION");
    if (q.next()) return q.value(0).toInt();
    return 0;
}

int Mission::compterParEtat(const QString &etat)
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM MISSION WHERE ETAT=:e");
    q.bindValue(":e", etat);
    q.exec();
    if (q.next()) return q.value(0).toInt();
    return 0;
}

int Mission::compterParPriorite(const QString &priorite)
{
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM MISSION WHERE PRIORITE=:p");
    q.bindValue(":p", priorite);
    q.exec();
    if (q.next()) return q.value(0).toInt();
    return 0;
}

// --- Affectation ressources ---
bool Mission::affecterPersonnel(int idMission, int idPersonnel)
{
    QSqlQuery query;
    query.prepare("INSERT INTO MISSION_PERSONNEL (ID_MISSION, ID_PERSONNEL) VALUES (:m, :p)");
    query.bindValue(":m", idMission);
    query.bindValue(":p", idPersonnel);
    return query.exec();
}

bool Mission::affecterVehicule(int idMission, int idVehicule)
{
    QSqlQuery query;
    query.prepare("INSERT INTO MISSION_VEHICULE (ID_MISSION, ID_VEHICULE) VALUES (:m, :v)");
    query.bindValue(":m", idMission);
    query.bindValue(":v", idVehicule);
    return query.exec();
}

bool Mission::desaffecterPersonnel(int idMission, int idPersonnel)
{
    QSqlQuery query;
    query.prepare("DELETE FROM MISSION_PERSONNEL WHERE ID_MISSION=:m AND ID_PERSONNEL=:p");
    query.bindValue(":m", idMission);
    query.bindValue(":p", idPersonnel);
    return query.exec();
}

bool Mission::desaffecterVehicule(int idMission, int idVehicule)
{
    QSqlQuery query;
    query.prepare("DELETE FROM MISSION_VEHICULE WHERE ID_MISSION=:m AND ID_VEHICULE=:v");
    query.bindValue(":m", idMission);
    query.bindValue(":v", idVehicule);
    return query.exec();
}

QSqlQueryModel* Mission::getPersonnelAffecte(int idMission)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QSqlQuery query;
    query.prepare("SELECT p.ID_PERSONNEL, p.NOM, p.PRENOM, p.GRADE, p.POSTE "
                  "FROM PERSONNEL p "
                  "JOIN MISSION_PERSONNEL mp ON mp.ID_PERSONNEL = p.ID_PERSONNEL "
                  "WHERE mp.ID_MISSION = :id");
    query.bindValue(":id", idMission);
    query.exec();
    model->setQuery(std::move(query));
    return model;
}

QSqlQueryModel* Mission::getVehiculesAffectes(int idMission)
{
    QSqlQueryModel *model = new QSqlQueryModel();
    QSqlQuery query;
    query.prepare("SELECT v.ID_VEHICULE, v.IMMATRICULATION, v.TYPE_VEHICULE, v.MODELE "
                  "FROM VEHICULE v "
                  "JOIN MISSION_VEHICULE mv ON mv.ID_VEHICULE = v.ID_VEHICULE "
                  "WHERE mv.ID_MISSION = :id");
    query.bindValue(":id", idMission);
    query.exec();
    model->setQuery(std::move(query));
    return model;
}
