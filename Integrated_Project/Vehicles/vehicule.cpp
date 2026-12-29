#include "vehicule.h"
#include "ui_vehicules.h"
#include "databasemanager.h"
#include "donutchartwidget.h"
#include "maintenancemail.h"
#include "rfiddialog.h"
#include "rfidmanager.h"
#include "rfidservice.h"
#include "styleutils.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QSizePolicy>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariant>

using SmartFireUtils::repolish;
using SmartFireUtils::sansAccents;

// =====================================================================
//  STATS DIALOG
// =====================================================================
namespace {
class StatsDonutChart : public QWidget
{
public:
    StatsDonutChart(const QStringList &labels, const QList<int> &values, QWidget *parent = nullptr)
        : QWidget(parent), m_labels(labels), m_values(values)
    {
        setMinimumSize(280, 230);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(250);
    }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        int total = 0;
        for (int v : m_values)
            total += v;
        const QRectF rect((width() - 190) / 2.0, 14, 190, 190);
        const QColor colors[] = {
            QColor(QStringLiteral("#2E7D32")), QColor(QStringLiteral("#DC3C2D")),
            QColor(QStringLiteral("#1F4E79")), QColor(QStringLiteral("#E6A23C")),
            QColor(QStringLiteral("#7E57C2")), QColor(QStringLiteral("#607D8B"))
        };
        if (total <= 0) {
            painter.setPen(QPen(QColor(QStringLiteral("#E5E7EB")), 26));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(rect.adjusted(18, 18, -18, -18));
            painter.setPen(QColor(QStringLiteral("#64748B")));
            painter.drawText(rect, Qt::AlignCenter, QStringLiteral("Aucune donnée"));
            return;
        }
        int start = 90 * 16;
        for (int i = 0; i < m_values.size(); ++i) {
            const int span = -qRound(360.0 * 16 * m_values[i] / total);
            painter.setPen(QPen(Qt::white, 2));
            painter.setBrush(colors[i % 6]);
            painter.drawPie(rect, start, span);
            start += span;
        }
        painter.setPen(Qt::white);
        painter.setBrush(Qt::white);
        painter.drawEllipse(rect.adjusted(47, 47, -47, -47));
        painter.setPen(QColor(QStringLiteral("#1F2937")));
        QFont f = painter.font();
        f.setBold(true);
        f.setPointSize(20);
        painter.setFont(f);
        painter.drawText(rect.adjusted(35, 55, -35, -55), Qt::AlignCenter, QString::number(total));
        f.setBold(false);
        f.setPointSize(9);
        painter.setFont(f);
        painter.setPen(QColor(QStringLiteral("#64748B")));
        painter.drawText(rect.adjusted(35, 87, -35, -30), Qt::AlignCenter, QStringLiteral("TOTAL"));
    }
private:
    QStringList m_labels;
    QList<int> m_values;
};
}

StatCritere compterParValeur(const QString &nom, const QStringList &possibles,
                             const QStringList &reelles)
{
    StatCritere resultat;
    resultat.nom = nom;
    for (const QString &p : possibles) {
        int n = 0;
        for (const QString &r : reelles)
            if (r == p)
                ++n;
        if (n > 0) {
            resultat.etiquettes << p;
            resultat.valeurs << n;
        }
    }
    return resultat;
}

StatsDialog::StatsDialog(const QString &titre, const QList<StatCritere> &criteres, QWidget *parent)
    : QDialog(parent), m_criteres(criteres)
{
    setWindowTitle(titre);
    setMinimumSize(540, 480);

    QLabel *labelTitre = new QLabel(titre);
    labelTitre->setProperty("class", QStringLiteral("cardTitle"));

    m_combo = new QComboBox;
    for (const StatCritere &c : m_criteres)
        m_combo->addItem(c.nom);

    QHBoxLayout *ligneCritere = new QHBoxLayout;
    ligneCritere->addWidget(new QLabel(QStringLiteral("Répartition selon :")));
    ligneCritere->addWidget(m_combo);
    ligneCritere->addStretch();

    m_grille = new QGridLayout;
    m_grille->setVerticalSpacing(10);

    QPushButton *fermer = new QPushButton(QStringLiteral("Fermer"));
    fermer->setProperty("class", QStringLiteral("btnPrimary"));
    connect(fermer, &QPushButton::clicked, this, &QDialog::close);

    QHBoxLayout *ligneBoutons = new QHBoxLayout;
    ligneBoutons->addStretch();
    ligneBoutons->addWidget(fermer);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->setContentsMargins(24, 20, 24, 20);
    principal->setSpacing(12);
    principal->addWidget(labelTitre);
    principal->addLayout(ligneCritere);
    principal->addLayout(m_grille, 1);
    principal->addLayout(ligneBoutons);

    connect(m_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &StatsDialog::afficherCritere);
    afficherCritere(0);
    repolish(this);
}

