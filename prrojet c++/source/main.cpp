#include "mainwindow.h"
#include "connection.h"
#include <QApplication>
#include <QIcon>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("Smart Fire Station Management");
    a.setOrganizationName("Team 2A");
    a.setWindowIcon(QIcon(":/ressources/logo.png"));

    // Connexion Oracle via Singleton (patron Meyers)
    Connection& c = Connection::createInstance();

    if (c.createConnect()) {
        QMessageBox::information(nullptr, "Connexion",
            "Connexion a la base de donnees Oracle reussie !");
    } else {
        QMessageBox::critical(nullptr, "Erreur",
            "Echec de la connexion a la base de donnees.\n"
            "Verifiez la source ODBC, le nom d'utilisateur et le mot de passe.");
    }

    MainWindow w;
    w.setWindowTitle("Smart Fire Station Management");
    w.showMaximized();

    return a.exec();
}
