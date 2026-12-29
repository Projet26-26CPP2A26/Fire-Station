#include "rfiddialog.h"
#include "rfidmanager.h"
#include "rfidprotocol.h"
#include "vehicule.h"
#include "styleutils.h"
using SmartFireUtils::repolish;

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QVBoxLayout>

RfidDialog::RfidDialog(RfidManager *manager, const QList<Vehicule> &vehicules,
                       QWidget *parent)
    : QDialog(parent)
    , m_manager(manager)
    , m_vehicules(vehicules)
{
    setWindowTitle("RFID — connexion Arduino et association des cartes");
    resize(620, 430);

    QVBoxLayout *principal = new QVBoxLayout(this);

    QGroupBox *groupeConnexion = new QGroupBox("Connexion Arduino", this);
    QHBoxLayout *ligneConnexion = new QHBoxLayout;
    m_ports = new QComboBox(groupeConnexion);
    m_ports->setMinimumWidth(300);
    QPushButton *actualiser = new QPushButton("Actualiser", groupeConnexion);
    m_boutonConnexion = new QPushButton("Connecter", groupeConnexion);
    ligneConnexion->addWidget(m_ports, 1);
    ligneConnexion->addWidget(actualiser);
    ligneConnexion->addWidget(m_boutonConnexion);
    m_statutConnexion = new QLabel(groupeConnexion);
    m_statutConnexion->setWordWrap(true);
    QVBoxLayout *contenuConnexion = new QVBoxLayout(groupeConnexion);
    contenuConnexion->addLayout(ligneConnexion);
    contenuConnexion->addWidget(m_statutConnexion);
    principal->addWidget(groupeConnexion);

    QGroupBox *groupeAssociation = new QGroupBox("Association carte → véhicule", this);
    QFormLayout *formulaire = new QFormLayout(groupeAssociation);
    m_vehiculesCombo = new QComboBox(groupeAssociation);
    for (const Vehicule &vehicule : m_vehicules) {
        m_vehiculesCombo->addItem(
            QString("%1 — %2 (%3 %4)").arg(vehicule.id(), vehicule.immatriculation(),
                                            vehicule.type(), vehicule.modele()),
            vehicule.id().mid(1).toInt());
    }
    formulaire->addRow("Véhicule :", m_vehiculesCombo);
    m_detailVehicule = new QLabel(groupeAssociation);
    m_detailVehicule->setWordWrap(true);
    formulaire->addRow("État actuel :", m_detailVehicule);

    m_uid = new QLineEdit(groupeAssociation);
    m_uid->setPlaceholderText("UID lu par l'Arduino ou saisi manuellement");
    m_uid->setMaxLength(29);
    formulaire->addRow("UID RFID :", m_uid);

    QHBoxLayout *actionsCarte = new QHBoxLayout;
    m_boutonCapture = new QPushButton("Lire une carte", groupeAssociation);
    m_boutonEnregistrer = new QPushButton("Enregistrer l'association", groupeAssociation);
    actionsCarte->addWidget(m_boutonCapture);
    actionsCarte->addWidget(m_boutonEnregistrer);
    formulaire->addRow(actionsCarte);

    m_statutAssociation = new QLabel(
        "Scannez une carte ou saisissez son UID. Le statut du véhicule reste stocké dans Oracle.",
        groupeAssociation);
    m_statutAssociation->setWordWrap(true);
    formulaire->addRow(m_statutAssociation);
    principal->addWidget(groupeAssociation);

    QHBoxLayout *bas = new QHBoxLayout;
    bas->addStretch(1);
    QPushButton *fermer = new QPushButton("Fermer", this);
    bas->addWidget(fermer);
    principal->addLayout(bas);

    connect(actualiser, &QPushButton::clicked, this, &RfidDialog::actualiserPorts);
    connect(m_boutonConnexion, &QPushButton::clicked, this, &RfidDialog::basculerConnexion);
    connect(m_boutonCapture, &QPushButton::clicked, this, &RfidDialog::demarrerCapture);
    connect(m_boutonEnregistrer, &QPushButton::clicked, this, &RfidDialog::enregistrerAssociation);
    connect(m_vehiculesCombo, &QComboBox::currentIndexChanged,
            this, &RfidDialog::afficherVehicule);
    connect(fermer, &QPushButton::clicked, this, &QDialog::accept);

    connect(m_manager, &RfidManager::connexionChangee, this,
            [this](bool connecte, const QString &port) {
                if (connecte) {
                    m_statutConnexion->setText("Arduino connecté sur " + port + " — 9600 bauds.");
                    m_boutonConnexion->setText("Déconnecter");
                } else {
                    m_statutConnexion->setText("Arduino non connecté."
                                               + (m_manager->derniereErreur().isEmpty()
                                                      ? QString()
                                                      : " " + m_manager->derniereErreur()));
                    m_boutonConnexion->setText("Connecter");
                    if (m_capturing) {
                        m_capturing = false;
                        m_uid->setReadOnly(false);
                        m_boutonCapture->setText("Lire une carte");
                        m_boutonCapture->setEnabled(true);
                        emit captureEnded();
                    }
                }
            });
    connect(m_manager, &RfidManager::arduinoPret, this, [this]() {
        m_statutConnexion->setText("RC522 prêt sur " + m_manager->portActuel() + ".");
    });
    connect(m_manager, &RfidManager::erreurCommunication, this,
            [this](const QString &message) {
                afficherResultat(message, false);
            });

    actualiserPorts();
    if (m_manager->estConnecte()) {
        m_statutConnexion->setText("Arduino connecté sur " + m_manager->portActuel()
                                   + " — 9600 bauds.");
        m_boutonConnexion->setText("Déconnecter");
    }
    afficherVehicule(m_vehiculesCombo->currentIndex());
}