void StatsDialog::afficherCritere(int index)
{
    if (index < 0 || index >= m_criteres.size())
        return;
    while (QLayoutItem *item = m_grille->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
    const StatCritere c = m_criteres[index];
    int total = 0;
    for (int v : c.valeurs)
        total += v;

    StatsDonutChart *chart = new StatsDonutChart(c.etiquettes, c.valeurs, this);
    m_grille->addWidget(chart, 0, 0, 1, 3, Qt::AlignHCenter);

    const QColor colors[] = {
        QColor(QStringLiteral("#2E7D32")), QColor(QStringLiteral("#DC3C2D")),
        QColor(QStringLiteral("#1F4E79")), QColor(QStringLiteral("#E6A23C")),
        QColor(QStringLiteral("#7E57C2")), QColor(QStringLiteral("#607D8B"))
    };
    for (int i = 0; i < c.etiquettes.size(); ++i) {
        QLabel *swatch = new QLabel(QStringLiteral("●"));
        swatch->setStyleSheet(QStringLiteral("color:%1; font-size:17px;").arg(colors[i % 6].name()));
        const int pct = total ? qRound(100.0 * c.valeurs[i] / total) : 0;
        QLabel *label = new QLabel(c.etiquettes[i]);
        QLabel *value = new QLabel(QStringLiteral("%1  •  %2 %").arg(c.valeurs[i]).arg(pct));
        value->setStyleSheet(QStringLiteral("font-weight:600; color:#1F2937;"));
        m_grille->addWidget(swatch, i + 1, 0);
        m_grille->addWidget(label, i + 1, 1);
        m_grille->addWidget(value, i + 1, 2, Qt::AlignRight);
    }
    QLabel *totalLabel = new QLabel(QStringLiteral("Total : %1 élément(s)").arg(total));
    totalLabel->setStyleSheet(QStringLiteral("font-weight:600; color:#1F4E79; padding-top:8px;"));
    m_grille->addWidget(totalLabel, c.etiquettes.size() + 1, 0, 1, 3);
    m_grille->setColumnStretch(1, 1);
}

// =====================================================================
//  ENTITÉ VÉHICULE
// =====================================================================
Vehicule::Vehicule() = default;

Vehicule::Vehicule(const QString &id, const QString &immatriculation, const QString &type,
                   const QString &modele, const QString &etat, const QString &disponibilite,
                   const QDate &dateMaintenance)
    : m_id(id),
      m_immatriculation(immatriculation),
      m_type(type),
      m_modele(modele),
      m_etat(etat),
      m_disponibilite(disponibilite),
      m_dateMaintenance(dateMaintenance)
{
}

bool Vehicule::maintenanceProche() const
{
    const QDate aujourdHui = QDate::currentDate();
    const QDate limite = aujourdHui.addDays(30);
    return m_dateMaintenance.isValid() && m_dateMaintenance >= aujourdHui && m_dateMaintenance <= limite;
}

bool Vehicule::maintenanceDepassee() const
{
    return m_dateMaintenance.isValid() && m_dateMaintenance < QDate::currentDate();
}

int Vehicule::joursAvantMaintenance() const
{
    if (!m_dateMaintenance.isValid())
        return 99999;
    return int(QDate::currentDate().daysTo(m_dateMaintenance));
}

QStringList Vehicule::types()
{
    return {QStringLiteral("Fourgon"), QStringLiteral("Camion"), QStringLiteral("Ambulance"),
            QStringLiteral("Citerne"), QStringLiteral("Échelle")};
}

QStringList Vehicule::etats()
{
    return {QStringLiteral("Bon"), QStringLiteral("À contrôler"), QStringLiteral("Hors service")};
}

QStringList Vehicule::disponibilites()
{
    return {QStringLiteral("Disponible"), QStringLiteral("En mission"), QStringLiteral("En maintenance")};
}

QStringList Vehicule::typesPourIntervention(const QString &intervention)
{
    const QString norm = sansAccents(intervention);
    if (norm.contains(QStringLiteral("incendie")))
        return {QStringLiteral("Citerne"), QStringLiteral("Fourgon"), QStringLiteral("Échelle")};
    if (norm.contains(QStringLiteral("secours")))
        return {QStringLiteral("Ambulance"), QStringLiteral("Fourgon")};
    if (norm.contains(QStringLiteral("accident")))
        return {QStringLiteral("Camion"), QStringLiteral("Fourgon"), QStringLiteral("Ambulance")};
    if (norm.contains(QStringLiteral("inondation")))
        return {QStringLiteral("Camion"), QStringLiteral("Citerne")};
    return types();
}

QString Vehicule::typeNormalise(const QString &brut)
{
    const QString s = sansAccents(brut);
    if (s.contains(QStringLiteral("citerne"))) return QStringLiteral("Citerne");
    if (s.contains(QStringLiteral("echelle"))) return QStringLiteral("Échelle");
    if (s.contains(QStringLiteral("ambulance"))) return QStringLiteral("Ambulance");
    if (s.contains(QStringLiteral("fourgon"))) return QStringLiteral("Fourgon");
    if (s.contains(QStringLiteral("camion"))) return QStringLiteral("Camion");
    return brut;
}

QString Vehicule::etatNormalise(const QString &brut)
{
    const QString s = sansAccents(brut);
    if (s == QStringLiteral("bon") || s.startsWith(QStringLiteral("operationnel")))
        return QStringLiteral("Bon");
    if (s.contains(QStringLiteral("hors")))
        return QStringLiteral("Hors service");
    if (s.contains(QStringLiteral("control")))
        return QStringLiteral("À contrôler");
    return brut;
}

QString Vehicule::dispoNormalisee(const QString &brut)
{
    const QString s = sansAccents(brut).replace('_', ' ');
    if (s == QStringLiteral("disponible")) return QStringLiteral("Disponible");
    if (s == QStringLiteral("en mission")) return QStringLiteral("En mission");
    if (s.contains(QStringLiteral("maint"))) return QStringLiteral("En maintenance");
    return brut;
}

// =====================================================================
//  VEHICLESWIDGET
// =====================================================================
VehiclesWidget::VehiclesWidget(QWidget *parent)
    : QWidget(parent), ui(new Ui::VehiclesForm)
{
    ui->setupUi(this);
    setObjectName(QStringLiteral("pageVehicules"));

    QSettings reglagesMail(QSettings::IniFormat, QSettings::UserScope,
                           QStringLiteral("SmartFireStation"), QStringLiteral("VehiculesMaintenanceMail"));
    m_echecMailAutomatique = reglagesMail.value(QStringLiteral("echecAutomatique"), false).toBool();

    setupVehicules();
    chargerVehiculesFromDb();
    refreshVehiculesTable();
    setupRfid();
    repolish(this);
}

VehiclesWidget::~VehiclesWidget()
{
    m_rfidAssociationMode = false;
    if (m_rfidDialog) {
        delete m_rfidDialog;
        m_rfidDialog = nullptr;
    }
    delete m_rfid;
    m_rfid = nullptr;
    if (m_clientMailAutomatique) {
        m_clientMailAutomatique->disconnect(this);
        delete m_clientMailAutomatique;
        m_clientMailAutomatique = nullptr;
    }
    delete ui;
}

void VehiclesWidget::refreshView()
{
    chargerVehiculesFromDb();
    refreshVehiculesTable();
}

void VehiclesWidget::setCanManageVehicles(bool allowed)
{
    m_canManage = allowed;
    ui->btnAjouterVehicule->setEnabled(allowed);
    ui->btnModifierVehicule->setEnabled(allowed);
    ui->btnSupprimerVehicule->setEnabled(allowed);
    if (m_formVehicule)
        m_formVehicule->setEnabled(allowed);
    if (m_btnSaveVehicle)
        m_btnSaveVehicle->setEnabled(allowed);
}

void VehiclesWidget::on_btnRetourVehicule_clicked()
{
    emit backToDashboardRequested();
}

void VehiclesWidget::setupVehicules()
{
    m_vehiculePropose = -1;
    ui->frameMission->hide();

    QHeaderView *entete = ui->tableWidgetVehicules->horizontalHeader();
    entete->setSectionResizeMode(QHeaderView::Stretch);
    entete->setSectionResizeMode(0, QHeaderView::Fixed);
    entete->resizeSection(0, 70);
    entete->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_vehiculeEditIndex = -1;
    m_formVehicule = new QGroupBox(QStringLiteral("Fiche du véhicule"), this);
    m_formVehicule->setStyleSheet(QStringLiteral(
        "QGroupBox { border: 1px solid #D7DEE8; border-radius: 8px; margin-top: 8px; padding: 8px; font-weight: 600; background: #FFFFFF; } "
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; color: #1F4E79; }"));

    m_vehicleId = new QLabel(prochainIdVehicule());
    m_vehicleId->setObjectName(QStringLiteral("vehicleIdLabel"));
    m_vehicleImmat = new QLineEdit;
    m_vehicleImmat->setObjectName(QStringLiteral("vehicleImmatInput"));
    m_vehicleImmat->setPlaceholderText(QStringLiteral("ex. 123 TUN 4567"));
    m_vehicleType = new QComboBox;
    m_vehicleType->setObjectName(QStringLiteral("vehicleTypeInput"));
    m_vehicleType->addItems(Vehicule::types());
    m_vehicleModele = new QLineEdit;
    m_vehicleModele->setObjectName(QStringLiteral("vehicleModelInput"));
    m_vehicleModele->setPlaceholderText(QStringLiteral("Modèle / marque"));
    m_vehicleEtat = new QComboBox;
    m_vehicleEtat->setObjectName(QStringLiteral("vehicleStateInput"));
    m_vehicleEtat->addItems(Vehicule::etats());
    m_vehicleDispo = new QComboBox;
    m_vehicleDispo->setObjectName(QStringLiteral("vehicleAvailabilityInput"));
    m_vehicleDispo->addItems(Vehicule::disponibilites());
    m_vehicleDate = new QDateEdit(QDate::currentDate().addMonths(3));
    m_vehicleDate->setObjectName(QStringLiteral("vehicleMaintenanceInput"));
    m_vehicleDate->setCalendarPopup(true);
    m_vehicleDate->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    QGridLayout *form = new QGridLayout(m_formVehicule);
    form->setContentsMargins(8, 12, 8, 8);
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(5);
    auto addVehicleField = [&](int row, int col, const QString &name, QWidget *field) {
        QLabel *label = new QLabel(name);
        label->setStyleSheet(QStringLiteral("font-weight: normal; font-size: 11px;"));
        QVBoxLayout *cell = new QVBoxLayout;
        cell->setContentsMargins(0, 0, 0, 0);
        cell->setSpacing(2);
        cell->addWidget(label);
        cell->addWidget(field);
        QWidget *wrap = new QWidget;
        wrap->setLayout(cell);
        form->addWidget(wrap, row, col);
    };
    addVehicleField(0, 0, QStringLiteral("ID"), m_vehicleId);
    addVehicleField(0, 1, QStringLiteral("Immatriculation"), m_vehicleImmat);
    addVehicleField(0, 2, QStringLiteral("Type"), m_vehicleType);
    addVehicleField(0, 3, QStringLiteral("Modèle"), m_vehicleModele);
    addVehicleField(1, 0, QStringLiteral("État"), m_vehicleEtat);
    addVehicleField(1, 1, QStringLiteral("Disponibilité"), m_vehicleDispo);
    addVehicleField(1, 2, QStringLiteral("Date maintenance"), m_vehicleDate);
    for (int c = 0; c < 4; ++c)
        form->setColumnStretch(c, 1);

    m_btnSaveVehicle = new QPushButton(QStringLiteral("Enregistrer"));
    m_btnSaveVehicle->setObjectName(QStringLiteral("btnSaveVehicle"));
    m_btnSaveVehicle->setProperty("class", QStringLiteral("btnPrimary"));
    m_btnClearVehicle = new QPushButton(QStringLiteral("Effacer"));
    m_btnClearVehicle->setObjectName(QStringLiteral("btnClearVehicle"));
    m_btnClearVehicle->setProperty("class", QStringLiteral("btnSecondary"));
    QHBoxLayout *actions = new QHBoxLayout;
    actions->addWidget(m_btnSaveVehicle);
    actions->addWidget(m_btnClearVehicle);
    form->addLayout(actions, 1, 3, Qt::AlignBottom);
    ui->verticalLayoutVehiculesLeft->addWidget(m_formVehicule);
    m_formVehicule->show();

    QHBoxLayout *crud = ui->horizontalLayoutCrudVehicule;
    crud->removeWidget(ui->btnAjouterVehicule);
    crud->removeWidget(ui->btnModifierVehicule);
    crud->removeWidget(ui->btnSupprimerVehicule);
    ui->verticalLayoutVehiculesLeft->removeItem(crud);
    delete crud;

    QWidget *actionsCrud = new QWidget;
    QHBoxLayout *crudLayout = new QHBoxLayout(actionsCrud);
    crudLayout->setContentsMargins(0, 6, 0, 0);
    crudLayout->setSpacing(6);
    crudLayout->addWidget(ui->btnAjouterVehicule);
    crudLayout->addWidget(ui->btnModifierVehicule);
    crudLayout->addWidget(ui->btnSupprimerVehicule);

    QPushButton *btnChoisir = new QPushButton(QStringLiteral("Choisir un véhicule"));
    btnChoisir->setProperty("class", QStringLiteral("btnPrimary"));
    btnChoisir->setCursor(Qt::PointingHandCursor);
    btnChoisir->setToolTip(QStringLiteral("Proposer et affecter le véhicule adapté à une mission Oracle"));
    crudLayout->addWidget(btnChoisir);

    QPushButton *btnAlertesMail = new QPushButton(QStringLiteral("Alertes e-mail…"));
    btnAlertesMail->setProperty("class", QStringLiteral("btnSecondary"));
    btnAlertesMail->setCursor(Qt::PointingHandCursor);
    btnAlertesMail->setToolTip(QStringLiteral("Configurer les alertes e-mail de maintenance"));
    crudLayout->addWidget(btnAlertesMail);
    crudLayout->addStretch(1);

    ui->verticalLayoutVehiculesLeft->insertWidget(
        ui->verticalLayoutVehiculesLeft->indexOf(m_formVehicule), actionsCrud);

    connect(m_btnSaveVehicle, &QPushButton::clicked, this, &VehiclesWidget::enregistrerVehiculeInline);
    connect(m_btnClearVehicle, &QPushButton::clicked, this, &VehiclesWidget::annulerVehiculeInline);
    connect(btnChoisir, &QPushButton::clicked, this, &VehiclesWidget::ouvrirChoixVehicule);
    connect(btnAlertesMail, &QPushButton::clicked, this, &VehiclesWidget::ouvrirAlertesMail);

    // Statistics card
    ui->btnStatsVehicule->hide();
    ui->progressStatVehDispo->hide();
    ui->labelStatVehDispo->hide();
    ui->labelStatVehMaint->hide();
    ui->verticalLayoutStatsVehicules->setContentsMargins(0, 0, 0, 0);
    ui->verticalLayoutStatsVehicules->setSpacing(0);
    ui->labelStatsVehiculesTitle->setStyleSheet(QStringLiteral(
        "QLabel { background:#1F4E79; color:white; font-size:15px; font-weight:700; "
        "padding:14px 16px; border-top-left-radius:11px; border-top-right-radius:11px; }"));

    m_vehiculeStatsChart = new VehiculeDonutWidget(QStringLiteral("VÉHICULES"), ui->frameStatsVehicules);
    QWidget *chartWrap = new QWidget(ui->frameStatsVehicules);
    QVBoxLayout *chartLayout = new QVBoxLayout(chartWrap);
    chartLayout->setContentsMargins(16, 10, 16, 8);
    chartLayout->addWidget(m_vehiculeStatsChart);
    ui->verticalLayoutStatsVehicules->insertWidget(1, chartWrap);

    QFrame *sep = new QFrame(ui->frameStatsVehicules);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet(QStringLiteral("color:#E1E6ED; background:#E1E6ED; max-height:1px;"));
    ui->verticalLayoutStatsVehicules->addWidget(sep);

    QWidget *fleet = new QWidget(ui->frameStatsVehicules);
    QVBoxLayout *fl = new QVBoxLayout(fleet);
    fl->setContentsMargins(16, 10, 16, 8);
    fl->setSpacing(6);
    QLabel *ft = new QLabel(QString::fromUtf8("⌁  État de la flotte"), fleet);
    ft->setStyleSheet(QStringLiteral("color:#1F2937;font-weight:600;font-size:13px;"));
    fl->addWidget(ft);

    const QString names[] = {QStringLiteral("Disponibles"), QStringLiteral("En maintenance"), QStringLiteral("Indisponibles")};
    const QString colors2[] = {QStringLiteral("#2E7D32"), QStringLiteral("#C56A0A"), QStringLiteral("#C00000")};
    const QString ids[] = {QStringLiteral("statsAvailable"), QStringLiteral("statsMaintenance"), QStringLiteral("statsUnavailable")};
    for (int i = 0; i < 3; ++i) {
        QWidget *row = new QWidget(fleet);
        QHBoxLayout *rl = new QHBoxLayout(row);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(7);
        QLabel *dot = new QLabel(QString::fromUtf8("●"), row);
        dot->setStyleSheet(QStringLiteral("color:%1;font-size:17px;").arg(colors2[i]));
        QLabel *nm = new QLabel(names[i], row);
        nm->setStyleSheet(QStringLiteral("color:#334155;font-size:12px;"));
        QLabel *cnt = new QLabel(QStringLiteral("0"), row);
        cnt->setObjectName(ids[i] + QStringLiteral("Count"));
        cnt->setStyleSheet(QStringLiteral("color:#1F2937;font-weight:600;font-size:12px;"));
        rl->addWidget(dot);
        rl->addWidget(nm);
        rl->addStretch(1);
        rl->addWidget(cnt);
        fl->addWidget(row);

        QProgressBar *bar = new QProgressBar(fleet);
        bar->setObjectName(ids[i] + QStringLiteral("Bar"));
        bar->setRange(0, 100);
        bar->setValue(0);
        bar->setTextVisible(false);
        bar->setFixedHeight(8);
        bar->setStyleSheet(QStringLiteral(
            "QProgressBar{background:#E7ECF2;border:0;border-radius:4px;}"
            "QProgressBar::chunk{background:%1;border-radius:4px;}").arg(colors2[i]));
        fl->addWidget(bar);
    }
    ui->verticalLayoutStatsVehicules->addWidget(fleet);

    QFrame *kpi = new QFrame(ui->frameStatsVehicules);
    kpi->setStyleSheet(QStringLiteral("QFrame{background:#EAF2FB;border:1px solid #D4E2F2;border-radius:9px;}"));
    QHBoxLayout *kl = new QHBoxLayout(kpi);
    kl->setContentsMargins(12, 9, 12, 9);
    QLabel *ki = new QLabel(QString::fromUtf8("◉"), kpi);
    ki->setStyleSheet(QStringLiteral("color:#1F4E79;font-size:20px;background:transparent;border:0;"));
    QLabel *kt = new QLabel(QStringLiteral("Taux de disponibilité"), kpi);
    kt->setStyleSheet(QStringLiteral("color:#1F4E79;font-size:11px;background:transparent;border:0;"));
    QLabel *kv = new QLabel(QStringLiteral("0 %"), kpi);
    kv->setObjectName(QStringLiteral("statsAvailabilityValue"));
    kv->setStyleSheet(QStringLiteral("color:#1F4E79;font-size:21px;font-weight:700;background:transparent;border:0;"));
    kl->addWidget(ki);
    kl->addWidget(kt);
    kl->addStretch(1);
    kl->addWidget(kv);

    QWidget *kw = new QWidget(ui->frameStatsVehicules);
    QVBoxLayout *kwl = new QVBoxLayout(kw);
    kwl->setContentsMargins(16, 8, 16, 16);
    kwl->addWidget(kpi);
    ui->verticalLayoutStatsVehicules->addWidget(kw);

    ui->frameStatsVehicules->setMinimumWidth(280);
    ui->frameStatsVehicules->setMaximumWidth(335);
    ui->frameStatsVehicules->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
}

void VehiclesWidget::setupRfid()
{
    m_rfid = new RfidManager(this);

    QFrame *cadreRfid = new QFrame(this);
    cadreRfid->setObjectName(QStringLiteral("rfidPanel"));
    cadreRfid->setProperty("class", QStringLiteral("card"));
    cadreRfid->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *contenuRfid = new QVBoxLayout(cadreRfid);
    contenuRfid->setContentsMargins(12, 8, 12, 8);
    contenuRfid->setSpacing(3);

    QHBoxLayout *ligneRfid = new QHBoxLayout;
    QLabel *titreRfid = new QLabel(QStringLiteral("RFID Arduino"), cadreRfid);
    titreRfid->setStyleSheet(QStringLiteral("font-weight:700; color:#1F4E79;"));
    m_rfidStatusLabel = new QLabel(QStringLiteral("Arduino non connecté"), cadreRfid);
    m_rfidStatusLabel->setObjectName(QStringLiteral("rfidConnectionStatus"));
    m_rfidLastLabel = new QLabel(QStringLiteral("Dernier véhicule : aucun (optionnel : table RFID_VEHICULE)"), cadreRfid);
    m_rfidLastLabel->setObjectName(QStringLiteral("rfidLastVehicle"));
    m_rfidLastLabel->setWordWrap(true);
    QPushButton *configurerRfid = new QPushButton(QStringLiteral("RFID / associer"), cadreRfid);
    configurerRfid->setObjectName(QStringLiteral("btnConfigRfid"));
    configurerRfid->setProperty("class", QStringLiteral("btnSecondary"));
    configurerRfid->setCursor(Qt::PointingHandCursor);
    ligneRfid->addWidget(titreRfid);
    ligneRfid->addWidget(m_rfidStatusLabel);
    ligneRfid->addStretch(1);
    ligneRfid->addWidget(configurerRfid);
    contenuRfid->addLayout(ligneRfid);
    contenuRfid->addWidget(m_rfidLastLabel);
    ui->verticalLayoutVehiculesLeft->insertWidget(
        ui->verticalLayoutVehiculesLeft->indexOf(m_formVehicule), cadreRfid);

    connect(configurerRfid, &QPushButton::clicked, this, &VehiclesWidget::ouvrirRfid);
    connect(m_rfid, &RfidManager::uidRecu, this, &VehiclesWidget::traiterUidRfid);
    connect(m_rfid, &RfidManager::connexionChangee, this, &VehiclesWidget::majEtatRfid);
    connect(m_rfid, &RfidManager::arduinoPret, this, [this]() {
        emit statusMessage(QStringLiteral("Arduino RC522 prêt sur ") + m_rfid->portActuel() + QStringLiteral("."), 5000);
    });
    connect(m_rfid, &RfidManager::scanIgnore, this, [this](const QString &uid) {
        emit statusMessage(QStringLiteral("Scan répété ignoré : ") + uid, 3000);
    });
    connect(m_rfid, &RfidManager::uidInvalide, this, [this](const QString &message) {
        m_rfidLastLabel->setText(QStringLiteral("UID invalide — aucun statut modifié."));
        m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#C00000;"));
        emit statusMessage(message, 8000);
    });
    connect(m_rfid, &RfidManager::erreurCommunication, this, [this](const QString &message) {
        m_rfidStatusLabel->setText(QStringLiteral("Erreur Arduino"));
        setLabelClass(m_rfidStatusLabel, QStringLiteral("textWarning"));
        m_rfidStatusLabel->setToolTip(message);
        emit statusMessage(message, 8000);
    });

    if (!QCoreApplication::arguments().contains(QStringLiteral("--no-serial")))
        m_rfid->connecterAutomatiquement();
    majEtatRfid(m_rfid->estConnecte(), m_rfid->portActuel());
}

void VehiclesWidget::majEtatRfid(bool connecte, const QString &port)
{
    if (connecte) {
        m_rfidStatusLabel->setText(QStringLiteral("Arduino connecté (") + port + QStringLiteral(")"));
        setLabelClass(m_rfidStatusLabel, QStringLiteral("textSuccess"));
        m_rfidStatusLabel->setToolTip(QString());
    } else {
        m_rfidStatusLabel->setText(QStringLiteral("Arduino non connecté"));
        setLabelClass(m_rfidStatusLabel, QStringLiteral("textWarning"));
        m_rfidStatusLabel->setToolTip(m_rfid ? m_rfid->derniereErreur() : QString());
    }
}

void VehiclesWidget::traiterUidRfid(const QString &uid)
{
    if (m_rfidAssociationMode && m_rfidDialog) {
        m_rfidDialog->setUid(uid);
        m_rfidLastLabel->setText(QStringLiteral("Carte lue pour association : ") + uid);
        return;
    }

    m_rfidLastLabel->setText(QStringLiteral("Carte lue : ") + uid);
    m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#1F4E79;"));
    if (!DatabaseManager::isConnected()) {
        const QString message = QStringLiteral("Oracle non connecté : aucun statut de véhicule modifié.");
        m_rfidLastLabel->setText(message);
        m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#C00000;"));
        emit statusMessage(message, 8000);
        return;
    }

    const RfidToggleResult result = RfidService::toggle(DatabaseManager::database(), uid);
    if (result.outcome == RfidToggleResult::Updated) {
        for (int i = 0; i < m_vehicules.size(); ++i) {
            if (m_vehicules[i].id().mid(1).toInt() != result.vehicleId)
                continue;
            m_vehicules[i].setDisponibilite(result.newStatus);
            if (m_vehiculeEditIndex == i)
                m_vehicleDispo->setCurrentText(result.newStatus);
        }
        refreshVehiculesTable();
        emit vehiclesChanged();
        const QString message = QStringLiteral("V%1 — %2 : %3")
                                    .arg(result.vehicleId, 3, 10, QChar('0'))
                                    .arg(result.immatriculation, result.newStatus);
        m_rfidLastLabel->setText(QStringLiteral("Dernier véhicule : ") + message);
        m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#2E7D32; font-weight:600;"));
        emit statusMessage(QStringLiteral("RFID — ") + message, 8000);
        return;
    }

    if (result.outcome == RfidToggleResult::UnknownCard) {
        const QString message = QStringLiteral("CARTE INCONNUE — UID ") + uid;
        m_rfidLastLabel->setText(message);
        m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#C00000; font-weight:600;"));
        QMessageBox::warning(this, QStringLiteral("RFID"), message);
        return;
    }

    if (result.outcome == RfidToggleResult::UnsupportedStatus) {
        QMessageBox::information(this, QStringLiteral("RFID"), result.error);
        return;
    }

    if (result.outcome == RfidToggleResult::ConcurrentChange) {
        refreshView();
        QMessageBox::warning(this, QStringLiteral("RFID"), result.error);
        return;
    }

    QString message = result.error;
    if (message.contains(QStringLiteral("ORA-00942"), Qt::CaseInsensitive))
        message += QStringLiteral("\n\nNote : le schéma officiel database (1).sql ne contient pas la table RFID_VEHICULE.");
    m_rfidLastLabel->setText(QStringLiteral("Table RFID_VEHICULE absente ou erreur Oracle."));
    m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#C00000; font-weight:600;"));
    QMessageBox::warning(this, QStringLiteral("RFID — Oracle"), message);
}

void VehiclesWidget::ouvrirRfid()
{
    if (m_rfidDialog) {
        m_rfidDialog->show();
        m_rfidDialog->raise();
        m_rfidDialog->activateWindow();
        return;
    }
    m_rfidDialog = new RfidDialog(m_rfid, m_vehicules, this);
    m_rfidDialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_rfidDialog, &RfidDialog::connectionRequested, this, &VehiclesWidget::connecterRfid);
    connect(m_rfidDialog, &RfidDialog::disconnectionRequested, this, &VehiclesWidget::deconnecterRfid);
    connect(m_rfidDialog, &RfidDialog::associationRequested, this, &VehiclesWidget::associerRfid);
    connect(m_rfidDialog, &RfidDialog::captureStarted, this, [this]() { m_rfidAssociationMode = true; });
    connect(m_rfidDialog, &RfidDialog::captureEnded, this, &VehiclesWidget::finCaptureRfid);
    connect(m_rfidDialog, &QDialog::finished, this, [this]() { finCaptureRfid(); });
    m_rfidDialog->show();
}

void VehiclesWidget::connecterRfid(const QString &port)
{
    if (m_rfid->connecter(port))
        return;
    const QString message = m_rfid->derniereErreur();
    if (m_rfidDialog)
        m_rfidDialog->afficherResultat(message, false);
    QMessageBox::critical(this, QStringLiteral("Connexion Arduino"), message);
}

void VehiclesWidget::deconnecterRfid()
{
    m_rfidAssociationMode = false;
    m_rfid->deconnecter();
}

void VehiclesWidget::associerRfid(const QString &uid, int vehicleId)
{
    m_rfidAssociationMode = false;
    if (!DatabaseManager::isConnected()) {
        const QString message = QStringLiteral("Connexion Oracle requise pour enregistrer une association RFID.");
        if (m_rfidDialog)
            m_rfidDialog->afficherResultat(message, false);
        QMessageBox::warning(this, QStringLiteral("Association RFID"), message);
        return;
    }

    const RfidAssociationResult result = RfidService::associate(DatabaseManager::database(), uid, vehicleId);
    QString message;
    bool succes = false;
    switch (result.outcome) {
    case RfidAssociationResult::Associated:
    case RfidAssociationResult::Reassociated:
        succes = true;
        message = QStringLiteral("Carte %1 associée au véhicule V%2 (%3).")
                      .arg(uid).arg(vehicleId, 3, 10, QChar('0')).arg(result.immatriculation);
        m_rfidLastLabel->setText(message);
        m_rfidLastLabel->setStyleSheet(QStringLiteral("color:#2E7D32; font-weight:600;"));
        break;
    case RfidAssociationResult::AlreadyAssociated:
        succes = true;
        message = QStringLiteral("Cette carte RFID est déjà associée à ce véhicule.");
        break;
    case RfidAssociationResult::VehicleNotFound:
        message = result.error;
        break;
    case RfidAssociationResult::DatabaseError:
        message = result.error;
        if (message.contains(QStringLiteral("ORA-00942"), Qt::CaseInsensitive))
            message += QStringLiteral("\n\nNote : le schéma officiel database (1).sql ne contient pas la table RFID_VEHICULE.");
        break;
    }

    if (m_rfidDialog)
        m_rfidDialog->afficherResultat(message, succes);
    if (!succes)
        QMessageBox::warning(this, QStringLiteral("Association RFID"), message);
}

void VehiclesWidget::finCaptureRfid()
{
    m_rfidAssociationMode = false;
}

void VehiclesWidget::chargerVehiculesFromDb()
{
    m_vehicules.clear();
    if (!DatabaseManager::isConnected())
        return;

    QSqlQuery q(DatabaseManager::database());
    q.prepare(QStringLiteral(
        "SELECT id_vehicule, immatriculation, type_vehicule, modele, etat, disponibilite, "
        "TO_CHAR(date_maintenance, 'YYYY-MM-DD') "
        "FROM vehicule ORDER BY id_vehicule"));
    if (!q.exec()) {
        QMessageBox::warning(this, QStringLiteral("Erreur Oracle"),
                             QStringLiteral("Impossible de charger VEHICULE : ") + q.lastError().text());
        return;
    }
    while (q.next()) {
        const QString id = QStringLiteral("V%1").arg(q.value(0).toInt(), 3, 10, QChar('0'));
        QString type = Vehicule::typeNormalise(q.value(2).toString());
        QString etat = Vehicule::etatNormalise(q.value(4).toString());
        const QString dispo = Vehicule::dispoNormalisee(q.value(5).toString());
        if (!Vehicule::types().contains(type))
            type = QStringLiteral("Camion");
        if (!Vehicule::etats().contains(etat))
            etat = QStringLiteral("À contrôler");

        const QString dateTexte = q.value(6).toString().trimmed();
        QDate date;
        if (!dateTexte.isEmpty()) {
            date = QDate::fromString(dateTexte, QStringLiteral("yyyy-MM-dd"));
            if (!date.isValid())
                date = q.value(6).toDate();
        }
        m_vehicules.append(Vehicule(id, q.value(1).toString(), type,
                                    q.value(3).toString(), etat, dispo, date));
    }
}

QStringList VehiclesWidget::appliquerMaintenancePreventive()
{
    QStringList modifies;
    if (!DatabaseManager::isConnected())
        return modifies;

    QString erreur;
    for (int i = 0; i < m_vehicules.size(); ++i) {
        const Vehicule v = m_vehicules[i];
        if (!v.maintenanceDepassee())
            continue;
        if (v.disponibilite() == QStringLiteral("En mission") || v.etat() == QStringLiteral("Hors service"))
            continue;

        QString nouvelEtat = v.etat();
        if (nouvelEtat == QStringLiteral("Bon"))
            nouvelEtat = QStringLiteral("À contrôler");
        if (v.disponibilite() == QStringLiteral("En maintenance") && nouvelEtat == v.etat())
            continue;

        QSqlQuery q(DatabaseManager::database());
        q.prepare(QStringLiteral("UPDATE vehicule SET etat=:etat, disponibilite=:dispo WHERE id_vehicule=:id"));
        q.bindValue(QStringLiteral(":etat"), nouvelEtat);
        q.bindValue(QStringLiteral(":dispo"), QStringLiteral("En maintenance"));
        q.bindValue(QStringLiteral(":id"), v.id().mid(1).toInt());
        if (!q.exec()) {
            erreur = q.lastError().text();
            continue;
        }
        m_vehicules[i].setEtat(nouvelEtat);
        m_vehicules[i].setDisponibilite(QStringLiteral("En maintenance"));
        modifies << QStringLiteral("%1 — %2 (maintenance prévue le %3)")
                        .arg(v.id(), v.immatriculation(), v.dateMaintenance().toString(QStringLiteral("dd/MM/yyyy")));
    }

    if (!erreur.isEmpty())
        emit statusMessage(QStringLiteral("Alerte maintenance préventive : ") + erreur, 8000);
    return modifies;
}

void VehiclesWidget::verifierAlertesMaintenance()
{
    if (m_envoiMailAutomatique || m_echecMailAutomatique || m_vehicules.isEmpty())
        return;

    const ReglagesMaintenanceMail reglages = ReglagesMaintenanceMail::charger();
    if (!reglages.automatique || !reglages.estConfigure())
        return;

    QSettings notifications(QSettings::IniFormat, QSettings::UserScope,
                            QStringLiteral("SmartFireStation"), QStringLiteral("VehiculesMaintenanceMail"));
    QList<Vehicule> aNotifier;
    for (const Vehicule &vehicule : m_vehicules) {
        if (vehicule.etat() == QStringLiteral("Hors service") || !vehicule.maintenanceDepassee())
            continue;
        if (!notifications.value(cleNotificationMaintenance(vehicule), false).toBool())
            aNotifier.append(vehicule);
    }
    if (aNotifier.isEmpty())
        return;

    m_envoiMailAutomatique = true;
    MaintenanceMailClient *client = new MaintenanceMailClient(
        reglages, sujetAlerteMaintenance(aNotifier.size()),
        corpsAlerteMaintenance(aNotifier), this);
    m_clientMailAutomatique = client;

    connect(client, &MaintenanceMailClient::succes, this, [this, aNotifier]() {
        QSettings notifications(QSettings::IniFormat, QSettings::UserScope,
                                QStringLiteral("SmartFireStation"), QStringLiteral("VehiculesMaintenanceMail"));
        for (const Vehicule &vehicule : aNotifier)
            notifications.setValue(cleNotificationMaintenance(vehicule), true);
        notifications.sync();
        emit statusMessage(QStringLiteral("Alerte e-mail de maintenance envoyée (%1 véhicule(s)).").arg(aNotifier.size()), 8000);
    });
    connect(client, &MaintenanceMailClient::echec, this, [this](const QString &message) {
        m_echecMailAutomatique = true;
        QSettings reglages(QSettings::IniFormat, QSettings::UserScope,
                           QStringLiteral("SmartFireStation"), QStringLiteral("VehiculesMaintenanceMail"));
        reglages.setValue(QStringLiteral("echecAutomatique"), true);
        reglages.sync();
        emit statusMessage(QStringLiteral("Échec alerte e-mail maintenance : ") + message, 10000);
    });
    connect(client, &QObject::destroyed, this, [this]() {
        m_clientMailAutomatique = nullptr;
        m_envoiMailAutomatique = false;
    });

    if (!client->envoyer()) {
        client->disconnect(this);
        m_clientMailAutomatique = nullptr;
        m_envoiMailAutomatique = false;
        client->deleteLater();
    }
}

int VehiclesWidget::vehiculeSelectionne() const
{
    const int ligne = ui->tableWidgetVehicules->currentRow();
    if (ligne < 0 || ligne >= m_vehicules.size())
        return -1;
    return ligne;
}

QString VehiclesWidget::prochainIdVehicule() const
{
    int max = 0;
    for (const Vehicule &v : m_vehicules) {
        const int numero = v.id().mid(1).toInt();
        if (numero > max)
            max = numero;
    }
    return QStringLiteral("V%1").arg(max + 1, 3, 10, QChar('0'));
}

void VehiclesWidget::refreshVehiculesTable()
{
    const QStringList retires = appliquerMaintenancePreventive();
    verifierAlertesMaintenance();
    if (!retires.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Maintenance préventive"),
            QStringLiteral("Véhicule(s) placé(s) automatiquement en maintenance :\n\n• ") + retires.join(QStringLiteral("\n• ")));
        emit vehiclesChanged();
    }

    const int ligneCourante = ui->tableWidgetVehicules->currentRow();
    const QColor noir(QStringLiteral("#1F1F1F"));

    ui->tableWidgetVehicules->setRowCount(m_vehicules.size());
    for (int r = 0; r < m_vehicules.size(); ++r) {
        const Vehicule &v = m_vehicules[r];

        QColor couleurEtat = noir;
        bool etatGras = false;
        if (v.etat() == QStringLiteral("À contrôler")) {
            couleurEtat = QColor(QStringLiteral("#B45309"));
            etatGras = true;
        } else if (v.etat() == QStringLiteral("Hors service")) {
            couleurEtat = QColor(QStringLiteral("#C00000"));
            etatGras = true;
        }

        QColor couleurDispo(QStringLiteral("#C00000"));
        if (v.disponibilite() == QStringLiteral("Disponible"))
            couleurDispo = QColor(QStringLiteral("#2E7D32"));
        else if (v.disponibilite() == QStringLiteral("En mission"))
            couleurDispo = QColor(QStringLiteral("#B45309"));

        QColor couleurDate = noir;
        bool dateGras = false;
        QString infoDate;
        if (v.maintenanceDepassee()) {
            dateGras = true;
            couleurDate = QColor(QStringLiteral("#C00000"));
            infoDate = QStringLiteral("Maintenance dépassée de %1 jour(s)").arg(-v.joursAvantMaintenance());
        } else if (v.disponibilite() != QStringLiteral("En maintenance") && v.maintenanceProche()) {
            dateGras = true;
            couleurDate = QColor(QStringLiteral("#B45309"));
            infoDate = QStringLiteral("Maintenance dans %1 jour(s)").arg(v.joursAvantMaintenance());
        }

        ui->tableWidgetVehicules->setItem(r, 0, creerItem(v.id(), noir, false));
        ui->tableWidgetVehicules->setItem(r, 1, creerItem(v.immatriculation(), noir, false));
        ui->tableWidgetVehicules->setItem(r, 2, creerItem(v.type(), noir, false));
        ui->tableWidgetVehicules->setItem(r, 3, creerItem(v.modele(), noir, false));
        ui->tableWidgetVehicules->setItem(r, 4, creerItem(v.etat(), couleurEtat, etatGras));
        ui->tableWidgetVehicules->setItem(r, 5, creerItem(v.disponibilite(), couleurDispo, true));
        QTableWidgetItem *itemDate = creerItem(
            v.dateMaintenance().isValid() ? v.dateMaintenance().toString(QStringLiteral("dd/MM/yyyy")) : QStringLiteral("—"),
            couleurDate, dateGras);
        itemDate->setToolTip(infoDate);
        ui->tableWidgetVehicules->setItem(r, 6, itemDate);
    }
    if (ligneCourante >= 0 && ligneCourante < m_vehicules.size())
        ui->tableWidgetVehicules->selectRow(ligneCourante);

    filtrerVehicules();

    int dispo = 0, maintenance = 0;
    for (const Vehicule &v : m_vehicules) {
        if (v.disponibilite() == QStringLiteral("Disponible"))
            dispo++;
        else if (v.disponibilite() == QStringLiteral("En maintenance"))
            maintenance++;
    }
    const int total = m_vehicules.size();
    const QStringList types = Vehicule::types();
    QStringList labels;
    QList<int> values;
    for (const QString &t : types) {
        int count = 0;
        for (const Vehicule &v : m_vehicules)
            if (v.type() == t)
                ++count;
        labels << t;
        values << count;
    }
    m_vehiculeStatsChart->setData(labels, values);

    const int indisponibles = qMax(0, total - dispo - maintenance);
    const int pctDispo = total > 0 ? qRound(100.0 * dispo / total) : 0;
    if (auto *w = ui->frameStatsVehicules->findChild<QLabel *>(QStringLiteral("statsAvailableCount")))
        w->setText(QString::number(dispo));
    if (auto *w = ui->frameStatsVehicules->findChild<QLabel *>(QStringLiteral("statsMaintenanceCount")))
        w->setText(QString::number(maintenance));
    if (auto *w = ui->frameStatsVehicules->findChild<QLabel *>(QStringLiteral("statsUnavailableCount")))
        w->setText(QString::number(indisponibles));
    if (auto *w = ui->frameStatsVehicules->findChild<QProgressBar *>(QStringLiteral("statsAvailableBar")))
        w->setValue(total ? qRound(100.0 * dispo / total) : 0);
    if (auto *w = ui->frameStatsVehicules->findChild<QProgressBar *>(QStringLiteral("statsMaintenanceBar")))
        w->setValue(total ? qRound(100.0 * maintenance / total) : 0);
    if (auto *w = ui->frameStatsVehicules->findChild<QProgressBar *>(QStringLiteral("statsUnavailableBar")))
        w->setValue(total ? qRound(100.0 * indisponibles / total) : 0);
    if (auto *w = ui->frameStatsVehicules->findChild<QLabel *>(QStringLiteral("statsAvailabilityValue")))
        w->setText(QStringLiteral("%1 %").arg(pctDispo));

    refreshVehiculePropose();
}

void VehiclesWidget::on_btnAjouterVehicule_clicked()
{
    if (!m_canManage) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas d'ajouter des véhicules."));
        return;
    }
    annulerVehiculeInline();
    m_vehicleId->setText(prochainIdVehicule());
    m_formVehicule->setTitle(QStringLiteral("Ajouter un véhicule — remplissez les champs ci-dessous"));
    m_vehicleImmat->setFocus();
}

