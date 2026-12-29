#include "missionswidget.h"
#include "ui_missionswidget.h"
#include "databasemanager.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPrinter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTextDocument>
#include <QUrl>
#include <QVBoxLayout>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>

MissionsWidget::MissionsWidget(QWidget *parent)
    : QWidget(parent),
      ui(new Ui::MissionsForm),
      m_model(nullptr),
      m_chartView(nullptr)
{
    ui->setupUi(this);
    setObjectName(QStringLiteral("pageMissions"));
    ui->dateEdit->setDate(QDate::currentDate());

    setupAssignmentControls();
    refreshView();
}

MissionsWidget::~MissionsWidget()
{
    delete m_model;
    delete ui;
}

void MissionsWidget::setupAssignmentControls()
{
    // Inject real Oracle FK selectors (PERSONNEL & VEHICULE) directly into the original form layout
    QVBoxLayout *formLay = ui->formLayout;
    const int descIdx = formLay->indexOf(ui->textDescription);
    const int insertAt = (descIdx >= 0) ? descIdx + 1 : 0;

    // Responsable (id_personnel FK)
    QHBoxLayout *rowPers = new QHBoxLayout();
    QLabel *lblPers = new QLabel(QStringLiteral("Personnel :"));
    lblPers->setFixedWidth(75);
    lblPers->setStyleSheet(QStringLiteral("QLabel { color: #333; font-size: 11px; border: none; }"));
    m_comboPersonnel = new QComboBox();
    m_comboPersonnel->setStyleSheet(QStringLiteral(
        "QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 4px 6px; background-color: #F9F9F9; font-size: 11px; }"));
    rowPers->addWidget(lblPers);
    rowPers->addWidget(m_comboPersonnel, 1);
    formLay->insertLayout(insertAt, rowPers);

    // Véhicule (id_vehicule FK)
    QHBoxLayout *rowVeh = new QHBoxLayout();
    QLabel *lblVeh = new QLabel(QStringLiteral("Véhicule :"));
    lblVeh->setFixedWidth(75);
    lblVeh->setStyleSheet(QStringLiteral("QLabel { color: #333; font-size: 11px; border: none; }"));
    m_comboVehicule = new QComboBox();
    m_comboVehicule->setStyleSheet(QStringLiteral(
        "QComboBox { border: 1px solid #D0D0D0; border-radius: 4px; padding: 4px 6px; background-color: #F9F9F9; font-size: 11px; }"));
    rowVeh->addWidget(lblVeh);
    rowVeh->addWidget(m_comboVehicule, 1);
    formLay->insertLayout(insertAt + 1, rowVeh);

    // Add Details / Clear buttons beside existing Metier buttons
    QHBoxLayout *extraLay = new QHBoxLayout();
    extraLay->setSpacing(6);
    m_btnDetails = new QPushButton(QStringLiteral("Détails"));
    m_btnDetails->setProperty("class", QStringLiteral("btnSecondary"));
    m_btnClear = new QPushButton(QStringLiteral("Effacer"));
    m_btnClear->setProperty("class", QStringLiteral("btnSecondary"));
    extraLay->addWidget(m_btnDetails);
    extraLay->addWidget(m_btnClear);
    formLay->insertLayout(formLay->indexOf(ui->metierLayout) + 1, extraLay);

    // Add PDF + Stats shortcuts directly in headerBar
    m_btnStats = new QPushButton(QStringLiteral("Statistiques"));
    m_btnStats->setProperty("class", QStringLiteral("btnSecondary"));
    m_btnPdf = new QPushButton(QStringLiteral("Exporter PDF"));
    m_btnPdf->setProperty("class", QStringLiteral("btnPrimary"));
    ui->headerLayout->addWidget(m_btnStats);
    ui->headerLayout->addWidget(m_btnPdf);

    // Update header label to match authoritative DB
    ui->lblUser->setText(QStringLiteral("Base Oracle partagée (FK Personnel & Véhicule)"));

    // Configure table behavior
    ui->tableMissions->setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(m_btnDetails, &QPushButton::clicked, this, &MissionsWidget::ouvrirDetailsMission);
    connect(m_btnClear, &QPushButton::clicked, this, &MissionsWidget::viderFormulaire);
    connect(m_btnStats, &QPushButton::clicked, this, &MissionsWidget::showStatisticsDialog);
    connect(m_btnPdf, &QPushButton::clicked, this, &MissionsWidget::exportPdf);
}

