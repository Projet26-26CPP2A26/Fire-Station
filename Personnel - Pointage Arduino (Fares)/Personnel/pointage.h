#ifndef POINTAGE_H
#define POINTAGE_H

// =====================================================================
//  SMART FIRE STATION - MODULE POINTAGE (registre de presence)
//  Pont entre la borne Arduino (clavier 4x4) et la base Oracle.
//
//  Repartition des responsabilites :
//    - Arduino_Pointage.ino : lit le clavier et envoie "ID:<code>\n" ;
//    - ce module            : valide la trame, applique la regle metier
//                             ENTREE / SORTIE et ecrit dans Oracle ;
//    - MainWindow           : recoit le signal QSerialPort::readyRead,
//                             appelle ce module et affiche le resultat.
//
//  Aucune dependance aux widgets ici : toute la logique est testable
//  separement de l'interface.
// =====================================================================

#include <QByteArray>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QString>
#include <QStringList>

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

#endif // POINTAGE_H
