#ifndef POINTAGE_H
#define POINTAGE_H

// =====================================================================
//  SMART FIRE STATION - MODULE POINTAGE (registre de presence)
//  Pont entre la borne Arduino (clavier 4x4) et la base Oracle.
//  Preserves original Personnel - Pointage Arduino (Fares) logic.
// =====================================================================

#include <QByteArray>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQueryModel>
#include <QString>
#include <QStringList>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSerialPort;
class QTableView;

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
                           const QSqlDatabase &db = QSqlDatabase());
    static bool enregistrerPointage(const QString &codeBadge,
                                    PointageResultat &resultat,
                                    const QSqlDatabase &db = QSqlDatabase());
    static QSqlQueryModel *afficherHistorique(bool aujourdhuiSeulement = false,
                                              const QSqlDatabase &db = QSqlDatabase());
    static QString derniereErreur();
};

// ----- Reusable page widget embedded into SmartFireStationWindow -----
class PointageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PointageWidget(QWidget *parent = nullptr);
    ~PointageWidget() override;

    void refreshView();
    void traiterTrameSerie(const QString &ligne);
    void setSharedSerialState(bool connected, const QString &port);

signals:
    void statusMessage(const QString &message, int timeoutMs = 5000);
    void pointageRecorded();

private slots:
    void rafraichirPortsSerie();
    void basculerConnexionArduino();
    void lireDonneesSerie();
    void gererErreurSerie();
    void rafraichirHistoriquePointage();
    void simulerScanManuel();

private:
    void construireInterface();
    void afficherResultatPointage(const PointageResultat &resultat);
    void mettreAJourEtatArduino(bool connecte, const QString &portName = QString(),
                                const QString &erreur = QString());

    QSerialPort *m_serial;
    QByteArray m_serialBuffer;
    bool m_sharedConnected = false;
    QString m_sharedPort;
    QComboBox *m_comboPorts;
    QPushButton *m_btnRefreshPorts;
    QPushButton *m_btnConnecterArduino;
    QLabel *m_labelEtatArduino;
    QLabel *m_labelHardwareHint;
    QLabel *m_labelResultatScan;
    QLabel *m_labelDetailsScan;
    QLineEdit *m_inputTestId;
    QCheckBox *m_chkAujourdhui;
    QTableView *m_tablePointage;
    QSqlQueryModel *m_modelPointage;
};

#endif // POINTAGE_H
