#ifndef SMARTFIRESTATIONWINDOW_H
#define SMARTFIRESTATIONWINDOW_H

#include "personnel.h"

#include <QMainWindow>

class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class MissionsWidget;
class VehiclesWidget;

class SmartFireStationWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit SmartFireStationWindow(QWidget *parent = nullptr);
    ~SmartFireStationWindow() override;

    void setAuthenticatedUser(const Personnel &user);
    void setOfflineMode(bool offline);
    void goToPage(int index);

    enum PageIndex {
        PageDashboard = 0,
        PagePersonnel = 1,
        PageVehicles  = 2,
        PageMissions  = 3,
        PageSettings  = 4
    };

private slots:
    void refreshDashboard();
    void refreshSettingsPage();
    void openCombinedStats();
    void configureDatabase();
    void logout();
    void quitApplication();

private:
    void buildUi();
    QWidget *buildDashboardPage();
    QWidget *buildSettingsPage();
    void connectModules();
    void applyUserPermissions();
    void updateDbBadge();
    void setBar(QProgressBar *bar, QLabel *label, int value, int total);
    void addAlert(const QString &text, const QString &hexColor);

    Personnel m_currentUser;
    bool m_offlineMode = false;

    QStackedWidget *m_stack = nullptr;
    QPushButton *m_btnDash = nullptr;
    QPushButton *m_btnPers = nullptr;
    QPushButton *m_btnVeh = nullptr;
    QPushButton *m_btnMiss = nullptr;
    QPushButton *m_btnSettings = nullptr;
    QLabel *m_labelRole = nullptr;
    QLabel *m_labelDbBadge = nullptr;

    // Dashboard widgets
    QLabel *m_dashBanner = nullptr;
    QLabel *m_kpiPersVal = nullptr;
    QLabel *m_kpiPersSub = nullptr;
    QLabel *m_kpiVehVal = nullptr;
    QLabel *m_kpiVehSub = nullptr;
    QLabel *m_kpiMissVal = nullptr;
    QLabel *m_kpiMissSub = nullptr;
    QLabel *m_kpiAlertVal = nullptr;
    QProgressBar *m_barPersDispo = nullptr;
    QLabel *m_lblPersDispo = nullptr;
    QProgressBar *m_barPersMiss = nullptr;
    QLabel *m_lblPersMiss = nullptr;
    QProgressBar *m_barVehDispo = nullptr;
    QLabel *m_lblVehDispo = nullptr;
    QProgressBar *m_barVehMaint = nullptr;
    QLabel *m_lblVehMaint = nullptr;
    QProgressBar *m_barMissActive = nullptr;
    QLabel *m_lblMissActive = nullptr;
    QListWidget *m_listAlerts = nullptr;

    // Settings widgets
    QLabel *m_settingsDbStatus = nullptr;
    QLabel *m_settingsSchemaStatus = nullptr;
    QLabel *m_settingsUserLabel = nullptr;

    // Real integrated modules
    PersonnelWidget *m_personnelWidget = nullptr;
    VehiclesWidget *m_vehiclesWidget = nullptr;
    MissionsWidget *m_missionsWidget = nullptr;
};

#endif // SMARTFIRESTATIONWINDOW_H
