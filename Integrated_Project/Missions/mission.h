#ifndef MISSION_H
#define MISSION_H

// =====================================================================
//  SMART FIRE STATION - Module 3 : Gestion des missions
//  Adapted to authoritative database (1).sql schema:
//    MISSION(id_mission, intitule, type_intervention, lieu, date_mission,
//            priorite, etat, description, id_personnel, id_vehicule)
//  Uses centralized DatabaseManager and Oracle transactions.
//  NO MISSION_PERSONNEL or MISSION_VEHICULE tables.
// =====================================================================

#include <QDate>
#include <QSqlQueryModel>
#include <QString>

class Mission
{
public:
    Mission();
    Mission(int id, const QString &intitule, const QString &typeIntervention,
            const QString &lieu, const QDate &date, const QString &priorite,
            const QString &etat, const QString &description,
            int idPersonnel = 0, int idVehicule = 0);

    // Getters
    int getId() const;
    QString getIntitule() const;
    QString getTypeIntervention() const;
    QString getLieu() const;
    QDate getDate() const;
    QString getPriorite() const;
    QString getEtat() const;
    QString getDescription() const;
    int getIdPersonnel() const;
    int getIdVehicule() const;

    // Setters
    void setId(int id);
    void setIntitule(const QString &intitule);
    void setTypeIntervention(const QString &typeIntervention);
    void setLieu(const QString &lieu);
    void setDate(const QDate &date);
    void setPriorite(const QString &priorite);
    void setEtat(const QString &etat);
    void setDescription(const QString &description);
    void setIdPersonnel(int idPersonnel);
    void setIdVehicule(int idVehicule);

    // CRUD operations (Oracle, authoritative schema)
    bool ajouter();
    bool modifier();
    bool supprimer(int id);
    static bool trouver(int id, Mission &out);
    QSqlQueryModel *afficher();

    // Recherche et tri
    QSqlQueryModel *rechercher(const QString &text);
    QSqlQueryModel *trier(int critere);

    // Metiers innovants
    QSqlQueryModel *priorisation();
    QString proposerAffectation(int idMission);

    // Statistiques
    int compterParEtat(const QString &etat);
    int compterParPriorite(const QString &priorite);
    int compterTotal();

    // Affectation ressources (via MISSION.id_personnel / MISSION.id_vehicule + transactions)
    bool affecterPersonnel(int idMission, int idPersonnel);
    bool affecterVehicule(int idMission, int idVehicule);
    bool desaffecterPersonnel(int idMission);
    bool desaffecterVehicule(int idMission);
    QSqlQueryModel *getPersonnelAffecte(int idMission);
    QSqlQueryModel *getVehiculesAffectes(int idMission);

    static QString derniereErreur();

private:
    int m_id;
    QString m_intitule;
    QString m_typeIntervention;
    QString m_lieu;
    QDate m_date;
    QString m_priorite;
    QString m_etat;
    QString m_description;
    int m_idPersonnel; // 0 = SQL NULL
    int m_idVehicule;  // 0 = SQL NULL
};

#endif // MISSION_H