void MissionsWidget::refreshResourceCombos()
{
    if (!m_comboPersonnel || !m_comboVehicule)
        return;

    const int prevPers = m_comboPersonnel->currentData().toInt();
    const int prevVeh = m_comboVehicule->currentData().toInt();

    m_comboPersonnel->clear();
    m_comboPersonnel->addItem(QStringLiteral("(Aucun)"), 0);

    m_comboVehicule->clear();
    m_comboVehicule->addItem(QStringLiteral("(Aucun)"), 0);

    const QSqlDatabase db = DatabaseManager::database();
    if (!db.isValid() || !db.isOpen())
        return;

    // Live personnel from authoritative PERSONNEL table
    QSqlQuery qp(db);
    if (qp.exec(QStringLiteral(
            "SELECT ID_PERSONNEL, NOM, PRENOM, GRADE, DISPONIBILITE "
            "FROM PERSONNEL ORDER BY ID_PERSONNEL"))) {
        while (qp.next()) {
            const int id = qp.value(0).toInt();
            const QString label = QStringLiteral("P%1 — %2 %3 (%4 | %5)")
                                      .arg(id, 3, 10, QChar('0'))
                                      .arg(qp.value(2).toString(), qp.value(1).toString(),
                                           qp.value(3).toString(), qp.value(4).toString());
            m_comboPersonnel->addItem(label, id);
        }
    }

    // Live vehicles from authoritative VEHICULE table
    QSqlQuery qv(db);
    if (qv.exec(QStringLiteral(
            "SELECT ID_VEHICULE, IMMATRICULATION, TYPE_VEHICULE, MODELE, DISPONIBILITE "
            "FROM VEHICULE ORDER BY ID_VEHICULE"))) {
        while (qv.next()) {
            const int id = qv.value(0).toInt();
            const QString label = QStringLiteral("V%1 — %2 (%3 | %4)")
                                      .arg(id, 3, 10, QChar('0'))
                                      .arg(qv.value(1).toString(), qv.value(2).toString(),
                                           qv.value(4).toString());
            m_comboVehicule->addItem(label, id);
        }
    }

    selectComboByData(m_comboPersonnel, prevPers);
    selectComboByData(m_comboVehicule, prevVeh);
}

void MissionsWidget::selectComboByData(QComboBox *combo, int value)
{
    if (!combo)
        return;
    const int idx = combo->findData(value);
    combo->setCurrentIndex(idx >= 0 ? idx : 0);
}

void MissionsWidget::refreshView()
{
    refreshResourceCombos();
    rafraichirTableau();
    mettreAJourGraphique();
}

void MissionsWidget::setTableModel(QSqlQueryModel *newModel)
{
    while (newModel->canFetchMore())
        newModel->fetchMore();
    ui->tableMissions->setModel(newModel);
    delete m_model;
    m_model = newModel;

    // Hide raw FK ID columns (10 = ID_PERSONNEL, 11 = ID_VEHICULE) from view while keeping them in model
    if (m_model->columnCount() > 11) {
        ui->tableMissions->setColumnHidden(10, true);
        ui->tableMissions->setColumnHidden(11, true);
    }
    ui->tableMissions->horizontalHeader()->setStretchLastSection(true);
    ui->tableMissions->resizeColumnsToContents();
    ui->lblNbMissions->setText(QStringLiteral("%1 mission(s) affichée(s)").arg(m_model->rowCount()));
}

void MissionsWidget::setStyleValide(QWidget *widget)
{
    widget->setStyleSheet(QStringLiteral(
        "border: 2px solid #27AE60; border-radius: 4px; padding: 5px 8px; "
        "background-color: #F0FFF0; font-size: 11px; font-family: Arial;"));
}

