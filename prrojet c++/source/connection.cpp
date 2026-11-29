#include "connection.h"

// Constructeur prive : configure la connexion ODBC vers Oracle
Connection::Connection()
{
    db = QSqlDatabase::addDatabase("QODBC");
}

// Meyers Singleton : instance unique creee au premier appel
Connection& Connection::createInstance()
{
    static Connection instance;
    return instance;
}

// Etablir la connexion avec la source de donnees ODBC
bool Connection::createConnect()
{
    // === PARAMETRES A MODIFIER SELON VOTRE CONFIGURATION ===
    db.setDatabaseName("Source_Projet2A");  // Nom de la source ODBC creee dans le Panneau de configuration
    db.setUserName("abdelmajid");           // Nom d'utilisateur Oracle (cree dans SQL Developer)
    db.setPassword("esprit18");             // Mot de passe de l'utilisateur Oracle

    if (db.open()) {
        qDebug() << "Connexion a la base de donnees Oracle reussie !";
        return true;
    } else {
        qDebug() << "Echec de la connexion :" << db.lastError().text();
        return false;
    }
}

// Fermer la connexion
void Connection::closeConnect()
{
    if (db.isOpen()) {
        db.close();
        qDebug() << "Connexion fermee.";
    }
}

// Retourner l'objet QSqlDatabase
QSqlDatabase Connection::getDatabase()
{
    return db;
}