void VehiclesWidget::on_btnModifierVehicule_clicked()
{
    if (!m_canManage) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas de modifier des véhicules."));
        return;
    }
    const int i = vehiculeSelectionne();
    if (i < 0) {
        QMessageBox::information(this, QStringLiteral("Modifier un véhicule"),
                                 QStringLiteral("Sélectionnez d'abord un véhicule dans la liste."));
        return;
    }
    const Vehicule &v = m_vehicules[i];
    m_vehiculeEditIndex = i;
    m_vehicleId->setText(v.id());
    m_vehicleImmat->setText(v.immatriculation());
    m_vehicleType->setCurrentText(v.type());
    m_vehicleModele->setText(v.modele());
    m_vehicleEtat->setCurrentText(v.etat());
    m_vehicleDispo->setCurrentText(v.disponibilite());
    m_vehicleDate->setDate(v.dateMaintenance().isValid() ? v.dateMaintenance() : QDate::currentDate().addMonths(3));
    m_formVehicule->setTitle(QStringLiteral("Modification du véhicule ") + v.id());
}

void VehiclesWidget::enregistrerVehiculeInline()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour enregistrer un véhicule."));
        return;
    }
    if (!m_canManage) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas de modifier les véhicules."));
        return;
    }

    const QString immat = m_vehicleImmat->text().trimmed().toUpper();
    const QString modele = m_vehicleModele->text().trimmed();
    if (immat.isEmpty() || modele.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Saisie incorrecte"),
                             QStringLiteral("L'immatriculation et le modèle sont obligatoires."));
        return;
    }
    for (int i = 0; i < m_vehicules.size(); ++i) {
        if (i != m_vehiculeEditIndex && m_vehicules[i].immatriculation().compare(immat, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(this, QStringLiteral("Doublon"),
                                 QStringLiteral("Cette immatriculation existe déjà."));
            return;
        }
    }

    const bool editing = m_vehiculeEditIndex >= 0 && m_vehiculeEditIndex < m_vehicules.size();
    QString typeDb = m_vehicleType->currentText();
    if (typeDb == QStringLiteral("Citerne"))
        typeDb = QStringLiteral("Camion-citerne");
    QString etatDb = m_vehicleEtat->currentText();
    if (etatDb == QStringLiteral("Bon"))
        etatDb = QStringLiteral("Operationnel");

    QSqlQuery q(DatabaseManager::database());
    if (editing) {
        q.prepare(QStringLiteral(
            "UPDATE vehicule SET immatriculation=:immat, type_vehicule=:type, modele=:modele, "
            "etat=:etat, disponibilite=:dispo, date_maintenance=TO_DATE(:date, 'YYYY-MM-DD') "
            "WHERE id_vehicule=:id"));
        q.bindValue(QStringLiteral(":id"), m_vehicules[m_vehiculeEditIndex].id().mid(1).toInt());
    } else {
        q.prepare(QStringLiteral(
            "INSERT INTO vehicule (immatriculation, type_vehicule, modele, etat, disponibilite, date_maintenance) "
            "VALUES (:immat, :type, :modele, :etat, :dispo, TO_DATE(:date, 'YYYY-MM-DD'))"));
    }
    q.bindValue(QStringLiteral(":immat"), immat);
    q.bindValue(QStringLiteral(":type"), typeDb);
    q.bindValue(QStringLiteral(":modele"), modele);
    q.bindValue(QStringLiteral(":etat"), etatDb);
    q.bindValue(QStringLiteral(":dispo"), m_vehicleDispo->currentText());
    q.bindValue(QStringLiteral(":date"), m_vehicleDate->date().toString(QStringLiteral("yyyy-MM-dd")));

    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("Erreur Oracle"),
                              QStringLiteral("Enregistrement du véhicule impossible : ") + q.lastError().text());
        return;
    }

    annulerVehiculeInline();
    chargerVehiculesFromDb();
    refreshVehiculesTable();
    emit vehiclesChanged();
    emit statusMessage(editing ? QStringLiteral("Véhicule modifié dans Oracle.")
                               : QStringLiteral("Véhicule ajouté dans Oracle."), 5000);
}