void MissionsWidget::setStyleInvalide(QWidget *widget)
{
    widget->setStyleSheet(QStringLiteral(
        "border: 2px solid #DC3C2D; border-radius: 4px; padding: 5px 8px; "
        "background-color: #FDE8E8; font-size: 11px; font-family: Arial;"));
}

void MissionsWidget::resetStylesFormulaire()
{
    const QString styleNormal = QStringLiteral(
        "border: 1px solid #D0D0D0; border-radius: 4px; padding: 5px 8px; "
        "background-color: #F9F9F9; font-size: 11px; font-family: Arial;");
    ui->lineId->setStyleSheet(styleNormal);
    ui->lineIntitule->setStyleSheet(styleNormal);
    ui->lineLieu->setStyleSheet(styleNormal);
    ui->textDescription->setStyleSheet(styleNormal);
}

bool MissionsWidget::validerFormulaire(bool idObligatoire)
{
    bool valide = true;
    QString erreurs;
    resetStylesFormulaire();

    const QString idText = ui->lineId->text().trimmed();
    if (idObligatoire) {
        bool ok = false;
        const int id = idText.toInt(&ok);
        if (idText.isEmpty() || !ok || id <= 0) {
            erreurs += QStringLiteral("• L'ID est obligatoire (entier positif).\n");
            setStyleInvalide(ui->lineId);
            valide = false;
        } else {
            setStyleValide(ui->lineId);
        }
    } else if (!idText.isEmpty()) {
        bool ok = false;
        const int id = idText.toInt(&ok);
        if (!ok || id <= 0) {
            erreurs += QStringLiteral("• L'ID doit être un entier positif (ou vide pour auto-génération).\n");
            setStyleInvalide(ui->lineId);
            valide = false;
        } else {
            setStyleValide(ui->lineId);
        }
    }

    const QString intitule = ui->lineIntitule->text().trimmed();
    if (intitule.length() < 3 || intitule.length() > 100) {
        erreurs += QStringLiteral("• L'intitulé doit contenir entre 3 et 100 caractères.\n");
        setStyleInvalide(ui->lineIntitule);
        valide = false;
    } else if (QRegularExpression(QStringLiteral("^[0-9]+$")).match(intitule).hasMatch()) {
        erreurs += QStringLiteral("• L'intitulé ne peut pas contenir uniquement des chiffres.\n");
        setStyleInvalide(ui->lineIntitule);
        valide = false;
    } else {
        setStyleValide(ui->lineIntitule);
    }

    const QString lieu = ui->lineLieu->text().trimmed();
    if (lieu.length() < 3 || lieu.length() > 100) {
        erreurs += QStringLiteral("• Le lieu doit contenir entre 3 et 100 caractères.\n");
        setStyleInvalide(ui->lineLieu);
        valide = false;
    } else {
        setStyleValide(ui->lineLieu);
    }

    if (ui->dateEdit->date() < QDate::currentDate().addYears(-1)) {
        erreurs += QStringLiteral("• La date ne peut pas être antérieure de plus d'un an.\n");
        valide = false;
    }

    const QString description = ui->textDescription->toPlainText().trimmed();
    if (description.length() > 500) {
        erreurs += QStringLiteral("• La description ne doit pas dépasser 500 caractères (%1/500).\n")
                       .arg(description.length());
        setStyleInvalide(ui->textDescription);
        valide = false;
    } else if (!description.isEmpty()) {
        setStyleValide(ui->textDescription);
    }

    if (!valide) {
        QMessageBox::warning(this, QStringLiteral("Erreur de saisie"),
                             QStringLiteral("Veuillez corriger les erreurs suivantes :\n\n") + erreurs);
    }
    return valide;
}

