#include "rfidservice.h"
#include "rfidprotocol.h"

#include <QSqlError>
#include <QSqlQuery>

namespace {
QString normaliserDisponibilite(const QString &brut)
{
    QString texte = brut.trimmed().toLower();
    texte.replace('_', ' ');
    if (texte == "disponible")
        return "Disponible";
    if (texte == "en mission")
        return "En mission";
    if (texte.contains("maintenance"))
        return "En maintenance";
    return brut.trimmed();
}
}

RfidVehicleInfo RfidService::lookup(const QSqlDatabase &db, const QString &uid)
{
    RfidVehicleInfo info;
    QSqlQuery query(db);
    query.prepare("SELECT v.id_vehicule, v.immatriculation, v.disponibilite "
                  "FROM rfid_vehicule r "
                  "JOIN vehicule v ON v.id_vehicule = r.id_vehicule "
                  "WHERE r.rfid_uid = :uid");
    query.bindValue(":uid", uid);
    if (!query.exec()) {
        info.error = query.lastError().text();
        return info;
    }
    if (!query.next())
        return info;

    info.found = true;
    info.id = query.value(0).toInt();
    info.immatriculation = query.value(1).toString();
    info.rawStatus = query.value(2).toString();
    info.status = normaliserDisponibilite(info.rawStatus);
    return info;
}

RfidToggleResult RfidService::toggle(QSqlDatabase db, const QString &uid)
{
    RfidToggleResult result;
    result.uid = uid;

    const RfidVehicleInfo info = lookup(db, uid);
    if (!info.error.isEmpty()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = info.error;
        return result;
    }
    if (!info.found) {
        result.outcome = RfidToggleResult::UnknownCard;
        return result;
    }

    result.vehicleId = info.id;
    result.immatriculation = info.immatriculation;
    result.oldStatus = info.status;

    if (info.status == "Disponible")
        result.newStatus = "En mission";
    else if (info.status == "En mission")
        result.newStatus = "Disponible";
    else {
        result.outcome = RfidToggleResult::UnsupportedStatus;
        result.error = QString("Statut Oracle non modifiable par RFID : %1.").arg(info.rawStatus);
        return result;
    }

    if (!db.transaction()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = "Impossible de démarrer la transaction Oracle : " + db.lastError().text();
        return result;
    }

    {
        QSqlQuery update(db);
        update.prepare("UPDATE vehicule SET disponibilite = :nouvelle "
                       "WHERE id_vehicule = :id AND disponibilite = :ancienne "
                       "AND EXISTS (SELECT 1 FROM rfid_vehicule "
                       "            WHERE rfid_uid = :uid AND id_vehicule = :id)");
        update.bindValue(":nouvelle", result.newStatus);
        update.bindValue(":id", info.id);
        update.bindValue(":ancienne", info.rawStatus);
        update.bindValue(":uid", result.uid);
        if (!update.exec()) {
            result.outcome = RfidToggleResult::DatabaseError;
            result.error = "Mise à jour Oracle impossible : " + update.lastError().text();
            db.rollback();
            return result;
        }

        if (update.numRowsAffected() == 0) {
            result.outcome = RfidToggleResult::ConcurrentChange;
            result.error = "Le statut a été modifié entre la lecture et la mise à jour.";
            db.rollback();
            return result;
        }

        if (update.numRowsAffected() < 0) {
            QSqlQuery verification(db);
            verification.prepare("SELECT disponibilite FROM vehicule WHERE id_vehicule = :id");
            verification.bindValue(":id", info.id);
            if (!verification.exec() || !verification.next()
                || normaliserDisponibilite(verification.value(0).toString()) != result.newStatus) {
                result.outcome = RfidToggleResult::ConcurrentChange;
                result.error = "Impossible de confirmer la mise à jour Oracle.";
                db.rollback();
                return result;
            }
        }
    }

    if (!db.commit()) {
        result.outcome = RfidToggleResult::DatabaseError;
        result.error = "Validation Oracle impossible : " + db.lastError().text();
        db.rollback();
        return result;
    }

    result.outcome = RfidToggleResult::Updated;
    result.error.clear();
    return result;
}