void VehiclesWidget::annulerVehiculeInline()
{
    m_vehiculeEditIndex = -1;
    m_vehicleId->setText(prochainIdVehicule());
    m_vehicleImmat->clear();
    m_vehicleModele->clear();
    m_vehicleType->setCurrentIndex(0);
    m_vehicleEtat->setCurrentIndex(0);
    m_vehicleDispo->setCurrentText(QStringLiteral("Disponible"));
    m_vehicleDate->setDate(QDate::currentDate().addMonths(3));
    m_formVehicule->setTitle(QStringLiteral("Fiche du véhicule"));
}

void VehiclesWidget::on_btnSupprimerVehicule_clicked()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour supprimer un véhicule."));
        return;
    }
    if (!m_canManage) {
        QMessageBox::warning(this, QStringLiteral("Accès refusé"),
                             QStringLiteral("Votre rôle ne permet pas de supprimer des véhicules."));
        return;
    }
    const int i = vehiculeSelectionne();
    if (i < 0) {
        QMessageBox::information(this, QStringLiteral("Supprimer un véhicule"),
                                 QStringLiteral("Sélectionnez d'abord un véhicule dans la liste."));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Supprimer un véhicule"),
                              QStringLiteral("Voulez-vous vraiment supprimer le véhicule ")
                              + m_vehicules[i].immatriculation() + QStringLiteral(" ?"))
        != QMessageBox::Yes)
        return;

    QSqlQuery q(DatabaseManager::database());
    q.prepare(QStringLiteral("DELETE FROM vehicule WHERE id_vehicule=:id"));
    q.bindValue(QStringLiteral(":id"), m_vehicules[i].id().mid(1).toInt());
    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("Erreur Oracle"),
                              QStringLiteral("Suppression impossible : ") + q.lastError().text());
        return;
    }

    chargerVehiculesFromDb();
    ui->tableWidgetVehicules->setCurrentCell(-1, -1);
    refreshVehiculesTable();
    emit vehiclesChanged();
    emit statusMessage(QStringLiteral("Véhicule supprimé."), 5000);
}