void MissionsWidget::on_btnAjouter_clicked()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour ajouter une mission."));
        return;
    }
    if (!validerFormulaire(false))
        return;

    const int idSaisi = ui->lineId->text().trimmed().isEmpty() ? 0 : ui->lineId->text().trimmed().toInt();
    Mission m(idSaisi,
              ui->lineIntitule->text().trimmed(),
              ui->comboType->currentText(),
              ui->lineLieu->text().trimmed(),
              ui->dateEdit->date(),
              ui->comboPriorite->currentText(),
              ui->comboEtat->currentText(),
              ui->textDescription->toPlainText().trimmed(),
              m_comboPersonnel->currentData().toInt(),
              m_comboVehicule->currentData().toInt());

    if (m.ajouter()) {
        QMessageBox::information(this, QStringLiteral("Succès"), QStringLiteral("Mission ajoutée avec succès !"));
        refreshView();
        viderFormulaire();
        emit missionsChanged();
        emit statusMessage(QStringLiteral("Mission ajoutée dans Oracle."), 4000);
    } else {
        QMessageBox::critical(this, QStringLiteral("Erreur ajout"),
                              QStringLiteral("Échec de l'ajout :\n") + Mission::derniereErreur());
    }
}

void MissionsWidget::on_btnModifier_clicked()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour modifier une mission."));
        return;
    }
    if (!validerFormulaire(true))
        return;

    Mission m(ui->lineId->text().toInt(),
              ui->lineIntitule->text().trimmed(),
              ui->comboType->currentText(),
              ui->lineLieu->text().trimmed(),
              ui->dateEdit->date(),
              ui->comboPriorite->currentText(),
              ui->comboEtat->currentText(),
              ui->textDescription->toPlainText().trimmed(),
              m_comboPersonnel->currentData().toInt(),
              m_comboVehicule->currentData().toInt());

    if (m.modifier()) {
        QMessageBox::information(this, QStringLiteral("Succès"), QStringLiteral("Mission modifiée avec succès !"));
        refreshView();
        resetStylesFormulaire();
        emit missionsChanged();
        emit statusMessage(QStringLiteral("Mission modifiée dans Oracle."), 4000);
    } else {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Échec de la modification :\n") + Mission::derniereErreur());
    }
}

void MissionsWidget::on_btnSupprimer_clicked()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle (Paramètres) pour supprimer une mission."));
        return;
    }
    const QString idText = ui->lineId->text().trimmed();
    bool ok = false;
    const int id = idText.toInt(&ok);
    if (idText.isEmpty() || !ok || id <= 0) {
        QMessageBox::warning(this, QStringLiteral("Sélection requise"),
                             QStringLiteral("Sélectionnez une mission à supprimer."));
        return;
    }

    if (QMessageBox::question(this, QStringLiteral("Confirmation"),
            QStringLiteral("Êtes-vous sûr de vouloir supprimer la mission #%1 ?").arg(id),
            QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
        return;

    Mission m;
    if (m.supprimer(id)) {
        refreshView();
        viderFormulaire();
        emit missionsChanged();
        emit statusMessage(QStringLiteral("Mission supprimée."), 4000);
    } else {
        QMessageBox::critical(this, QStringLiteral("Erreur"),
                              QStringLiteral("Échec de la suppression :\n") + Mission::derniereErreur());
    }
}

void MissionsWidget::on_tableMissions_clicked(const QModelIndex &index)
{
    if (!index.isValid() || !m_model)
        return;

    const int row = index.row();
    ui->lineId->setText(m_model->data(m_model->index(row, 0)).toString());
    ui->lineIntitule->setText(m_model->data(m_model->index(row, 1)).toString());

    const QString type = m_model->data(m_model->index(row, 2)).toString();
    const int typeIdx = ui->comboType->findText(type, Qt::MatchFixedString);
    if (typeIdx >= 0)
        ui->comboType->setCurrentIndex(typeIdx);

    ui->lineLieu->setText(m_model->data(m_model->index(row, 3)).toString());
    ui->dateEdit->setDate(QDate::fromString(m_model->data(m_model->index(row, 4)).toString(), QStringLiteral("yyyy-MM-dd")));

    const int priIdx = ui->comboPriorite->findText(m_model->data(m_model->index(row, 5)).toString(), Qt::MatchFixedString);
    if (priIdx >= 0)
        ui->comboPriorite->setCurrentIndex(priIdx);

    const int etatIdx = ui->comboEtat->findText(m_model->data(m_model->index(row, 6)).toString(), Qt::MatchFixedString);
    if (etatIdx >= 0)
        ui->comboEtat->setCurrentIndex(etatIdx);

    ui->textDescription->setPlainText(m_model->data(m_model->index(row, 7)).toString());

    if (m_model->columnCount() > 11) {
        const int idPers = m_model->data(m_model->index(row, 10)).isNull() ? 0 : m_model->data(m_model->index(row, 10)).toInt();
        const int idVeh = m_model->data(m_model->index(row, 11)).isNull() ? 0 : m_model->data(m_model->index(row, 11)).toInt();
        selectComboByData(m_comboPersonnel, idPers);
        selectComboByData(m_comboVehicule, idVeh);
    }
}

void MissionsWidget::on_tableMissions_doubleClicked(const QModelIndex &index)
{
    on_tableMissions_clicked(index);
    ouvrirDetailsMission();
}

void MissionsWidget::on_lineRecherche_textChanged(const QString &text)
{
    Mission m;
    setTableModel(text.trimmed().isEmpty() ? m.afficher() : m.rechercher(text));
}

void MissionsWidget::on_comboTri_currentIndexChanged(int index)
{
    Mission m;
    setTableModel(m.trier(index));
}

void MissionsWidget::on_btnPriorisation_clicked()
{
    Mission m;
    setTableModel(m.priorisation());
    const int hauteActive = m.compterParPriorite(QStringLiteral("Haute"));
    ui->lblAlerte->setText(hauteActive > 0
        ? QStringLiteral("%1 mission(s) haute priorité !").arg(hauteActive)
        : QStringLiteral("Missions classées par urgence"));
}

void MissionsWidget::on_btnAffectation_clicked()
{
    const QString idText = ui->lineId->text().trimmed();
    if (idText.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Sélection requise"),
                             QStringLiteral("Veuillez sélectionner une mission."));
        return;
    }
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle pour proposer une affectation réelle."));
        return;
    }

    const int idMission = idText.toInt();
    Mission m;
    QMessageBox::information(this, QStringLiteral("Proposition d'affectation"), m.proposerAffectation(idMission));
}

