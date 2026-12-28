#pragma once

#include <QDialog>
#include <QList>
#include <QString>

#include "gsmartfirestation.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class RfidManager;
class Vehicule;

class RfidDialog : public QDialog
{
    Q_OBJECT

public:
    RfidDialog(RfidManager *manager, const QList<Vehicule> &vehicules,
               QWidget *parent = nullptr);
    void setUid(const QString &uid);
    void afficherResultat(const QString &message, bool succes);

signals:
    void connectionRequested(const QString &port);
    void disconnectionRequested();
    void associationRequested(const QString &uid, int vehicleId);
    void captureStarted();
    void captureEnded();

private slots:
    void actualiserPorts();
    void basculerConnexion();
    void demarrerCapture();
    void enregistrerAssociation();
    void afficherVehicule(int index);

private:
    QString uidSaisi() const;
    int vehiculeIdSelectionne() const;

    RfidManager *m_manager;
    QList<Vehicule> m_vehicules;
    QComboBox *m_ports;
    QComboBox *m_vehiculesCombo;
    QLineEdit *m_uid;
    QLabel *m_statutConnexion;
    QLabel *m_statutAssociation;
    QLabel *m_detailVehicule;
    QPushButton *m_boutonConnexion;
    QPushButton *m_boutonCapture;
    QPushButton *m_boutonEnregistrer;
    bool m_capturing = false;
};
