#ifndef CONNECTION_H
#define CONNECTION_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

class Connection
{
public:
    // Singleton : point d'acces unique (Meyers Singleton)
    static Connection& createInstance();

    // Methode pour etablir la connexion
    bool createConnect();

    // Methode pour fermer la connexion
    void closeConnect();

    // Getter pour la base de donnees
    QSqlDatabase getDatabase();

    // Empecher copie et affectation
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

private:
    // Constructeur prive (Singleton)
    Connection();

    QSqlDatabase db;
};

#endif // CONNECTION_H
