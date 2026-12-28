#include <QApplication>
#include <QAbstractButton>
#include <QComboBox>
#include <QDialog>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>

#include <cstdio>

#include "gsmartfirestation.h"

namespace {
bool confirmerSuppression = false;

void journaliserQt(QtMsgType type, const QMessageLogContext &, const QString &message)
{
    FILE *flux = type >= QtCriticalMsg ? stderr : stdout;
    const QByteArray texte = message.toLocal8Bit();
    std::fprintf(flux, "%s\n", texte.constData());
    std::fflush(flux);
}

bool exiger(bool condition, const QString &message)
{
    if (!condition)
        qCritical().noquote() << "ECHEC:" << message;
    return condition;
}

int ligneImmatriculation(QTableWidget *table, const QString &immatriculation)
{
    for (int row = 0; row < table->rowCount(); ++row) {
        if (table->item(row, 1) && table->item(row, 1)->text() == immatriculation)
            return row;
    }
    return -1;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    qInstallMessageHandler(journaliserQt);

    QTimer *dialogues = new QTimer(&app);
    QObject::connect(dialogues, &QTimer::timeout, &app, []() {
        QWidget *modal = QApplication::activeModalWidget();
        if (QInputDialog *saisie = qobject_cast<QInputDialog *>(modal)) {
            saisie->reject();
            return;
        }
        if (QMessageBox *message = qobject_cast<QMessageBox *>(modal)) {
            qInfo().noquote() << "DIALOG:" << message->windowTitle() << message->text();
            if (confirmerSuppression && message->text().contains("supprimer", Qt::CaseInsensitive)) {
                if (QAbstractButton *oui = message->button(QMessageBox::Yes))
                    oui->click();
                else
                    message->done(QMessageBox::Yes);
            } else {
                message->done(QMessageBox::Ok);
            }
        }
    });
    dialogues->start(10);

    GSmartFireStation fenetre;
    fenetre.show();
    QApplication::processEvents();

    QTableWidget *table = fenetre.findChild<QTableWidget *>("tableWidgetVehicules");
    if (!exiger(table != nullptr, "tableau des vehicules introuvable")
        || !exiger(table->rowCount() == 7, "les 7 vehicules de demonstration doivent etre charges")
        || !exiger(fenetre.findChild<QPushButton *>("btnConfigRfid") != nullptr,
                   "bouton RFID absent")
        || !exiger(fenetre.findChild<QLabel *>("rfidConnectionStatus") != nullptr,
                   "indicateur de connexion RFID absent")) {
        return 1;
    }

    QPushButton *ajouter = fenetre.findChild<QPushButton *>("btnAjouterVehicule");
    QPushButton *enregistrer = fenetre.findChild<QPushButton *>("btnSaveVehicle");
    QLineEdit *immatriculation = fenetre.findChild<QLineEdit *>("vehicleImmatInput");
    QLineEdit *modele = fenetre.findChild<QLineEdit *>("vehicleModelInput");
    if (!exiger(ajouter && enregistrer && immatriculation && modele,
                "champs du formulaire vehicule introuvables")) {
        return 1;
    }

    ajouter->click();
    immatriculation->setText("999 TUN 9999");
    modele->setText("Modele Test");
    enregistrer->click();
    QApplication::processEvents();

    int ligne = ligneImmatriculation(table, "999 TUN 9999");
    if (!exiger(table->rowCount() == 8 && ligne >= 0, "ajout CRUD de vehicule echoue")) {
        return 1;
    }

    table->selectRow(ligne);
    fenetre.findChild<QPushButton *>("btnModifierVehicule")->click();
    modele->setText("Modele Modifie");
    enregistrer->click();
    QApplication::processEvents();

    ligne = ligneImmatriculation(table, "999 TUN 9999");
    if (!exiger(table->rowCount() == 8 && ligne >= 0
                && table->item(ligne, 3)->text() == "Modele Modifie",
                "modification CRUD de vehicule echouee")) {
        return 1;
    }

    table->selectRow(ligne);
    confirmerSuppression = true;
    fenetre.findChild<QPushButton *>("btnSupprimerVehicule")->click();
    QApplication::processEvents();
    confirmerSuppression = false;

    if (!exiger(table->rowCount() == 7 && ligneImmatriculation(table, "999 TUN 9999") < 0,
                QString("suppression CRUD de vehicule echouee (lignes=%1, ligne=%2)")
                    .arg(table->rowCount()).arg(ligneImmatriculation(table, "999 TUN 9999")))) {
        return 1;
    }

    fenetre.findChild<QPushButton *>("btnConfigRfid")->click();
    QApplication::processEvents();
    bool dialogueRfidTrouve = false;
    for (QWidget *widget : QApplication::topLevelWidgets()) {
        if (QDialog *dialogue = qobject_cast<QDialog *>(widget)) {
            if (dialogue->windowTitle().contains("RFID")) {
                dialogueRfidTrouve = true;
                dialogue->close();
            }
        }
    }
    if (!exiger(dialogueRfidTrouve, "fenetre de configuration RFID introuvable"))
        return 1;

    qInfo() << "SMOKE OK: CRUD existant conserve, panneau RFID et fenetre RFID accessibles.";
    return 0;
}
