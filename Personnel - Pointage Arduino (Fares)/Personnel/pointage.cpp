#include "pointage.h"

#include <QColor>
#include <QDebug>
#include <QFont>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

static QString s_erreurPointage;

// =====================================================================
//  POINTAGEMODEL : formatage de l'historique des pointages
// =====================================================================
QVariant PointageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const int colonne = index.column();
    const QVariant brut = QSqlQueryModel::data(index, Qt::DisplayRole);

    if (role == Qt::DisplayRole) {
        if (colonne == 3)
            return Pointage::libelleSens(brut.toString());
        return brut;
    }

    if (colonne == 3 && role == Qt::ForegroundRole) {
        const QString sens = brut.toString().trimmed().toUpper();
        if (sens == "ENTREE")
            return QColor("#2E7D32");
        if (sens == "SORTIE")
            return QColor("#1F4E79");
    }

    if (colonne == 3 && role == Qt::FontRole) {
        QFont police;
        police.setBold(true);
        return police;
    }

    return QSqlQueryModel::data(index, role);
}

// =====================================================================
//  DECOUPAGE ET VALIDATION DES TRAMES SERIE
// =====================================================================
QStringList Pointage::decouperTrames(QByteArray &tampon)
{
    // Le port serie livre des octets sans notion de "ligne" : on accumule
    // dans le tampon et on n'extrait que les lignes completes ('\n').
    // Ce qui reste (trame partielle) attend le prochain signal readyRead.
    QStringList lignes;
    int pos = -1;
    while ((pos = tampon.indexOf('\n')) != -1) {
        QByteArray ligneBrute = tampon.left(pos);
        tampon.remove(0, pos + 1);
        QString ligne = QString::fromUtf8(ligneBrute).trimmed();
        if (!ligne.isEmpty())
            lignes.append(ligne);
    }
    return lignes;
}

bool Pointage::estTrameId(const QString &ligne)
{
    // Une trame valide envoyee par l'Arduino commence toujours par "ID:"
    // (voir la touche '#' dans Arduino_Pointage.ino).
    return ligne.trimmed().startsWith("ID:");
}

bool Pointage::extraireCodeBadge(const QString &ligne, QString &codeOut)
{
    // Le .ino limite deja la saisie a 6 chiffres, mais on revalide cote PC :
    // ne jamais faire confiance a ce qui arrive du port serie.
    // Format attendu : ID: puis 1 a 6 chiffres, rien d'autre.
    const QString propre = ligne.trimmed();
    if (!estTrameId(propre))
        return false;

    static const QRegularExpression re("^ID:([0-9]{1,6})$");
    const QRegularExpressionMatch match = re.match(propre);
    if (!match.hasMatch())
        return false;

    codeOut = match.captured(1);
    return true;
}

// =====================================================================
//  REGLE D'ALTERNANCE ENTREE / SORTIE
// =====================================================================
QString Pointage::calculerProchainSens(const QString &dernierSensAujourdhui)
{
    // Regle metier (equivalent d'une pointeuse) :
    //   - aucun pointage aujourd'hui -> l'agent arrive   -> ENTREE
    //   - dernier pointage = SORTIE  -> il revient       -> ENTREE
    //   - dernier pointage = ENTREE  -> il repart        -> SORTIE
    // Exemple : 08:00 ENTREE, 12:00 SORTIE, 13:00 ENTREE, 17:00 SORTIE.
    const QString dernier = dernierSensAujourdhui.trimmed().toUpper();
    if (dernier.isEmpty() || dernier == "SORTIE")
        return QStringLiteral("ENTREE");
    return QStringLiteral("SORTIE");
}

QString Pointage::libelleSens(const QString &sens)
{
    const QString s = sens.trimmed().toUpper();
    if (s == "ENTREE")
        return QStringLiteral("ENTRÉE");
    if (s == "SORTIE")
        return QStringLiteral("SORTIE");
    return sens;
}

// =====================================================================
//  VERIFICATION DU SCHEMA ORACLE (ADDITIF)
// =====================================================================
bool Pointage::schemaPret(QString *details, const QSqlDatabase &db)
{
    // Pas de table POINTAGE : le dernier passage de chaque agent est stocke
    // directement dans sa ligne PERSONNEL (DERNIER_POINTAGE + DERNIER_SENS).
    // On verifie que migration_pointage_arduino.sql a bien ete jouee :
    //   - colonne PERSONNEL.CODE_BADGE
    //   - colonnes PERSONNEL.DERNIER_POINTAGE et PERSONNEL.DERNIER_SENS
    // Sans cela, les requetes echoueraient avec une erreur Oracle peu lisible,
    // donc on affiche un message clair a l'utilisateur.
    if (!db.isOpen()) {
        if (details)
            *details = QStringLiteral("Connexion à la base Oracle fermée.");
        return false;
    }

    QSqlQuery qCol(db);
    if (!qCol.exec("SELECT COUNT(*) FROM user_tab_columns "
                   "WHERE table_name = 'PERSONNEL' "
                   "AND column_name IN ('CODE_BADGE', 'DERNIER_POINTAGE', 'DERNIER_SENS')")
        || !qCol.next()) {
        s_erreurPointage = qCol.lastError().text();
        if (details)
            *details = s_erreurPointage;
        return false;
    }
    if (qCol.value(0).toInt() < 3) {
        if (details)
            *details = QStringLiteral("Colonnes manquantes sur PERSONNEL (CODE_BADGE, DERNIER_POINTAGE, DERNIER_SENS). "
                                      "Exécutez migration_pointage_arduino.sql dans SQL Developer.");
        return false;
    }

    return true;
}