void VehiclesWidget::on_tableWidgetVehicules_cellDoubleClicked(int, int)
{
    on_btnModifierVehicule_clicked();
}

void VehiclesWidget::filtrerVehicules()
{
    const QString texte = ui->lineEditRechercheVehicule->text().trimmed();
    int visibles = 0;
    for (int r = 0; r < m_vehicules.size(); ++r) {
        const Vehicule &v = m_vehicules[r];
        const bool trouve = texte.isEmpty()
                            || v.immatriculation().contains(texte, Qt::CaseInsensitive)
                            || v.type().contains(texte, Qt::CaseInsensitive)
                            || v.modele().contains(texte, Qt::CaseInsensitive)
                            || v.id().contains(texte, Qt::CaseInsensitive);
        ui->tableWidgetVehicules->setRowHidden(r, !trouve);
        if (trouve)
            visibles++;
    }
    if (!texte.isEmpty())
        emit statusMessage(QStringLiteral("%1 résultat(s)").arg(visibles), 4000);
}

void VehiclesWidget::on_btnRechercherVehicule_clicked()
{
    filtrerVehicules();
}

void VehiclesWidget::on_lineEditRechercheVehicule_textChanged(const QString &)
{
    filtrerVehicules();
}

bool VehiclesWidget::doitEchangerVehicules(const Vehicule &a, const Vehicule &b, int critere)
{
    if (critere == 0)
        return Vehicule::etats().indexOf(a.etat()) > Vehicule::etats().indexOf(b.etat());
    return Vehicule::types().indexOf(a.type()) > Vehicule::types().indexOf(b.type());
}