RfidAssociationResult RfidService::associate(QSqlDatabase db, const QString &uid,
                                             int vehicleId)
{
    RfidAssociationResult result;
    result.uid = uid;
    result.vehicleId = vehicleId;

    if (vehicleId <= 0) {
        result.outcome = RfidAssociationResult::VehicleNotFound;
        result.error = "Sélectionnez un véhicule.";
        return result;
    }
    if (!db.isOpen()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Oracle n'est pas connecté.";
        return result;
    }
    if (!db.transaction()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Impossible de démarrer la transaction Oracle : " + db.lastError().text();
        return result;
    }

    {
        QSqlQuery vehicle(db);
        vehicle.prepare("SELECT immatriculation FROM vehicule WHERE id_vehicule = :id");
        vehicle.bindValue(":id", vehicleId);
        if (!vehicle.exec()) {
            result.error = "Lecture du véhicule impossible : " + vehicle.lastError().text();
        } else if (!vehicle.next()) {
            result.outcome = RfidAssociationResult::VehicleNotFound;
            result.error = "Véhicule introuvable dans Oracle.";
        } else {
            result.immatriculation = vehicle.value(0).toString();
        }
    }

    if (!result.error.isEmpty() || result.outcome == RfidAssociationResult::VehicleNotFound) {
        db.rollback();
        if (result.error.isEmpty())
            result.error = "Véhicule introuvable dans Oracle.";
        return result;
    }

    bool dejaAssociee = false;
    {
        QSqlQuery carte(db);
        carte.prepare("SELECT id_vehicule FROM rfid_vehicule WHERE rfid_uid = :uid");
        carte.bindValue(":uid", uid);
        if (!carte.exec()) {
            result.error = "Lecture de l'association RFID impossible : " + carte.lastError().text();
        } else if (carte.next()) {
            if (carte.value(0).toInt() == vehicleId) {
                dejaAssociee = true;
                result.outcome = RfidAssociationResult::AlreadyAssociated;
            } else {
                result.error = "Cette carte RFID est déjà associée à un autre véhicule.";
            }
        }
    }
    if (!result.error.isEmpty()) {
        db.rollback();
        return result;
    }
    if (dejaAssociee) {
        db.rollback();
        return result;
    }

    QString ancienUid;
    {
        QSqlQuery actuelle(db);
        actuelle.prepare("SELECT rfid_uid FROM rfid_vehicule WHERE id_vehicule = :id");
        actuelle.bindValue(":id", vehicleId);
        if (!actuelle.exec()) {
            result.error = "Lecture de la carte actuelle impossible : " + actuelle.lastError().text();
        } else if (actuelle.next()) {
            ancienUid = actuelle.value(0).toString();
        }
    }
    if (!result.error.isEmpty()) {
        db.rollback();
        return result;
    }

    if (ancienUid.isEmpty()) {
        QSqlQuery insertion(db);
        insertion.prepare("INSERT INTO rfid_vehicule (rfid_uid, id_vehicule) VALUES (:uid, :id)");
        insertion.bindValue(":uid", uid);
        insertion.bindValue(":id", vehicleId);
        if (!insertion.exec())
            result.error = "Association RFID impossible : " + insertion.lastError().text();
        else
            result.outcome = RfidAssociationResult::Associated;
    } else {
        QSqlQuery remplacement(db);
        remplacement.prepare("UPDATE rfid_vehicule SET rfid_uid = :uid "
                             "WHERE id_vehicule = :id AND rfid_uid = :ancien");
        remplacement.bindValue(":uid", uid);
        remplacement.bindValue(":id", vehicleId);
        remplacement.bindValue(":ancien", ancienUid);
        if (!remplacement.exec())
            result.error = "Remplacement de la carte RFID impossible : " + remplacement.lastError().text();
        else if (remplacement.numRowsAffected() == 0)
            result.error = "L'association du véhicule a été modifiée entre-temps.";
        else
            result.outcome = RfidAssociationResult::Reassociated;
    }

    if (!result.error.isEmpty()) {
        db.rollback();
        result.outcome = RfidAssociationResult::DatabaseError;
        return result;
    }
    if (!db.commit()) {
        result.outcome = RfidAssociationResult::DatabaseError;
        result.error = "Validation Oracle impossible : " + db.lastError().text();
        db.rollback();
        return result;
    }
    return result;
}
