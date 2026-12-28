#pragma once

#include <QSqlDatabase>
#include <QString>

struct RfidVehicleInfo
{
    bool found = false;
    int id = 0;
    QString immatriculation;
    QString rawStatus;
    QString status;
    QString error;
};

struct RfidToggleResult
{
    enum Outcome {
        Updated,
        UnknownCard,
        UnsupportedStatus,
        ConcurrentChange,
        DatabaseError
    };

    Outcome outcome = DatabaseError;
    QString uid;
    int vehicleId = 0;
    QString immatriculation;
    QString oldStatus;
    QString newStatus;
    QString error;
};

struct RfidAssociationResult
{
    enum Outcome {
        Associated,
        Reassociated,
        AlreadyAssociated,
        VehicleNotFound,
        DatabaseError
    };

    Outcome outcome = DatabaseError;
    QString uid;
    int vehicleId = 0;
    QString immatriculation;
    QString error;
};

class RfidService
{
public:
    static RfidVehicleInfo lookup(const QSqlDatabase &db, const QString &uid);
    static RfidToggleResult toggle(QSqlDatabase db, const QString &uid);
    static RfidAssociationResult associate(QSqlDatabase db, const QString &uid,
                                           int vehicleId);
};
