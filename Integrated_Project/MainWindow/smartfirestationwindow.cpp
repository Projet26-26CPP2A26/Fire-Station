#include "smartfirestationwindow.h"
#include "databasemanager.h"
#include "missionswidget.h"
#include "styleutils.h"
#include "vehicule.h"

#include <QApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QSpacerItem>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

SmartFireStationWindow::SmartFireStationWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("SmartFireStation — Fire Station Management System"));
    setWindowIcon(QIcon(QStringLiteral(":/images/icon.png")));
    setMinimumSize(1220, 740);
    resize(1340, 820);

    buildUi();
    connectModules();
    statusBar();
    updateDbBadge();
    refreshDashboard();
    refreshSettingsPage();
    SmartFireUtils::repolish(this);
}

SmartFireStationWindow::~SmartFireStationWindow()
{
    DatabaseManager::close();
}

void SmartFireStationWindow::buildUi()
{
    QWidget *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralwidget"));
    setCentralWidget(central);

    QHBoxLayout *root = new QHBoxLayout(central);
    root->setSpacing(0);
    root->setContentsMargins(0, 0, 0, 0);

    // ----- Sidebar -----
    QFrame *sidebar = new QFrame();
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(225);
    sidebar->setFrameShape(QFrame::NoFrame);

    QVBoxLayout *sideLay = new QVBoxLayout(sidebar);
    sideLay->setSpacing(7);
    sideLay->setContentsMargins(14, 20, 14, 16);

    QLabel *logo = new QLabel();
    logo->setPixmap(QPixmap(QStringLiteral(":/images/logo.png"))
                        .scaledToWidth(182, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    sideLay->addWidget(logo);
    sideLay->addSpacing(14);

    auto makeNav = [&](const QString &text, PageIndex idx, bool checked = false) -> QPushButton * {
        QPushButton *b = new QPushButton(text);
        b->setProperty("class", QStringLiteral("navButton"));
        b->setCursor(Qt::PointingHandCursor);
        b->setCheckable(true);
        b->setChecked(checked);
        b->setAutoExclusive(true);
        connect(b, &QPushButton::clicked, this, [this, idx]() { goToPage(idx); });
        sideLay->addWidget(b);
        return b;
    };

    m_btnDash     = makeNav(QStringLiteral("⌂   Dashboard"),  PageDashboard, true);
    m_btnPers     = makeNav(QStringLiteral("♟   Personnel"),  PagePersonnel);
    m_btnVeh      = makeNav(QStringLiteral("▣   Véhicules"),  PageVehicles);
    m_btnMiss     = makeNav(QStringLiteral("✦   Missions"),   PageMissions);
    m_btnSettings = makeNav(QStringLiteral("⚙   Paramètres"), PageSettings);

    sideLay->addItem(new QSpacerItem(20, 30, QSizePolicy::Minimum, QSizePolicy::Expanding));

    QPushButton *btnLogout = new QPushButton(QStringLiteral("⎋   Déconnexion"));
    btnLogout->setProperty("class", QStringLiteral("navQuit"));
    btnLogout->setCursor(Qt::PointingHandCursor);
    connect(btnLogout, &QPushButton::clicked, this, &SmartFireStationWindow::logout);
    sideLay->addWidget(btnLogout);

    QPushButton *btnQuit = new QPushButton(QStringLiteral("⏻   Quitter"));
    btnQuit->setProperty("class", QStringLiteral("navQuit"));
    btnQuit->setCursor(Qt::PointingHandCursor);
    connect(btnQuit, &QPushButton::clicked, this, &SmartFireStationWindow::quitApplication);
    sideLay->addWidget(btnQuit);

    sideLay->addSpacing(8);
    m_labelRole = new QLabel(QStringLiteral("Mode hors ligne"));
    m_labelRole->setObjectName(QStringLiteral("labelRole"));
    m_labelRole->setWordWrap(true);
    sideLay->addWidget(m_labelRole);

    m_labelDbBadge = new QLabel(QStringLiteral("● Oracle déconnecté"));
    m_labelDbBadge->setObjectName(QStringLiteral("labelDbBadge"));
    m_labelDbBadge->setWordWrap(true);
    sideLay->addWidget(m_labelDbBadge);

    root->addWidget(sidebar);

    // ----- Main Stacked Pages -----
    m_stack = new QStackedWidget();
    root->addWidget(m_stack, 1);

    m_personnelWidget = new PersonnelWidget(this);
    m_vehiclesWidget  = new VehiclesWidget(this);
    m_missionsWidget  = new MissionsWidget(this);

    m_stack->addWidget(buildDashboardPage()); // 0
    m_stack->addWidget(m_personnelWidget);    // 1
    m_stack->addWidget(m_vehiclesWidget);     // 2
    m_stack->addWidget(m_missionsWidget);     // 3
    m_stack->addWidget(buildSettingsPage());  // 4
}

QWidget *SmartFireStationWindow::buildDashboardPage()
{
    QWidget *page = new QWidget();
    page->setObjectName(QStringLiteral("pageDashboard"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(14);
    lay->setContentsMargins(28, 22, 28, 20);

    QLabel *title = new QLabel(QStringLiteral("Dashboard"));
    title->setProperty("class", QStringLiteral("pageTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral("Vue unifiée de la station : personnel, véhicules, missions et pointage"));
    subtitle->setProperty("class", QStringLiteral("pageSubtitle"));
    lay->addWidget(title);
    lay->addWidget(subtitle);

    m_dashBanner = new QLabel();
    m_dashBanner->setWordWrap(true);
    m_dashBanner->setStyleSheet(QStringLiteral(
        "background:#FEF3C7; color:#92400E; border:1px solid #F59E0B; "
        "border-radius:8px; padding:8px 12px; font-weight:600;"));
    m_dashBanner->hide();
    lay->addWidget(m_dashBanner);

    QFrame *sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    sep->setProperty("class", QStringLiteral("separator"));
    lay->addWidget(sep);

    // KPI Cards row
    auto makeKpiCard = [&](const QString &labelText, const QString &valClass, QLabel *&valOut, QLabel *&subOut) -> QFrame * {
        QFrame *card = new QFrame();
        card->setProperty("class", QStringLiteral("card"));
        card->setMinimumHeight(98);
        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setContentsMargins(18, 14, 18, 14);
        cl->setSpacing(4);
        QLabel *t = new QLabel(labelText);
        t->setProperty("class", QStringLiteral("cardSubtitle"));
        valOut = new QLabel(QStringLiteral("0"));
        valOut->setProperty("class", valClass);
        subOut = new QLabel(QStringLiteral("—"));
        subOut->setProperty("class", QStringLiteral("cardDetail"));
        QHBoxLayout *row = new QHBoxLayout();
        row->addWidget(valOut);
        row->addSpacing(10);
        row->addWidget(subOut, 0, Qt::AlignBottom);
        row->addStretch();
        cl->addWidget(t);
        cl->addLayout(row);
        return card;
    };

    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(16);
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Personnel"), QStringLiteral("bigGreen"), m_kpiPersVal, m_kpiPersSub));
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Véhicules"), QStringLiteral("bigGreen"), m_kpiVehVal, m_kpiVehSub));
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Missions"),  QStringLiteral("bigBlue"),  m_kpiMissVal, m_kpiMissSub));
    QLabel *dummyAlertSub = nullptr;
    kpiRow->addWidget(makeKpiCard(QStringLiteral("Alertes"),   QStringLiteral("bigRed"),   m_kpiAlertVal, dummyAlertSub));
    dummyAlertSub->setText(QStringLiteral("Maintenance / Urgences"));
    lay->addLayout(kpiRow);

    // Lower section
    QHBoxLayout *lower = new QHBoxLayout();
    lower->setSpacing(16);

    // Left: availability bars
    QFrame *availCard = new QFrame();
    availCard->setProperty("class", QStringLiteral("card"));
    QVBoxLayout *availLay = new QVBoxLayout(availCard);
    availLay->setContentsMargins(20, 18, 20, 18);
    availLay->setSpacing(14);
    QLabel *availTitle = new QLabel(QStringLiteral("Disponibilité des ressources"));
    availTitle->setProperty("class", QStringLiteral("cardTitle"));
    availLay->addWidget(availTitle);

    QGridLayout *grid = new QGridLayout();
    grid->setVerticalSpacing(14);
    grid->setHorizontalSpacing(14);
    auto addBarRow = [&](int r, const QString &text, const QString &barClass, QProgressBar *&barOut, QLabel *&lblOut) {
        grid->addWidget(new QLabel(text), r, 0);
        barOut = new QProgressBar();
        barOut->setTextVisible(false);
        barOut->setMaximum(100);
        if (!barClass.isEmpty())
            barOut->setProperty("class", barClass);
        lblOut = new QLabel(QStringLiteral("0/0"));
        lblOut->setProperty("class", QStringLiteral("cardDetail"));
        grid->addWidget(barOut, r, 1);
        grid->addWidget(lblOut, r, 2);
    };
    addBarRow(0, QStringLiteral("Personnel disponibles"),    QStringLiteral("barGreen"),  m_barPersDispo,  m_lblPersDispo);
    addBarRow(1, QStringLiteral("Personnel en mission"),     QStringLiteral("barOrange"), m_barPersMiss,   m_lblPersMiss);
    addBarRow(2, QStringLiteral("Véhicules disponibles"),    QStringLiteral("barGreen"),  m_barVehDispo,   m_lblVehDispo);
    addBarRow(3, QStringLiteral("Véhicules en maintenance"), QStringLiteral("barOrange"), m_barVehMaint,   m_lblVehMaint);
    addBarRow(4, QStringLiteral("Missions en cours"),        QString(),                   m_barMissActive, m_lblMissActive);
    grid->setColumnStretch(1, 1);
    availLay->addLayout(grid);
    availLay->addStretch();

    // Right: alerts & quick actions
    QFrame *alertCard = new QFrame();
    alertCard->setProperty("class", QStringLiteral("card"));
    QVBoxLayout *alertLay = new QVBoxLayout(alertCard);
    alertLay->setContentsMargins(20, 18, 20, 18);
    alertLay->setSpacing(12);
    QLabel *alertTitle = new QLabel(QStringLiteral("Alertes et actions rapides"));
    alertTitle->setProperty("class", QStringLiteral("cardTitle"));
    alertLay->addWidget(alertTitle);

    m_listAlerts = new QListWidget();
    m_listAlerts->setFrameShape(QFrame::NoFrame);
    m_listAlerts->setSelectionMode(QAbstractItemView::NoSelection);
    alertLay->addWidget(m_listAlerts, 1);

    QHBoxLayout *quickRow1 = new QHBoxLayout();
    QPushButton *qPers = new QPushButton(QStringLiteral("Gérer le personnel"));
    qPers->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *qVeh = new QPushButton(QStringLiteral("Gérer les véhicules"));
    qVeh->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *qMiss = new QPushButton(QStringLiteral("Gérer les missions"));
    qMiss->setProperty("class", QStringLiteral("btnPrimary"));
    quickRow1->addWidget(qPers);
    quickRow1->addWidget(qVeh);
    quickRow1->addWidget(qMiss);
    alertLay->addLayout(quickRow1);

    QHBoxLayout *quickRow2 = new QHBoxLayout();
    QPushButton *qPoint = new QPushButton(QStringLiteral("Pointage Arduino"));
    qPoint->setProperty("class", QStringLiteral("btnSecondary"));
    QPushButton *qStats = new QPushButton(QStringLiteral("Statistiques globales"));
    qStats->setProperty("class", QStringLiteral("btnSecondary"));
    QPushButton *qRefresh = new QPushButton(QStringLiteral("Actualiser"));
    qRefresh->setProperty("class", QStringLiteral("btnSecondary"));
    quickRow2->addWidget(qPoint);
    quickRow2->addWidget(qStats);
    quickRow2->addWidget(qRefresh);
    alertLay->addLayout(quickRow2);

    connect(qPers,    &QPushButton::clicked, this, [this]() { goToPage(PagePersonnel); });
    connect(qVeh,     &QPushButton::clicked, this, [this]() { goToPage(PageVehicles); });
    connect(qMiss,    &QPushButton::clicked, this, [this]() { goToPage(PageMissions); });
    connect(qPoint,   &QPushButton::clicked, this, [this]() {
        goToPage(PagePersonnel);
        m_personnelWidget->ouvrirPointage();
    });
    connect(qStats,   &QPushButton::clicked, this, &SmartFireStationWindow::openCombinedStats);
    connect(qRefresh, &QPushButton::clicked, this, &SmartFireStationWindow::refreshDashboard);

    lower->addWidget(availCard, 1);
    lower->addWidget(alertCard, 1);
    lay->addLayout(lower, 1);
    return page;
}

QWidget *SmartFireStationWindow::buildSettingsPage()
{
    QWidget *page = new QWidget();
    page->setObjectName(QStringLiteral("pageSettings"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setSpacing(14);
    lay->setContentsMargins(28, 22, 28, 20);

    QLabel *title = new QLabel(QStringLiteral("Paramètres & Session"));
    title->setProperty("class", QStringLiteral("pageTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral("Configuration centralisée Oracle, droits d'accès et session utilisateur"));
    subtitle->setProperty("class", QStringLiteral("pageSubtitle"));
    lay->addWidget(title);
    lay->addWidget(subtitle);

    QFrame *sep = new QFrame();
    sep->setFrameShape(QFrame::HLine);
    sep->setProperty("class", QStringLiteral("separator"));
    lay->addWidget(sep);

    // Card 1: Oracle DB
    QFrame *dbCard = new QFrame();
    dbCard->setProperty("class", QStringLiteral("card"));
    QVBoxLayout *dbLay = new QVBoxLayout(dbCard);
    dbLay->setContentsMargins(20, 16, 20, 16);
    dbLay->setSpacing(8);
    QLabel *dbTitle = new QLabel(QStringLiteral("Base de données Oracle (partagée par les 3 modules)"));
    dbTitle->setProperty("class", QStringLiteral("cardTitle"));
    m_settingsDbStatus = new QLabel();
    m_settingsDbStatus->setWordWrap(true);
    m_settingsSchemaStatus = new QLabel();
    m_settingsSchemaStatus->setWordWrap(true);
    QHBoxLayout *dbBtns = new QHBoxLayout();
    QPushButton *btnConfigDb = new QPushButton(QStringLiteral("Configurer / Connecter Oracle…"));
    btnConfigDb->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *btnCheckSchema = new QPushButton(QStringLiteral("Vérifier le schéma"));
    btnCheckSchema->setProperty("class", QStringLiteral("btnSecondary"));
    dbBtns->addWidget(btnConfigDb);
    dbBtns->addWidget(btnCheckSchema);
    dbBtns->addStretch();
    dbLay->addWidget(dbTitle);
    dbLay->addWidget(m_settingsDbStatus);
    dbLay->addWidget(m_settingsSchemaStatus);
    dbLay->addLayout(dbBtns);
    lay->addWidget(dbCard);

    // Card 2: Session & Roles
    QFrame *userCard = new QFrame();
    userCard->setProperty("class", QStringLiteral("card"));
    QVBoxLayout *userLay = new QVBoxLayout(userCard);
    userLay->setContentsMargins(20, 16, 20, 16);
    userLay->setSpacing(8);
    QLabel *userTitle = new QLabel(QStringLiteral("Session utilisateur & Sécurité"));
    userTitle->setProperty("class", QStringLiteral("cardTitle"));
    m_settingsUserLabel = new QLabel();
    m_settingsUserLabel->setWordWrap(true);
    QHBoxLayout *userBtns = new QHBoxLayout();
    QPushButton *btnRights = new QPushButton(QStringLiteral("Voir la matrice des droits"));
    btnRights->setProperty("class", QStringLiteral("btnSecondary"));
    QPushButton *btnLogout = new QPushButton(QStringLiteral("Se déconnecter / Changer de compte"));
    btnLogout->setProperty("class", QStringLiteral("btnDanger"));
    userBtns->addWidget(btnRights);
    userBtns->addWidget(btnLogout);
    userBtns->addStretch();
    userLay->addWidget(userTitle);
    userLay->addWidget(m_settingsUserLabel);
    userLay->addLayout(userBtns);
    lay->addWidget(userCard);

    // Card 3: Integration Info
    QFrame *infoCard = new QFrame();
    infoCard->setProperty("class", QStringLiteral("card"));
    QVBoxLayout *infoLay = new QVBoxLayout(infoCard);
    infoLay->setContentsMargins(20, 16, 20, 16);
    infoLay->setSpacing(6);
    QLabel *infoTitle = new QLabel(QStringLiteral("À propos de SmartFireStation"));
    infoTitle->setProperty("class", QStringLiteral("cardTitle"));
    QLabel *infoBody = new QLabel(QStringLiteral(
        "Architecture intégrée Qt 6 / C++17 / Oracle 11g XE (QODBC).\n"
        "• Schéma autoritaire : PERSONNEL, VEHICULE, MISSION (clés étrangères id_personnel / id_vehicule).\n"
        "• Aucune table fictive (MISSION_PERSONNEL / MISSION_VEHICULE / POINTAGE) utilisée.\n"
        "• Matériel Arduino : Pointage clavier 4×4 (9600 bauds) et RFID RC522 (optionnel)."));
    infoBody->setWordWrap(true);
    infoBody->setProperty("class", QStringLiteral("pageSubtitle"));
    infoLay->addWidget(infoTitle);
    infoLay->addWidget(infoBody);
    lay->addWidget(infoCard);
    lay->addStretch();

    connect(btnConfigDb,    &QPushButton::clicked, this, &SmartFireStationWindow::configureDatabase);
    connect(btnCheckSchema, &QPushButton::clicked, this, &SmartFireStationWindow::refreshSettingsPage);
    connect(btnRights,      &QPushButton::clicked, this, [this]() { m_personnelWidget->afficherDroits(); });
    connect(btnLogout,      &QPushButton::clicked, this, &SmartFireStationWindow::logout);

    return page;
}

void SmartFireStationWindow::connectModules()
{
    auto showMsg = [this](const QString &msg, int ms) { statusBar()->showMessage(msg, ms); };

    connect(m_personnelWidget, &PersonnelWidget::statusMessage, this, showMsg);
    connect(m_vehiclesWidget,  &VehiclesWidget::statusMessage,  this, showMsg);
    connect(m_missionsWidget,  &MissionsWidget::statusMessage,  this, showMsg);

    connect(m_vehiclesWidget, &VehiclesWidget::backToDashboardRequested, this, [this]() { goToPage(PageDashboard); });

    // Shared Arduino Uno USB serial routing:
    // ONE cable serves Vehicles RFID (UID:...) AND Personnel Keypad Pointage (ID:...)
    connect(m_vehiclesWidget, &VehiclesWidget::badgeIdFrameReceived,
            m_personnelWidget, &PersonnelWidget::receiveSharedBadgeFrame);
    connect(m_vehiclesWidget, &VehiclesWidget::sharedSerialChanged,
            m_personnelWidget, &PersonnelWidget::setSharedSerialState);
    if (m_vehiclesWidget->sharedSerialConnected())
        m_personnelWidget->setSharedSerialState(true, m_vehiclesWidget->sharedSerialPort());

    // Cross-module automatic synchronization
    connect(m_personnelWidget, &PersonnelWidget::personnelChanged, this, [this]() {
        m_missionsWidget->refreshResourceCombos();
        refreshDashboard();
    });
    connect(m_vehiclesWidget, &VehiclesWidget::vehiclesChanged, this, [this]() {
        m_missionsWidget->refreshResourceCombos();
        refreshDashboard();
    });
    connect(m_missionsWidget, &MissionsWidget::missionsChanged, this, [this]() {
        m_personnelWidget->refreshView();
        m_vehiclesWidget->refreshView();
        refreshDashboard();
    });
}

void SmartFireStationWindow::setAuthenticatedUser(const Personnel &user)
{
    m_currentUser = user;
    m_offlineMode = false;
    m_personnelWidget->setCurrentUser(user);
    applyUserPermissions();
    refreshSettingsPage();
}

void SmartFireStationWindow::setOfflineMode(bool offline)
{
    m_offlineMode = offline;
    applyUserPermissions();
    updateDbBadge();
    refreshDashboard();
    refreshSettingsPage();
}

void SmartFireStationWindow::applyUserPermissions()
{
    if (!DatabaseManager::isConnected() || m_currentUser.role().isEmpty()) {
        m_labelRole->setText(QStringLiteral("Session : Mode hors ligne"));
        m_vehiclesWidget->setCanManageVehicles(false);
        return;
    }
    m_labelRole->setText(QStringLiteral("Connecté : %1\n(%2)").arg(m_currentUser.nomComplet(), m_currentUser.role()));
    m_vehiclesWidget->setCanManageVehicles(Personnel::autorise(m_currentUser.role(), Personnel::GererVehicules));
}

void SmartFireStationWindow::updateDbBadge()
{
    if (DatabaseManager::isConnected()) {
        m_labelDbBadge->setText(QStringLiteral("● Oracle connecté (%1)").arg(DatabaseManager::currentConfig().username));
        m_labelDbBadge->setStyleSheet(QStringLiteral("color:#86EFAC; font-size:11px; padding:2px 4px;"));
    } else {
        m_labelDbBadge->setText(QStringLiteral("● Oracle déconnecté"));
        m_labelDbBadge->setStyleSheet(QStringLiteral("color:#FCA5A5; font-size:11px; padding:2px 4px;"));
    }
}

void SmartFireStationWindow::goToPage(int index)
{
    if (index < 0 || index >= m_stack->count())
        return;
    m_stack->setCurrentIndex(index);

    m_btnDash->setChecked(index == PageDashboard);
    m_btnPers->setChecked(index == PagePersonnel);
    m_btnVeh->setChecked(index == PageVehicles);
    m_btnMiss->setChecked(index == PageMissions);
    m_btnSettings->setChecked(index == PageSettings);

    if (index == PageDashboard)
        refreshDashboard();
    else if (index == PagePersonnel)
        m_personnelWidget->refreshView();
    else if (index == PageVehicles)
        m_vehiclesWidget->refreshView();
    else if (index == PageMissions)
        m_missionsWidget->refreshView();
    else if (index == PageSettings)
        refreshSettingsPage();
}

void SmartFireStationWindow::setBar(QProgressBar *bar, QLabel *label, int value, int total)
{
    label->setText(QStringLiteral("%1/%2").arg(value).arg(total));
    bar->setMaximum(qMax(1, total));
    bar->setValue(value);
}

void SmartFireStationWindow::addAlert(const QString &text, const QString &hexColor)
{
    QListWidgetItem *item = new QListWidgetItem(QStringLiteral("●  ") + text);
    item->setForeground(QColor(hexColor));
    m_listAlerts->addItem(item);
}

void SmartFireStationWindow::refreshDashboard()
{
    m_listAlerts->clear();
    int totalPers = 0, dispPers = 0, missPers = 0;
    int totalVeh = 0, dispVeh = 0, maintVeh = 0;
    int totalMiss = 0, activeMiss = 0, highMiss = 0;
    int nbAlerts = 0;

    if (!DatabaseManager::isConnected()) {
        m_dashBanner->setText(QStringLiteral(
            "Oracle n'est pas connecté : les données affichées sont vides (aucune donnée factice). "
            "Allez dans « Paramètres » pour vous connecter à la base FS_APP."));
        m_dashBanner->show();
        addAlert(QStringLiteral("Connexion Oracle requise — cliquez sur « Paramètres »"), QStringLiteral("#C00000"));
        nbAlerts++;
    } else {
        m_dashBanner->hide();
        const QSqlDatabase db = DatabaseManager::database();

        QSqlQuery qp(db);
        if (qp.exec(QStringLiteral(
                "SELECT COUNT(*), "
                "SUM(CASE WHEN LOWER(disponibilite)='disponible' THEN 1 ELSE 0 END), "
                "SUM(CASE WHEN LOWER(disponibilite)='en mission' THEN 1 ELSE 0 END) "
                "FROM personnel")) && qp.next()) {
            totalPers = qp.value(0).toInt();
            dispPers  = qp.value(1).toInt();
            missPers  = qp.value(2).toInt();
        }

        QSqlQuery qv(db);
        if (qv.exec(QStringLiteral(
                "SELECT COUNT(*), "
                "SUM(CASE WHEN LOWER(disponibilite)='disponible' THEN 1 ELSE 0 END), "
                "SUM(CASE WHEN LOWER(disponibilite) LIKE '%maint%' THEN 1 ELSE 0 END) "
                "FROM vehicule")) && qv.next()) {
            totalVeh = qv.value(0).toInt();
            dispVeh  = qv.value(1).toInt();
            maintVeh = qv.value(2).toInt();
        }

        QSqlQuery qm(db);
        if (qm.exec(QStringLiteral(
                "SELECT COUNT(*), "
                "SUM(CASE WHEN LOWER(etat)='en cours' THEN 1 ELSE 0 END), "
                "SUM(CASE WHEN LOWER(priorite)='haute' AND LOWER(etat) IN ('en cours','planifiee') THEN 1 ELSE 0 END) "
                "FROM mission")) && qm.next()) {
            totalMiss  = qm.value(0).toInt();
            activeMiss = qm.value(1).toInt();
            highMiss   = qm.value(2).toInt();
        }

        if (highMiss > 0) {
            addAlert(QStringLiteral("%1 mission(s) ouverte(s) de priorité Haute").arg(highMiss), QStringLiteral("#C00000"));
            nbAlerts++;
        }

        // Maintenance alerts from real VEHICULE rows
        QSqlQuery qa(db);
        if (qa.exec(QStringLiteral(
                "SELECT immatriculation, TO_CHAR(date_maintenance, 'DD/MM/YYYY'), "
                "TRUNC(date_maintenance) - TRUNC(SYSDATE) "
                "FROM vehicule WHERE date_maintenance IS NOT NULL "
                "AND date_maintenance <= SYSDATE + 30 ORDER BY date_maintenance"))) {
            while (qa.next()) {
                const int days = qa.value(2).toInt();
                if (days < 0)
                    addAlert(QStringLiteral("Véhicule %1 : maintenance dépassée de %2 j (%3)")
                                 .arg(qa.value(0).toString()).arg(-days).arg(qa.value(1).toString()),
                             QStringLiteral("#C00000"));
                else
                    addAlert(QStringLiteral("Véhicule %1 : maintenance dans %2 j (%3)")
                                 .arg(qa.value(0).toString()).arg(days).arg(qa.value(1).toString()),
                             QStringLiteral("#B45309"));
                nbAlerts++;
            }
        }

        // Overload detection using authoritative MISSION.id_personnel FK
        QSqlQuery qs(db);
        if (qs.exec(QStringLiteral(
                "SELECT p.prenom || ' ' || p.nom, COUNT(m.id_mission) AS nb "
                "FROM personnel p JOIN mission m ON m.id_personnel = p.id_personnel "
                "WHERE LOWER(m.etat) = 'en cours' "
                "GROUP BY p.id_personnel, p.prenom, p.nom HAVING COUNT(m.id_mission) >= 2"))) {
            while (qs.next()) {
                addAlert(QStringLiteral("Charge élevée : %1 (%2 missions en cours)")
                             .arg(qs.value(0).toString()).arg(qs.value(1).toInt()),
                         QStringLiteral("#C00000"));
                nbAlerts++;
            }
        }

        if (nbAlerts == 0)
            addAlert(QStringLiteral("Aucune alerte active — situation nominale"), QStringLiteral("#2E7D32"));
    }

    m_kpiPersVal->setText(QString::number(totalPers));
    m_kpiPersSub->setText(QStringLiteral("Disponibles : %1").arg(dispPers));
    m_kpiVehVal->setText(QString::number(totalVeh));
    m_kpiVehSub->setText(QStringLiteral("Disponibles : %1").arg(dispVeh));
    m_kpiMissVal->setText(QString::number(totalMiss));
    m_kpiMissSub->setText(QStringLiteral("En cours : %1").arg(activeMiss));
    m_kpiAlertVal->setText(QString::number(nbAlerts));

    setBar(m_barPersDispo,  m_lblPersDispo,  dispPers,   totalPers);
    setBar(m_barPersMiss,   m_lblPersMiss,   missPers,   totalPers);
    setBar(m_barVehDispo,   m_lblVehDispo,   dispVeh,    totalVeh);
    setBar(m_barVehMaint,   m_lblVehMaint,   maintVeh,   totalVeh);
    setBar(m_barMissActive, m_lblMissActive, activeMiss, totalMiss);
}

void SmartFireStationWindow::refreshSettingsPage()
{
    m_settingsDbStatus->setText(QStringLiteral("État : ") + DatabaseManager::connectionSummary());
    if (DatabaseManager::isConnected()) {
        QStringList missing;
        if (DatabaseManager::validateAuthoritativeSchema(missing)) {
            m_settingsSchemaStatus->setStyleSheet(QStringLiteral("color:#2E7D32; font-weight:bold;"));
            m_settingsSchemaStatus->setText(QStringLiteral("✔ Schéma vérifié : tables PERSONNEL, VEHICULE, MISSION présentes."));
        } else {
            m_settingsSchemaStatus->setStyleSheet(QStringLiteral("color:#C00000; font-weight:bold;"));
            m_settingsSchemaStatus->setText(QStringLiteral("✘ Table(s) manquante(s) : ") + missing.join(QStringLiteral(", ")));
        }
    } else {
        m_settingsSchemaStatus->setStyleSheet(QStringLiteral("color:#B45309;"));
        m_settingsSchemaStatus->setText(QStringLiteral("Non vérifié (base Oracle déconnectée)."));
    }

    if (m_currentUser.id() > 0) {
        m_settingsUserLabel->setText(QStringLiteral("Utilisateur : %1 (%2) — Rôle : %3")
            .arg(m_currentUser.nomComplet(), m_currentUser.email(), m_currentUser.role()));
    } else {
        m_settingsUserLabel->setText(QStringLiteral("Aucun compte authentifié (mode hors ligne)."));
    }
}

void SmartFireStationWindow::openCombinedStats()
{
    QList<StatCritere> criteres;

    // Personnel grades
    const QStringList grades = Personnel::grades();
    const QList<int> gradeCounts = Personnel::statistiquesParGrade();
    StatCritere cGrades;
    cGrades.nom = QStringLiteral("Personnel — Grade");
    for (int i = 0; i < grades.size() && i < gradeCounts.size(); ++i) {
        if (gradeCounts[i] > 0) {
            cGrades.etiquettes << grades[i];
            cGrades.valeurs << gradeCounts[i];
        }
    }
    criteres << cGrades;

    // Vehicles stats
    m_vehiclesWidget->refreshView();
    criteres << m_vehiclesWidget->statVehiculesParDispo();
    criteres << m_vehiclesWidget->statVehiculesParEtat();

    // Missions stats by status
    Mission m;
    StatCritere cMiss;
    cMiss.nom = QStringLiteral("Missions — État");
    for (const QString &st : {QStringLiteral("Planifiee"), QStringLiteral("En cours"),
                              QStringLiteral("Terminee"), QStringLiteral("Annulee")}) {
        const int n = m.compterParEtat(st);
        if (n > 0) {
            cMiss.etiquettes << st;
            cMiss.valeurs << n;
        }
    }
    criteres << cMiss;

    StatsDialog dlg(QStringLiteral("Statistiques globales — Smart Fire Station"), criteres, this);
    dlg.exec();
}

void SmartFireStationWindow::configureDatabase()
{
    if (!DatabaseManager::connectInteractive(this, true))
        return;

    updateDbBadge();
    Personnel user;
    if (PersonnelWidget::execLoginDialog(this, user)) {
        setAuthenticatedUser(user);
    } else {
        setOfflineMode(false);
    }
    m_personnelWidget->refreshView();
    m_vehiclesWidget->refreshView();
    m_missionsWidget->refreshView();
    refreshDashboard();
    refreshSettingsPage();
    statusBar()->showMessage(QStringLiteral("Connexion Oracle établie et modules rechargés."), 6000);
}

void SmartFireStationWindow::logout()
{
    if (!DatabaseManager::isConnected()) {
        configureDatabase();
        return;
    }
    hide();
    Personnel user;
    if (!PersonnelWidget::execLoginDialog(nullptr, user)) {
        QApplication::quit();
        return;
    }
    setAuthenticatedUser(user);
    goToPage(PageDashboard);
    show();
}

void SmartFireStationWindow::quitApplication()
{
    if (QMessageBox::question(this, QStringLiteral("Quitter"),
            QStringLiteral("Voulez-vous vraiment quitter SmartFireStation ?"),
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        close();
    }
}