void VehiclesWidget::on_btnTrierVehicule_clicked()
{
    const int critere = ui->comboTriVehicule->currentIndex();
    const int n = m_vehicules.size();
    for (int i = 0; i < n - 1; ++i) {
        for (int j = 0; j < n - 1 - i; ++j) {
            if (doitEchangerVehicules(m_vehicules[j], m_vehicules[j + 1], critere))
                qSwap(m_vehicules[j], m_vehicules[j + 1]);
        }
    }
    ui->tableWidgetVehicules->setCurrentCell(-1, -1);
    refreshVehiculesTable();
    emit statusMessage(QStringLiteral("Liste des véhicules triée."), 4000);
}

void VehiclesWidget::on_btnExportVehicule_clicked()
{
    QStringList entetes;
    for (int c = 0; c < ui->tableWidgetVehicules->columnCount(); ++c)
        entetes << ui->tableWidgetVehicules->horizontalHeaderItem(c)->text();

    QList<QStringList> lignes;
    for (int r = 0; r < ui->tableWidgetVehicules->rowCount(); ++r) {
        if (ui->tableWidgetVehicules->isRowHidden(r))
            continue;
        QStringList ligne;
        for (int c = 0; c < ui->tableWidgetVehicules->columnCount(); ++c)
            ligne << ui->tableWidgetVehicules->item(r, c)->text();
        lignes << ligne;
    }
    if (lignes.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Export PDF"), QStringLiteral("Aucune donnée à exporter."));
        return;
    }
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString chemin = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter en PDF"),
                                                  dossier + QStringLiteral("/vehicules.pdf"),
                                                  QStringLiteral("Fichiers PDF (*.pdf)"));
    if (chemin.isEmpty())
        return;
    if (!chemin.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive))
        chemin += QStringLiteral(".pdf");

    if (!SmartFireUtils::creerPdfTableau(chemin, QStringLiteral("Liste des véhicules"), entetes, lignes)) {
        QMessageBox::warning(this, QStringLiteral("Export PDF"), QStringLiteral("Impossible de créer le fichier PDF."));
        return;
    }
    emit statusMessage(QStringLiteral("PDF exporté : ") + chemin, 6000);
    if (QMessageBox::question(this, QStringLiteral("Export PDF"),
                              QStringLiteral("Le PDF a été créé.\nVoulez-vous l'ouvrir maintenant ?"))
        == QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
}