void RfidDialog::actualiserPorts()
{
    const QString portActuel = m_ports->currentData().toString();
    m_ports->clear();
    const QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        QString libelle = info.portName();
        if (!info.description().isEmpty())
            libelle += " — " + info.description();
        if (!info.manufacturer().isEmpty())
            libelle += " (" + info.manufacturer() + ")";
        m_ports->addItem(libelle, info.portName());
    }

    const QString portConnecte = m_manager->portActuel();
    const QString portARestaurer = portConnecte.isEmpty() ? portActuel : portConnecte;
    const int index = m_ports->findData(portARestaurer);
    if (index >= 0)
        m_ports->setCurrentIndex(index);
    m_boutonConnexion->setEnabled(m_ports->count() > 0 || m_manager->estConnecte());
}

void RfidDialog::basculerConnexion()
{
    if (m_manager->estConnecte()) {
        emit disconnectionRequested();
        return;
    }
    const QString port = m_ports->currentData().toString();
    if (port.isEmpty()) {
        afficherResultat("Aucun port COM sélectionné.", false);
        return;
    }
    emit connectionRequested(port);
}

void RfidDialog::demarrerCapture()
{
    if (!m_manager->estConnecte()) {
        afficherResultat("Connectez d'abord l'Arduino.", false);
        return;
    }
    m_capturing = true;
    m_uid->clear();
    m_uid->setReadOnly(true);
    m_boutonCapture->setText("Attente de la carte…");
    m_boutonCapture->setEnabled(false);
    m_statutAssociation->setText("Approchez une carte du RC522. Elle ne modifiera pas le statut pendant l'association.");
    emit captureStarted();
}

void RfidDialog::setUid(const QString &uid)
{
    const QString propre = normaliserUidRfid(uid);
    if (propre.isEmpty()) {
        afficherResultat("UID RFID invalide.", false);
        return;
    }
    m_uid->setText(propre);
    m_uid->setReadOnly(false);
    m_boutonCapture->setText("Scanner à nouveau");
    m_boutonCapture->setEnabled(true);
    m_statutAssociation->setText("Carte lue : " + propre + ". Cliquez sur Enregistrer pour l'associer.");
    if (m_capturing)
        emit captureEnded();
    m_capturing = false;
}

void RfidDialog::enregistrerAssociation()
{
    const QString uid = uidSaisi();
    if (uid.isEmpty()) {
        afficherResultat("Saisissez ou scannez un UID valide (8 à 20 chiffres hexadécimaux).", false);
        return;
    }
    const int vehicleId = vehiculeIdSelectionne();
    if (vehicleId <= 0) {
        afficherResultat("Sélectionnez un véhicule.", false);
        return;
    }
    m_boutonEnregistrer->setEnabled(false);
    emit associationRequested(uid, vehicleId);
    m_boutonEnregistrer->setEnabled(true);
}

void RfidDialog::afficherVehicule(int index)
{
    if (index < 0 || index >= m_vehicules.size())
        return;
    const Vehicule &vehicule = m_vehicules.at(index);
    m_detailVehicule->setText(QString("%1 — État : %2")
                                  .arg(vehicule.disponibilite(), vehicule.etat()));
}

QString RfidDialog::uidSaisi() const
{
    return normaliserUidRfid(m_uid->text());
}

int RfidDialog::vehiculeIdSelectionne() const
{
    return m_vehiculesCombo->currentData().toInt();
}

void RfidDialog::afficherResultat(const QString &message, bool succes)
{
    m_statutAssociation->setText(message);
    m_statutAssociation->setStyleSheet(succes
        ? "color:#2E7D32; font-weight:600;"
        : "color:#C00000; font-weight:600;");
}
