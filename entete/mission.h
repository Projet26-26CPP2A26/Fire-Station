#ifndef MISSION_H
#define MISSION_H

#include <QString>
#include <QDate>
#include <QSqlQuery>
#include <QSqlQueryModel>

class Mission
{
public:
    Mission();
    Mission(int id, const QString &intitule, const QString &typeIntervention,
            const QString &lieu, const QDate &date, const QString &priorite,
            const QString &etat, const QString &description);

    // Getters
    int getId() const;
    QString getIntitule() const;
    QString getTypeIntervention() const;
    QString getLieu() const;
    QDate getDate() const;
    QString getPriorite() const;
    QString getEtat() const;
    QString getDescription() const;

    // Setters
    void setId(int id);
    void setIntitule(const QString &intitule);
    void setTypeIntervention(const QString &typeIntervention);
    void setLieu(const QString &lieu);
    void setDate(const QDate &date);
    void setPriorite(const QString &priorite);
    void setEtat(const QString &etat);
    void setDescription(const QString &description);

    // CRUD operations (Oracle)
    bool ajouter();
    bool modifier();
    bool supprimer(int id);
    QSqlQueryModel* afficher();

    // Recherche et tri
    QSqlQueryModel* rechercher(const QString &text);
    QSqlQueryModel* trier(int critere);

    // Metiers innovants
    QSqlQueryModel* priorisation();
    QString proposerAffectation(int idMission);

    // Statistiques
    int compterParEtat(const QString &etat);
    int compterParPriorite(const QString &priorite);
    int compterTotal();

    // Affectation ressources
    bool affecterPersonnel(int idMission, int idPersonnel);
    bool affecterVehicule(int idMission, int idVehicule);
    bool desaffecterPersonnel(int idMission, int idPersonnel);
    bool desaffecterVehicule(int idMission, int idVehicule);
    QSqlQueryModel* getPersonnelAffecte(int idMission);
    QSqlQueryModel* getVehiculesAffectes(int idMission);

private:
    int m_id;
    QString m_intitule;
    QString m_typeIntervention;
    QString m_lieu;
    QDate m_date;
    QString m_priorite;
    QString m_etat;
    QString m_description;
};

#endif // MISSION_H