StatCritere VehiclesWidget::statVehiculesParEtat() const
{
    QStringList reelles;
    for (const Vehicule &v : m_vehicules)
        reelles << v.etat();
    return compterParValeur(QStringLiteral("État"), Vehicule::etats(), reelles);
}

StatCritere VehiclesWidget::statVehiculesParDispo() const
{
    QStringList reelles;
    for (const Vehicule &v : m_vehicules)
        reelles << v.disponibilite();
    return compterParValeur(QStringLiteral("Disponibilité"), Vehicule::disponibilites(), reelles);
}

void VehiclesWidget::on_btnStatsVehicule_clicked() {}

void VehiclesWidget::refreshVehiculePropose()
{
    m_vehiculePropose = -1;
    ui->frameMission->hide();
    const QStringList typesPreferes = Vehicule::typesPourIntervention(ui->comboIntervention->currentText());

    for (int t = 0; t < typesPreferes.size() && m_vehiculePropose < 0; ++t) {
        int meilleur = -1;
        for (int i = 0; i < m_vehicules.size(); ++i) {
            const Vehicule &v = m_vehicules[i];
            if (v.type() == typesPreferes[t] && v.disponibilite() == QStringLiteral("Disponible")
                && v.etat() == QStringLiteral("Bon") && !v.maintenanceDepassee()) {
                if (meilleur < 0 || v.dateMaintenance() > m_vehicules[meilleur].dateMaintenance())
                    meilleur = i;
            }
        }
        m_vehiculePropose = meilleur;
    }

    if (m_vehiculePropose < 0) {
        ui->labelVehiculePropose->setText(QStringLiteral("Aucun véhicule adapté"));
        ui->labelVehiculeInfo->setText(QStringLiteral("Aucun véhicule disponible en bon état."));
        setLabelClass(ui->labelVehiculeInfo, QStringLiteral("textWarning"));
        ui->btnUtiliserVehicule->setEnabled(false);
        return;
    }
    const Vehicule &v = m_vehicules[m_vehiculePropose];
    ui->labelVehiculePropose->setText(v.id() + QStringLiteral(" — ") + v.type() + QStringLiteral(" ") + v.modele());
    QString info = v.disponibilite() + QStringLiteral(" • État : ") + v.etat();
    if (v.maintenanceProche())
        info += QStringLiteral(" • maintenance dans %1 j").arg(v.joursAvantMaintenance());
    ui->labelVehiculeInfo->setText(info);
    setLabelClass(ui->labelVehiculeInfo, QStringLiteral("textSuccess"));
    ui->btnUtiliserVehicule->setEnabled(true);
}

void VehiclesWidget::on_comboIntervention_currentIndexChanged(int) { refreshVehiculePropose(); }
void VehiclesWidget::on_btnUtiliserVehicule_clicked()
{
    if (m_vehiculePropose >= 0)
        affecterVehiculePropose(this, m_vehiculePropose, ui->comboIntervention->currentText());
}

RecommandationVehicule VehiclesWidget::recommanderVehicule(const QString &intervention) const
{
    RecommandationVehicule r;
    const QStringList typesPreferes = Vehicule::typesPourIntervention(intervention);
    int meilleur = -1, meilleurRang = 0, nbCandidats = 0;
    bool typeTrouve = false;
    QStringList ecartes;

    for (int i = 0; i < m_vehicules.size(); ++i) {
        const Vehicule &v = m_vehicules[i];
        const int rang = typesPreferes.indexOf(v.type());
        if (rang < 0)
            continue;
        typeTrouve = true;

        QString raison;
        if (v.disponibilite() != QStringLiteral("Disponible"))
            raison = QStringLiteral("non disponible (") + v.disponibilite().toLower() + QStringLiteral(")");
        else if (v.etat() == QStringLiteral("Hors service"))
            raison = QStringLiteral("hors service");
        else if (v.etat() != QStringLiteral("Bon"))
            raison = QStringLiteral("état « ") + v.etat() + QStringLiteral(" »");
        else if (v.maintenanceDepassee())
            raison = QStringLiteral("maintenance dépassée de %1 j").arg(-v.joursAvantMaintenance());

        if (!raison.isEmpty()) {
            ecartes << QStringLiteral("%1 (%2) : %3").arg(v.id(), v.type(), raison);
            continue;
        }
        nbCandidats++;
        if (meilleur < 0 || rang < meilleurRang
            || (rang == meilleurRang && v.dateMaintenance() > m_vehicules[meilleur].dateMaintenance())) {
            meilleur = i;
            meilleurRang = rang;
        }
    }

    QString texteEcartes;
    if (!ecartes.isEmpty()) {
        texteEcartes = QStringLiteral("Véhicules écartés : ") + ecartes.mid(0, 3).join(QStringLiteral(" ; "));
        if (ecartes.size() > 3)
            texteEcartes += QStringLiteral(" ; … (+%1)").arg(ecartes.size() - 3);
    }

    if (meilleur < 0) {
        r.titre = QStringLiteral("Aucun véhicule adapté disponible");
        r.info = QStringLiteral("⚠ Aucun véhicule disponible en bon état pour « ") + intervention + QStringLiteral(" ».");
        r.avertissement = true;
        r.explication = QStringLiteral("Types adaptés : ") + typesPreferes.join(QStringLiteral(", ")) + QStringLiteral(".");
        r.explication += typeTrouve ? (QStringLiteral("\n") + texteEcartes)
                                    : QStringLiteral("\nLe parc ne contient aucun véhicule de ces types.");
        return r;
    }

    const Vehicule &v = m_vehicules[meilleur];
    r.index = meilleur;
    r.titre = v.id() + QStringLiteral(" — ") + v.type() + QStringLiteral(" ") + v.modele();
    r.info = QStringLiteral("✔ Véhicule recommandé : ") + v.disponibilite() + QStringLiteral(", état ") + v.etat();
    if (v.maintenanceProche()) {
        r.info += QStringLiteral(" — maintenance dans %1 j").arg(v.joursAvantMaintenance());
        r.avertissement = true;
    }
    r.details = QStringLiteral("Immatriculation : %1\nType : %2\nModèle : %3\nÉtat : %4\nDisponibilité : %5\nMaintenance : %6")
                    .arg(v.immatriculation(), v.type(), v.modele(), v.etat(), v.disponibilite(),
                         v.dateMaintenance().isValid() ? v.dateMaintenance().toString(QStringLiteral("dd/MM/yyyy")) : QStringLiteral("—"));
    r.explication = QStringLiteral("Sélectionné parmi %1 candidat(s) disponible(s) en bon état.").arg(nbCandidats);
    if (!texteEcartes.isEmpty())
        r.explication += QStringLiteral("\n") + texteEcartes;
    return r;
}