void MissionsWidget::ouvrirDetailsMission()
{
    const int id = ui->lineId->text().trimmed().toInt();
    if (id <= 0) {
        QMessageBox::information(this, QStringLiteral("Détails mission"),
                                 QStringLiteral("Sélectionnez d'abord une mission dans le tableau."));
        return;
    }
    Mission m;
    if (!Mission::trouver(id, m)) {
        QMessageBox::warning(this, QStringLiteral("Détails mission"),
                             QStringLiteral("Impossible de lire cette mission depuis Oracle."));
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Détails de la mission #%1").arg(m.getId()));
    dlg.setMinimumWidth(460);

    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(20, 16, 20, 16);
    lay->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("M%1 — %2").arg(m.getId(), 3, 10, QChar('0')).arg(m.getIntitule()));
    title->setProperty("class", QStringLiteral("cardTitle"));
    lay->addWidget(title);

    QString info = QStringLiteral(
        "<b>Type :</b> %1<br>"
        "<b>Lieu :</b> %2<br>"
        "<b>Date :</b> %3<br>"
        "<b>Priorité :</b> %4<br>"
        "<b>État :</b> %5<br>"
        "<b>Description :</b> %6<br><br>")
        .arg(m.getTypeIntervention().toHtmlEscaped(),
             m.getLieu().toHtmlEscaped(),
             m.getDate().isValid() ? m.getDate().toString(QStringLiteral("dd/MM/yyyy")) : QStringLiteral("—"),
             m.getPriorite().toHtmlEscaped(),
             m.getEtat().toHtmlEscaped(),
             m.getDescription().toHtmlEscaped());

    QSqlQueryModel *pMod = m.getPersonnelAffecte(id);
    if (pMod->rowCount() > 0) {
        info += QStringLiteral("<b>Responsable affecté :</b> %1 %2 (%3, %4)<br>")
                    .arg(pMod->data(pMod->index(0, 2)).toString().toHtmlEscaped(),
                         pMod->data(pMod->index(0, 1)).toString().toHtmlEscaped(),
                         pMod->data(pMod->index(0, 3)).toString().toHtmlEscaped(),
                         pMod->data(pMod->index(0, 5)).toString().toHtmlEscaped());
    } else {
        info += QStringLiteral("<b>Responsable affecté :</b> Aucun<br>");
    }
    delete pMod;

    QSqlQueryModel *vMod = m.getVehiculesAffectes(id);
    if (vMod->rowCount() > 0) {
        info += QStringLiteral("<b>Véhicule affecté :</b> %1 — %2 %3 (%4)")
                    .arg(vMod->data(vMod->index(0, 1)).toString().toHtmlEscaped(),
                         vMod->data(vMod->index(0, 2)).toString().toHtmlEscaped(),
                         vMod->data(vMod->index(0, 3)).toString().toHtmlEscaped(),
                         vMod->data(vMod->index(0, 4)).toString().toHtmlEscaped());
    } else {
        info += QStringLiteral("<b>Véhicule affecté :</b> Aucun");
    }
    delete vMod;

    QLabel *body = new QLabel(info);
    body->setWordWrap(true);
    body->setTextFormat(Qt::RichText);
    body->setStyleSheet(QStringLiteral("background:#FFFFFF; border:1px solid #E3E6EA; border-radius:8px; padding:12px;"));
    lay->addWidget(body);

    QHBoxLayout *btns = new QHBoxLayout();
    QPushButton *btnDesPers = new QPushButton(QStringLiteral("Retirer personnel"));
    btnDesPers->setProperty("class", QStringLiteral("btnSecondary"));
    btnDesPers->setEnabled(m.getIdPersonnel() > 0);
    QPushButton *btnDesVeh = new QPushButton(QStringLiteral("Retirer véhicule"));
    btnDesVeh->setProperty("class", QStringLiteral("btnSecondary"));
    btnDesVeh->setEnabled(m.getIdVehicule() > 0);
    QPushButton *btnClose = new QPushButton(QStringLiteral("Fermer"));
    btnClose->setProperty("class", QStringLiteral("btnPrimary"));

    btns->addWidget(btnDesPers);
    btns->addWidget(btnDesVeh);
    btns->addStretch();
    btns->addWidget(btnClose);
    lay->addLayout(btns);

    connect(btnDesPers, &QPushButton::clicked, &dlg, [&]() {
        if (m.desaffecterPersonnel(id)) {
            refreshView();
            emit missionsChanged();
            dlg.accept();
        }
    });
    connect(btnDesVeh, &QPushButton::clicked, &dlg, [&]() {
        if (m.desaffecterVehicule(id)) {
            refreshView();
            emit missionsChanged();
            dlg.accept();
        }
    });
    connect(btnClose, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void MissionsWidget::exportPdf()
{
    if (!DatabaseManager::isConnected()) {
        QMessageBox::warning(this, QStringLiteral("Oracle déconnecté"),
                             QStringLiteral("Connectez-vous à Oracle pour exporter les missions."));
        return;
    }
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString fileName = QFileDialog::getSaveFileName(this, QStringLiteral("Exporter en PDF"),
                                                    dossier + QStringLiteral("/missions_export.pdf"),
                                                    QStringLiteral("PDF (*.pdf)"));
    if (fileName.isEmpty())
        return;
    if (!fileName.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive))
        fileName += QStringLiteral(".pdf");

    QPrinter printer(QPrinter::PrinterResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);

    QString html = QStringLiteral("<h2 style='color:#1F4E79;'>Smart Fire Station — Liste des Missions</h2>")
                   + QStringLiteral("<p>Date d'export : ")
                   + QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))
                   + QStringLiteral("</p><table border='1' cellpadding='5' cellspacing='0' style='border-collapse:collapse; width:100%;'>")
                   + QStringLiteral("<tr style='background-color:#1F4E79; color:white;'>"
                                    "<th>ID</th><th>Intitulé</th><th>Type</th><th>Lieu</th>"
                                    "<th>Date</th><th>Priorité</th><th>État</th><th>Responsable</th><th>Véhicule</th></tr>");

    QSqlQuery query(DatabaseManager::database());
    query.exec(QStringLiteral(
        "SELECT m.ID_MISSION, m.INTITULE, m.TYPE_INTERVENTION, m.LIEU, "
        "TO_CHAR(m.DATE_MISSION, 'YYYY-MM-DD'), m.PRIORITE, m.ETAT, "
        "NVL(p.PRENOM || ' ' || p.NOM, '—'), NVL(v.IMMATRICULATION, '—') "
        "FROM MISSION m "
        "LEFT JOIN PERSONNEL p ON p.ID_PERSONNEL = m.ID_PERSONNEL "
        "LEFT JOIN VEHICULE  v ON v.ID_VEHICULE  = m.ID_VEHICULE "
        "ORDER BY m.ID_MISSION"));
    while (query.next()) {
        const QString rowColor = (query.value(5).toString() == QStringLiteral("Haute"))
                                     ? QStringLiteral(" style='background-color:#FDE8E8;'")
                                     : QString();
        html += QStringLiteral("<tr") + rowColor + QStringLiteral(">");
        for (int i = 0; i < 9; ++i)
            html += QStringLiteral("<td>") + query.value(i).toString().toHtmlEscaped() + QStringLiteral("</td>");
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table>");

    QTextDocument doc;
    doc.setHtml(html);
    doc.print(&printer);

    emit statusMessage(QStringLiteral("PDF missions exporté : ") + fileName, 6000);
    if (QMessageBox::question(this, QStringLiteral("Export PDF"),
                              QStringLiteral("Le PDF a été créé.\nVoulez-vous l'ouvrir maintenant ?"))
        == QMessageBox::Yes)
        QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
}