// =====================================================================
//  ENREGISTREMENT D'UN POINTAGE DANS ORACLE
// =====================================================================
bool Pointage::enregistrerPointage(const QString &codeBadge, PointageResultat &resultat, const QSqlDatabase &db)
{
    resultat = PointageResultat();
    const QString code = codeBadge.trimmed();
    resultat.codeBadge = code;

    static const QRegularExpression reCode("^[0-9]{1,6}$");
    if (!reCode.match(code).hasMatch()) {
        resultat.statut = PointageResultat::TrameInvalide;
        resultat.messageErreur = QStringLiteral("ID invalide (1 à 6 chiffres requis).");
        return false;
    }

    if (!db.isOpen()) {
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = QStringLiteral("Base de données non connectée.");
        return false;
    }

    // 1. Le badge saisi doit correspondre a un agent existant.
    //    CODE_BADGE est unique (index UQ_PERSONNEL_CODE_BADGE) ; TRIM pour
    //    tolerer d'eventuels espaces stockes en base.
    //    On lit en meme temps le dernier sens DU JOUR deja stocke dans la
    //    ligne PERSONNEL : CASE renvoie NULL si le dernier pointage date
    //    d'un autre jour (ou n'existe pas) -> on repart a zero -> ENTREE.
    QSqlQuery qPers(db);
    qPers.prepare("SELECT id_personnel, nom, prenom, grade, poste, code_badge, "
                  "       CASE WHEN TRUNC(dernier_pointage) = TRUNC(SYSDATE) "
                  "            THEN dernier_sens ELSE NULL END "
                  "FROM personnel WHERE TRIM(code_badge) = :code");
    qPers.bindValue(":code", code);

    if (!qPers.exec()) {
        s_erreurPointage = qPers.lastError().text();
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = s_erreurPointage;
        qDebug() << "Erreur recherche badge :" << s_erreurPointage;
        return false;
    }

    if (!qPers.next()) {
        resultat.statut = PointageResultat::IdInconnu;
        resultat.messageErreur = QString("ID inconnu (%1)").arg(code);
        return false;
    }

    const int idPersonnel = qPers.value(0).toInt();
    const QString nom = qPers.value(1).toString();
    const QString prenom = qPers.value(2).toString();
    const QString grade = qPers.value(3).toString();
    const QString poste = qPers.value(4).toString();
    const QString badgeBase = qPers.value(5).toString().trimmed();
    const QString dernierSens = qPers.value(6).toString();

    const QString nouveauSens = calculerProchainSens(dernierSens);

    // 2. Mise a jour de LA ligne de l'agent (pas de table separee) :
    //    DERNIER_POINTAGE = heure serveur (SYSDATE), DERNIER_SENS = ENTREE/SORTIE.
    QSqlQuery qUpdate(db);
    qUpdate.prepare("UPDATE personnel "
                    "SET dernier_pointage = SYSDATE, dernier_sens = :sens "
                    "WHERE id_personnel = :id");
    qUpdate.bindValue(":sens", nouveauSens);
    qUpdate.bindValue(":id", idPersonnel);

    if (!qUpdate.exec()) {
        s_erreurPointage = qUpdate.lastError().text();
        resultat.statut = PointageResultat::ErreurBase;
        resultat.messageErreur = s_erreurPointage;
        qDebug() << "Erreur mise a jour pointage :" << s_erreurPointage;
        return false;
    }

    resultat.statut = PointageResultat::Succes;
    resultat.idPersonnel = idPersonnel;
    resultat.codeBadge = badgeBase;
    resultat.nomComplet = prenom + " " + nom;
    resultat.grade = grade;
    resultat.poste = poste;
    resultat.sens = nouveauSens;
    resultat.dateHeure = QDateTime::currentDateTime();
    return true;
}

// =====================================================================
//  HISTORIQUE DES POINTAGES
// =====================================================================
QSqlQueryModel *Pointage::afficherHistorique(bool aujourdhuiSeulement, const QSqlDatabase &db)
{
    // Plus de table POINTAGE : chaque agent porte son dernier passage dans
    // PERSONNEL (DERNIER_POINTAGE / DERNIER_SENS). On affiche donc une ligne
    // par agent ayant deja pointe, du passage le plus recent au plus ancien.
    QString sql =
        "SELECT p.id_personnel, "
        "       p.prenom || ' ' || p.nom AS agent, "
        "       p.code_badge, "
        "       p.dernier_sens AS sens, "
        "       TO_CHAR(p.dernier_pointage, 'DD/MM/YYYY HH24:MI:SS') AS date_heure "
        "FROM personnel p "
        "WHERE p.dernier_pointage IS NOT NULL ";

    if (aujourdhuiSeulement)
        sql += "AND TRUNC(p.dernier_pointage) = TRUNC(SYSDATE) ";

    sql += "ORDER BY p.dernier_pointage DESC";

    QSqlQuery query(db);
    query.prepare(sql);
    if (!query.exec()) {
        s_erreurPointage = query.lastError().text();
        qDebug() << "Erreur afficherHistorique :" << s_erreurPointage;
    }

    PointageModel *model = new PointageModel();
    model->setQuery(std::move(query));
    model->setHeaderData(0, Qt::Horizontal, QObject::tr("ID"));
    model->setHeaderData(1, Qt::Horizontal, QObject::tr("Agent"));
    model->setHeaderData(2, Qt::Horizontal, QObject::tr("Code badge"));
    model->setHeaderData(3, Qt::Horizontal, QObject::tr("Sens"));
    model->setHeaderData(4, Qt::Horizontal, QObject::tr("Date et heure"));
    return model;
}

QString Pointage::derniereErreur()
{
    return s_erreurPointage;
}