// AUTHORITATIVE SCHEMA FIX:
// Uses MISSION.id_vehicule FK directly (NO MISSION_VEHICULE table) in a transaction.
int VehiclesWidget::affecterVehiculeOracle(QWidget *parent, int indexVehicule, const QString &intervention, QString &message)
{
    const Vehicule &v = m_vehicules[indexVehicule];
    const int idVehicule = v.id().mid(1).toInt();
    QSqlDatabase db = DatabaseManager::database();

    // 1) Open missions matching intervention type
    QSqlQuery qm(db);
    if (!qm.exec(QStringLiteral("SELECT id_mission, intitule, type_intervention, lieu, etat FROM mission ORDER BY id_mission"))) {
        message = QStringLiteral("Lecture de MISSION impossible : ") + qm.lastError().text();
        return 0;
    }
    QList<int> idsMissions;
    QStringList libelles;
    const QString typeVoulu = sansAccents(intervention);
    while (qm.next()) {
        const QString etat = sansAccents(qm.value(4).toString()).replace('_', ' ');
        const bool ouverte = etat.contains(QStringLiteral("planif")) || etat.contains(QStringLiteral("en cours"));
        const QString typeMission = sansAccents(qm.value(2).toString());
        const bool memeType = !typeMission.isEmpty()
                              && (typeMission == typeVoulu || typeMission.contains(typeVoulu) || typeVoulu.contains(typeMission));
        if (!ouverte || !memeType)
            continue;
        idsMissions << qm.value(0).toInt();
        libelles << QStringLiteral("M%1 — %2 (%3, %4)")
                        .arg(qm.value(0).toInt())
                        .arg(qm.value(1).toString(), qm.value(3).toString(), qm.value(4).toString());
    }
    if (idsMissions.isEmpty())
        return -1;

    int choix = 0;
    if (idsMissions.size() > 1) {
        bool ok = false;
        const QString selection = QInputDialog::getItem(parent, QStringLiteral("Mission à affecter"),
            QStringLiteral("Choisissez la mission ouverte :"), libelles, 0, false, &ok);
        if (!ok)
            return 2;
        choix = qMax(0, libelles.indexOf(selection));
    }
    const int idMission = idsMissions[choix];

    // 2) Recheck vehicle availability in Oracle
    QSqlQuery qv(db);
    qv.prepare(QStringLiteral("SELECT disponibilite FROM vehicule WHERE id_vehicule = :id"));
    qv.bindValue(QStringLiteral(":id"), idVehicule);
    if (!qv.exec() || !qv.next()) {
        message = QStringLiteral("Véhicule introuvable dans Oracle.");
        return 0;
    }
    const QString dispoBrute = qv.value(0).toString();
    if (Vehicule::dispoNormalisee(dispoBrute) != QStringLiteral("Disponible")) {
        message = v.id() + QStringLiteral(" n'est plus disponible dans Oracle (") + dispoBrute + QStringLiteral(").");
        return 0;
    }

    // 3) Check conflict via MISSION.id_vehicule (no MISSION_VEHICULE table)
    QSqlQuery qc(db);
    qc.prepare(QStringLiteral(
        "SELECT id_mission, intitule FROM mission "
        "WHERE id_vehicule = :v AND id_mission <> :m "
        "AND UPPER(REPLACE(REPLACE(TRIM(etat),'_',' '),'-',' ')) IN ('EN COURS','ENCOURS')"));
    qc.bindValue(QStringLiteral(":v"), idVehicule);
    qc.bindValue(QStringLiteral(":m"), idMission);
    if (qc.exec() && qc.next()) {
        message = QStringLiteral("Conflit : %1 est déjà affecté à la mission M%2 (%3), en cours.")
                      .arg(v.id()).arg(qc.value(0).toInt()).arg(qc.value(1).toString());
        return 0;
    }

    // 4) Transaction: update MISSION.id_vehicule AND VEHICULE.disponibilite together
    if (!db.transaction()) {
        message = QStringLiteral("Impossible de démarrer la transaction Oracle : ") + db.lastError().text();
        return 0;
    }

    QString erreur;
    {
        QSqlQuery qMissionUpd(db);
        qMissionUpd.prepare(QStringLiteral("UPDATE mission SET id_vehicule = :v WHERE id_mission = :m"));
        qMissionUpd.bindValue(QStringLiteral(":v"), idVehicule);
        qMissionUpd.bindValue(QStringLiteral(":m"), idMission);
        if (!qMissionUpd.exec())
            erreur = QStringLiteral("Mise à jour de MISSION impossible : ") + qMissionUpd.lastError().text();
    }
    if (erreur.isEmpty()) {
        QSqlQuery qVehUpd(db);
        qVehUpd.prepare(QStringLiteral(
            "UPDATE vehicule SET disponibilite = :nouvelle WHERE id_vehicule = :id AND disponibilite = :ancienne"));
        qVehUpd.bindValue(QStringLiteral(":nouvelle"), QStringLiteral("En mission"));
        qVehUpd.bindValue(QStringLiteral(":id"), idVehicule);
        qVehUpd.bindValue(QStringLiteral(":ancienne"), dispoBrute);
        if (!qVehUpd.exec())
            erreur = QStringLiteral("Mise à jour de VEHICULE impossible : ") + qVehUpd.lastError().text();
        else if (qVehUpd.numRowsAffected() == 0)
            erreur = QStringLiteral("Le véhicule vient d'être modifié par un autre utilisateur.");
    }

    if (!erreur.isEmpty()) {
        db.rollback();
        message = erreur;
        return 0;
    }
    if (!db.commit()) {
        const QString detail = db.lastError().text();
        db.rollback();
        message = QStringLiteral("Validation (COMMIT) impossible : ") + detail;
        return 0;
    }

    message = QStringLiteral("%1 affecté à la mission %2 (MISSION.id_vehicule + disponibilité « En mission »).")
                  .arg(v.id(), libelles[choix].section(QStringLiteral(" ("), 0, 0));
    return 1;
}

void VehiclesWidget::affecterVehiculePropose(QWidget *parent, int index, const QString &intervention)
{
    if (index < 0 || index >= m_vehicules.size())
        return;
    const Vehicule &v = m_vehicules[index];
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(parent, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle pour affecter un véhicule à une mission."));
        return;
    }
    if (v.disponibilite() != QStringLiteral("Disponible")) {
        QMessageBox::warning(parent, QStringLiteral("Affectation impossible"),
                             v.id() + QStringLiteral(" n'est plus disponible."));
        return;
    }
    if (QMessageBox::question(parent, QStringLiteral("Affecter le véhicule"),
            QStringLiteral("Affecter ") + v.id() + QStringLiteral(" (") + v.type() + QStringLiteral(" ") + v.modele()
            + QStringLiteral(") à une mission de type « ") + intervention + QStringLiteral(" » ?"))
        != QMessageBox::Yes)
        return;

    QString message;
    const int resultat = affecterVehiculeOracle(parent, index, intervention, message);
    if (resultat == 2)
        return;
    if (resultat == 1) {
        chargerVehiculesFromDb();
        refreshVehiculesTable();
        emit vehiclesChanged();
        emit statusMessage(message, 10000);
        QMessageBox::information(parent, QStringLiteral("Affectation enregistrée"), message);
        return;
    }
    if (resultat == -1) {
        QMessageBox::information(parent, QStringLiteral("Aucune mission correspondante"),
            QStringLiteral("Aucune mission ouverte de type « ") + intervention + QStringLiteral(" » trouvée dans Oracle."));
        return;
    }
    QMessageBox::warning(parent, QStringLiteral("Affectation refusée"), message);
    refreshView();
}

void VehiclesWidget::ouvrirChoixVehicule()
{
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Choix adapté à la mission"));
    dlg.setMinimumWidth(480);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(20, 18, 20, 18);
    lay->setSpacing(10);

    QLabel *titre = new QLabel(QStringLiteral("Choix adapté à la mission"));
    titre->setStyleSheet(QStringLiteral("font-size:18px; font-weight:bold; color:#1F4E79;"));
    lay->addWidget(titre);

    lay->addWidget(new QLabel(QStringLiteral("Type d'intervention :")));
    QComboBox *combo = new QComboBox;
    for (int i = 0; i < ui->comboIntervention->count(); ++i)
        combo->addItem(ui->comboIntervention->itemText(i));
    lay->addWidget(combo);

    QLabel *propose = new QLabel;
    propose->setWordWrap(true);
    propose->setStyleSheet(QStringLiteral("font-size:15px; font-weight:bold; color:#1F4E79; margin-top:8px;"));
    QLabel *info = new QLabel;
    info->setWordWrap(true);
    QLabel *details = new QLabel;
    details->setWordWrap(true);
    details->setStyleSheet(QStringLiteral("background:#F4F7FB; border:1px solid #D7DEE8; border-radius:6px; padding:8px;"));
    QLabel *explication = new QLabel;
    explication->setWordWrap(true);
    explication->setStyleSheet(QStringLiteral("color:#1F4E79; font-size:12px;"));
    lay->addWidget(propose);
    lay->addWidget(info);
    lay->addWidget(details);
    lay->addWidget(explication);

    QPushButton *btnUtiliser = new QPushButton(QStringLiteral("Utiliser ce véhicule"));
    btnUtiliser->setProperty("class", QStringLiteral("btnPrimary"));
    QPushButton *btnFermer = new QPushButton(QStringLiteral("Fermer"));
    btnFermer->setProperty("class", QStringLiteral("btnSecondary"));
    QHBoxLayout *boutons = new QHBoxLayout;
    boutons->addStretch(1);
    boutons->addWidget(btnUtiliser);
    boutons->addWidget(btnFermer);
    lay->addLayout(boutons);

    int indexReco = -1;
    auto majRecommandation = [&]() {
        const RecommandationVehicule r = recommanderVehicule(combo->currentText());
        indexReco = r.index;
        propose->setText(r.titre);
        info->setText(r.info);
        info->setStyleSheet(r.avertissement ? QStringLiteral("color:#B45309; font-weight:bold;")
                                            : QStringLiteral("color:#2E7D32; font-weight:bold;"));
        details->setText(r.details);
        details->setVisible(!r.details.isEmpty());
        explication->setText(r.explication);
        btnUtiliser->setEnabled(r.index >= 0 && m_canManage);
    };
    connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [&](int) { majRecommandation(); });
    connect(btnUtiliser, &QPushButton::clicked, &dlg, [&]() {
        affecterVehiculePropose(&dlg, indexReco, combo->currentText());
        majRecommandation();
    });
    connect(btnFermer, &QPushButton::clicked, &dlg, &QDialog::accept);

    majRecommandation();
    dlg.exec();
}

void VehiclesWidget::ouvrirAlertesMail()
{
    MaintenanceMailDialog dialogue(this);
    if (dialogue.exec() == QDialog::Accepted) {
        m_echecMailAutomatique = false;
        verifierAlertesMaintenance();
    }
}

QTableWidgetItem *VehiclesWidget::creerItem(const QString &texte, const QColor &couleur, bool gras) const
{
    QTableWidgetItem *item = new QTableWidgetItem(texte);
    item->setForeground(couleur);
    if (gras) {
        QFont police = item->font();
        police.setBold(true);
        item->setFont(police);
    }
    return item;
}

void VehiclesWidget::setLabelClass(QLabel *label, const QString &classe)
{
    label->setProperty("class", classe);
    label->style()->unpolish(label);
    label->style()->polish(label);
}