void MissionsWidget::showStatisticsDialog()
{
    Mission m;
    QString stats = QStringLiteral("Statistiques des Missions\n"
                                   "===========================\n\n");
    stats += QStringLiteral("Total : %1 mission(s)\n\n").arg(m.compterTotal());
    stats += QStringLiteral("Par état :\n");
    stats += QStringLiteral("   Planifiée : %1\n").arg(m.compterParEtat(QStringLiteral("Planifiee")));
    stats += QStringLiteral("   En cours  : %1\n").arg(m.compterParEtat(QStringLiteral("En cours")));
    stats += QStringLiteral("   Terminée  : %1\n").arg(m.compterParEtat(QStringLiteral("Terminee")));
    stats += QStringLiteral("   Annulée   : %1\n\n").arg(m.compterParEtat(QStringLiteral("Annulee")));
    stats += QStringLiteral("Par priorité :\n");
    stats += QStringLiteral("   Haute  : %1\n").arg(m.compterParPriorite(QStringLiteral("Haute")));
    stats += QStringLiteral("   Moyenne: %1\n").arg(m.compterParPriorite(QStringLiteral("Moyenne")));
    stats += QStringLiteral("   Basse  : %1\n\n").arg(m.compterParPriorite(QStringLiteral("Basse")));
    stats += QStringLiteral("Par type d'intervention :\n");

    const QSqlDatabase db = DatabaseManager::database();
    if (db.isValid() && db.isOpen()) {
        QSqlQuery qType(db);
        qType.exec(QStringLiteral("SELECT TYPE_INTERVENTION, COUNT(*) FROM MISSION GROUP BY TYPE_INTERVENTION"));
        while (qType.next())
            stats += QStringLiteral("   %1 : %2\n").arg(qType.value(0).toString()).arg(qType.value(1).toInt());
    }
    QMessageBox::information(this, QStringLiteral("Statistiques des Missions"), stats);
}

void MissionsWidget::mettreAJourGraphique()
{
    const QList<QColor> couleurs = {
        QColor(QStringLiteral("#1F4E79")), QColor(QStringLiteral("#DC3C2D")),
        QColor(QStringLiteral("#2A6090")), QColor(QStringLiteral("#E8A317")),
        QColor(QStringLiteral("#27AE60")), QColor(QStringLiteral("#8E44AD")),
        QColor(QStringLiteral("#16A085"))
    };

    QPieSeries *series = new QPieSeries();
    series->setHoleSize(0.42);

    int total = 0;
    QList<QPair<QString, int>> donnees;

    const QSqlDatabase db = DatabaseManager::database();
    if (db.isValid() && db.isOpen()) {
        QSqlQuery query(db);
        query.exec(QStringLiteral("SELECT TYPE_INTERVENTION, COUNT(*) AS NB FROM MISSION GROUP BY TYPE_INTERVENTION ORDER BY NB DESC"));
        while (query.next()) {
            const QString type = query.value(0).toString();
            const int nb = query.value(1).toInt();
            total += nb;
            donnees.append(qMakePair(type, nb));
        }
    }

    if (total == 0) {
        QPieSlice *sliceVide = series->append(QStringLiteral("Aucune mission"), 1);
        sliceVide->setColor(QColor(QStringLiteral("#E0E0E0")));
        sliceVide->setLabelVisible(false);
        ui->lblLegende->setText(QStringLiteral("<i style='color:#999;'>Aucune mission enregistrée.</i>"));
    } else {
        for (int i = 0; i < donnees.size(); ++i) {
            QPieSlice *slice = series->append(donnees[i].first, donnees[i].second);
            slice->setColor(couleurs[i % couleurs.size()]);
            slice->setBorderColor(QColor(QStringLiteral("#FFFFFF")));
            slice->setBorderWidth(2);
            slice->setLabelVisible(false);
        }
        QString legendeHtml;
        for (int i = 0; i < donnees.size(); ++i) {
            const int pct = total > 0 ? qRound(donnees[i].second * 100.0 / total) : 0;
            const QString color = couleurs[i % couleurs.size()].name();
            legendeHtml += QStringLiteral(
                "<span style='background-color:%1; color:%1; font-size:13px;'>&#9632;</span> "
                "<span style='font-size:10px; color:#333;'>%2 %3 (%4%)</span><br/>")
                .arg(color, donnees[i].first.toHtmlEscaped())
                .arg(donnees[i].second).arg(pct);
        }
        ui->lblLegende->setText(legendeHtml);
    }

    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(QString());
    chart->legend()->hide();
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setBackgroundRoundness(0);

    QLayout *lay = ui->chartPlaceholder->layout();
    while (QLayoutItem *child = lay->takeAt(0)) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }

    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    m_chartView->setMinimumHeight(170);

    QWidget *container = new QWidget();
    container->setStyleSheet(QStringLiteral("background: transparent;"));
    QVBoxLayout *vl = new QVBoxLayout(container);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->addWidget(m_chartView);

    QLabel *lblTotal = new QLabel(container);
    lblTotal->setText(QStringLiteral(
        "<div style='text-align:center; color:#1F4E79; font-size:16px; font-weight:bold;'>%1</div>"
        "<div style='text-align:center; color:#666; font-size:9px;'>TOTAL</div>").arg(total));
    lblTotal->setAlignment(Qt::AlignCenter);
    lblTotal->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    lblTotal->setAttribute(Qt::WA_TransparentForMouseEvents);
    lblTotal->setGeometry(70, 55, 80, 50);

    lay->addWidget(container);

    connect(chart, &QChart::plotAreaChanged, lblTotal, [lblTotal](const QRectF &plotArea) {
        const QPointF center = plotArea.center();
        lblTotal->setGeometry(static_cast<int>(center.x()) - 40, static_cast<int>(center.y()) - 25, 80, 50);
    });
}

void MissionsWidget::rafraichirTableau()
{
    Mission m;
    setTableModel(m.afficher());
    ui->lblAlerte->clear();
}

void MissionsWidget::viderFormulaire()
{
    ui->lineId->clear();
    ui->lineIntitule->clear();
    ui->comboType->setCurrentIndex(0);
    ui->lineLieu->clear();
    ui->dateEdit->setDate(QDate::currentDate());
    ui->comboPriorite->setCurrentIndex(1);
    ui->comboEtat->setCurrentIndex(0);
    ui->textDescription->clear();
    if (m_comboPersonnel)
        m_comboPersonnel->setCurrentIndex(0);
    if (m_comboVehicule)
        m_comboVehicule->setCurrentIndex(0);
    resetStylesFormulaire();
    ui->tableMissions->clearSelection();
}
