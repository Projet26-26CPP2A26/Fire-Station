#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QMessageBox>
#include <QDebug>
#include <QFileDialog>
#include <QPrinter>
#include <QPainter>
#include <QTextDocument>
#include <QLabel>
#include <QVBoxLayout>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QChart>
#include <QtCharts/QPieSlice>
#include <QRegularExpression>
#include <QIntValidator>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_chartView(nullptr)
{
    ui->setupUi(this);
    ui->dateEdit->setDate(QDate::currentDate());

    // Creer le graphique dans le placeholder
    mettreAJourGraphique();
    rafraichirTableau();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// --- Navigation ---
void MainWindow::on_btnDashboard_clicked()
{
    QMessageBox::information(this, "Navigation", "Page Dashboard (a implementer).");
}

void MainWindow::on_btnMissions_clicked()
{
    rafraichirTableau();
    mettreAJourGraphique();
}

// --- Controle de saisie : styles visuels ---
void MainWindow::setStyleValide(QWidget *widget)
{
    widget->setStyleSheet(
        "border: 2px solid #27AE60; border-radius: 4px; padding: 6px 10px; "
        "background-color: #F0FFF0; font-size: 12px; font-family: Arial;"
    );
}

void MainWindow::setStyleInvalide(QWidget *widget)
{
    widget->setStyleSheet(
        "border: 2px solid #DC3C2D; border-radius: 4px; padding: 6px 10px; "
        "background-color: #FDE8E8; font-size: 12px; font-family: Arial;"
    );
}

void MainWindow::resetStylesFormulaire()
{
    QString styleNormal =
        "border: 1px solid #D0D0D0; border-radius: 4px; padding: 6px 10px; "
        "background-color: #F9F9F9; font-size: 12px; font-family: Arial;";
    ui->lineId->setStyleSheet(styleNormal);
    ui->lineIntitule->setStyleSheet(styleNormal);
    ui->lineLieu->setStyleSheet(styleNormal);
    ui->textDescription->setStyleSheet(styleNormal);
}

// --- Controle de saisie : validation globale ---
bool MainWindow::validerFormulaire(bool idObligatoire)
{
    bool valide = true;
    QString erreurs;
    resetStylesFormulaire();

    // --- Controle ID ---
    QString idText = ui->lineId->text().trimmed();
    if (idObligatoire) {
        // Pour modifier/supprimer : ID obligatoire
        if (idText.isEmpty()) {
            erreurs += "• L'ID est obligatoire pour cette operation.\n";
            setStyleInvalide(ui->lineId);
            valide = false;
        } else {
            bool ok;
            int id = idText.toInt(&ok);
            if (!ok || id <= 0) {
                erreurs += "• L'ID doit etre un nombre entier positif.\n";
                setStyleInvalide(ui->lineId);
                valide = false;
            } else {
                setStyleValide(ui->lineId);
            }
        }
    } else {
        // Pour ajouter : ID optionnel, mais s'il est saisi il doit etre valide
        if (!idText.isEmpty()) {
            bool ok;
            int id = idText.toInt(&ok);
            if (!ok || id <= 0) {
                erreurs += "• L'ID doit etre un nombre entier positif (ou laissez vide pour auto-generation).\n";
                setStyleInvalide(ui->lineId);
                valide = false;
            } else {
                setStyleValide(ui->lineId);
            }
        }
    }

    // --- Controle Intitule ---
    QString intitule = ui->lineIntitule->text().trimmed();
    if (intitule.isEmpty()) {
        erreurs += "• L'intitule de la mission est obligatoire.\n";
        setStyleInvalide(ui->lineIntitule);
        valide = false;
    } else if (intitule.length() < 3) {
        erreurs += "• L'intitule doit contenir au moins 3 caracteres.\n";
        setStyleInvalide(ui->lineIntitule);
        valide = false;
    } else if (intitule.length() > 200) {
        erreurs += "• L'intitule ne doit pas depasser 200 caracteres.\n";
        setStyleInvalide(ui->lineIntitule);
        valide = false;
    } else {
        // Verifier qu'il ne contient pas uniquement des chiffres
        QRegularExpression reChiffresSeuls("^[0-9]+$");
        if (reChiffresSeuls.match(intitule).hasMatch()) {
            erreurs += "• L'intitule ne peut pas etre compose uniquement de chiffres.\n";
            setStyleInvalide(ui->lineIntitule);
            valide = false;
        } else {
            setStyleValide(ui->lineIntitule);
        }
    }

    // --- Controle Lieu ---
    QString lieu = ui->lineLieu->text().trimmed();
    if (lieu.isEmpty()) {
        erreurs += "• Le lieu de la mission est obligatoire.\n";
        setStyleInvalide(ui->lineLieu);
        valide = false;
    } else if (lieu.length() < 3) {
        erreurs += "• Le lieu doit contenir au moins 3 caracteres.\n";
        setStyleInvalide(ui->lineLieu);
        valide = false;
    } else if (lieu.length() > 200) {
        erreurs += "• Le lieu ne doit pas depasser 200 caracteres.\n";
        setStyleInvalide(ui->lineLieu);
        valide = false;
    } else {
        setStyleValide(ui->lineLieu);
    }

    // --- Controle Date ---
    QDate dateMission = ui->dateEdit->date();
    QDate aujourdhui = QDate::currentDate();
    // La date ne doit pas etre trop ancienne (plus de 1 an)
    if (dateMission < aujourdhui.addYears(-1)) {
        erreurs += "• La date de mission ne peut pas etre anterieure de plus d'un an.\n";
        valide = false;
    }

    // --- Controle Description ---
    QString description = ui->textDescription->toPlainText().trimmed();
    if (description.length() > 500) {
        erreurs += "• La description ne doit pas depasser 500 caracteres (" +
                   QString::number(description.length()) + "/500).\n";
        setStyleInvalide(ui->textDescription);
        valide = false;
    } else if (!description.isEmpty()) {
        setStyleValide(ui->textDescription);
    }

    // --- Affichage des erreurs ---
    if (!valide) {
        QMessageBox::warning(this, "Erreur de saisie",
            "Veuillez corriger les erreurs suivantes :\n\n" + erreurs);
    }

    return valide;
}

// --- CRUD : Ajouter ---
void MainWindow::on_btnAjouter_clicked()
{
    // Controle de saisie complet
    if (!validerFormulaire(false)) {
        return;
    }

    // ID: si l'utilisateur l'a saisi => on l'utilise, sinon 0 (auto par trigger)
    int idSaisi = ui->lineId->text().trimmed().isEmpty() ? 0 : ui->lineId->text().trimmed().toInt();

    Mission m(
        idSaisi,
        ui->lineIntitule->text().trimmed(),
        ui->comboType->currentText(),
        ui->lineLieu->text().trimmed(),
        ui->dateEdit->date(),
        ui->comboPriorite->currentText(),
        ui->comboEtat->currentText(),
        ui->textDescription->toPlainText().trimmed()
    );

    if (m.ajouter()) {
        QMessageBox::information(this, "Succes", "Mission ajoutee avec succes !");
        rafraichirTableau();
        mettreAJourGraphique();
        viderFormulaire();
        resetStylesFormulaire();
    } else {
        // Afficher l'erreur SQL exacte pour diagnostic
        QSqlQuery testQ;
        testQ.exec("SELECT 1 FROM MISSION WHERE ROWNUM=1");
        QString erreur = testQ.lastError().text();
        if (erreur.isEmpty()) erreur = "Verifier que la table MISSION existe dans Oracle.";
        QMessageBox::critical(this, "Erreur ajout",
            "Echec de l'ajout de la mission.\n\nErreur SQL :\n" + erreur);
    }
}

// --- CRUD : Modifier ---
void MainWindow::on_btnModifier_clicked()
{
    // Controle de saisie complet (ID obligatoire pour modifier)
    if (!validerFormulaire(true)) {
        return;
    }

    Mission m(
        ui->lineId->text().toInt(),
        ui->lineIntitule->text().trimmed(),
        ui->comboType->currentText(),
        ui->lineLieu->text().trimmed(),
        ui->dateEdit->date(),
        ui->comboPriorite->currentText(),
        ui->comboEtat->currentText(),
        ui->textDescription->toPlainText().trimmed()
    );

    if (m.modifier()) {
        QMessageBox::information(this, "Succes", "Mission modifiee avec succes !");
        rafraichirTableau();
        mettreAJourGraphique();
        resetStylesFormulaire();
    } else {
        QMessageBox::critical(this, "Erreur", "Echec de la modification.");
    }
}

// --- CRUD : Supprimer ---
void MainWindow::on_btnSupprimer_clicked()
{
    QString idText = ui->lineId->text().trimmed();
    if (idText.isEmpty()) {
        QMessageBox::warning(this, "Selection requise",
            "Veuillez selectionner une mission a supprimer.");
        return;
    }

    bool ok;
    int id = idText.toInt(&ok);
    if (!ok || id <= 0) {
        QMessageBox::warning(this, "Erreur de saisie",
            "L'ID doit etre un nombre entier positif.");
        setStyleInvalide(ui->lineId);
        return;
    }
    QMessageBox::StandardButton reply = QMessageBox::question(this,
        "Confirmation", "Etes-vous sur de vouloir supprimer la mission #" + QString::number(id) + " ?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        Mission m;
        if (m.supprimer(id)) {
            QMessageBox::information(this, "Succes", "Mission supprimee !");
            rafraichirTableau();
            mettreAJourGraphique();
            viderFormulaire();
        } else {
            QMessageBox::critical(this, "Erreur", "Echec de la suppression.");
        }
    }
}

// --- Selection dans le tableau ---
void MainWindow::on_tableMissions_clicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    int row = index.row();
    QAbstractItemModel *model = ui->tableMissions->model();

    ui->lineId->setText(model->data(model->index(row, 0)).toString());
    ui->lineIntitule->setText(model->data(model->index(row, 1)).toString());

    QString type = model->data(model->index(row, 2)).toString();
    int typeIdx = ui->comboType->findText(type);
    if (typeIdx >= 0) ui->comboType->setCurrentIndex(typeIdx);

    ui->lineLieu->setText(model->data(model->index(row, 3)).toString());

    QString dateStr = model->data(model->index(row, 4)).toString();
    ui->dateEdit->setDate(QDate::fromString(dateStr, "yyyy-MM-dd"));

    QString priorite = model->data(model->index(row, 5)).toString();
    int priIdx = ui->comboPriorite->findText(priorite);
    if (priIdx >= 0) ui->comboPriorite->setCurrentIndex(priIdx);

    QString etat = model->data(model->index(row, 6)).toString();
    int etatIdx = ui->comboEtat->findText(etat);
    if (etatIdx >= 0) ui->comboEtat->setCurrentIndex(etatIdx);

    ui->textDescription->setPlainText(model->data(model->index(row, 7)).toString());
}

// --- Recherche ---
void MainWindow::on_lineRecherche_textChanged(const QString &text)
{
    Mission m;
    QSqlQueryModel *model;
    if (text.isEmpty()) {
        model = m.afficher();
    } else {
        model = m.rechercher(text);
    }
    ui->tableMissions->setModel(model);
    ui->lblNbMissions->setText(QString::number(model->rowCount()) + " mission(s) affichee(s)");
}

// --- Tri ---
void MainWindow::on_comboTri_currentIndexChanged(int index)
{
    Mission m;
    QSqlQueryModel *model = m.trier(index);
    ui->tableMissions->setModel(model);
}

// --- Priorisation automatique ---
void MainWindow::on_btnPriorisation_clicked()
{
    Mission m;
    QSqlQueryModel *model = m.priorisation();
    ui->tableMissions->setModel(model);

    int hauteActive = m.compterParPriorite("Haute");
    if (hauteActive > 0) {
        ui->lblAlerte->setText(QString::number(hauteActive) + " mission(s) haute priorite !");
    } else {
        ui->lblAlerte->setText("Missions classees par urgence");
    }
}

// --- Proposition d'affectation ---
void MainWindow::on_btnAffectation_clicked()
{
    if (ui->lineId->text().isEmpty()) {
        QMessageBox::warning(this, "Selection requise",
            "Veuillez selectionner une mission pour la proposition d'affectation.");
        return;
    }

    Mission m;
    int idMission = ui->lineId->text().toInt();
    QString message = m.proposerAffectation(idMission);
    QMessageBox::information(this, "Proposition d'affectation", message);
}

// --- Export PDF ---
void MainWindow::on_btnExportPDF_clicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Exporter en PDF",
        "missions_export.pdf", "PDF (*.pdf)");
    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::PrinterResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);

    QTextDocument doc;
    QString html = "<h2 style='color:#1F4E79;'>Smart Fire Station - Liste des Missions</h2>";
    html += "<p>Date d'export : " + QDate::currentDate().toString("dd/MM/yyyy") + "</p>";
    html += "<table border='1' cellpadding='5' cellspacing='0' style='border-collapse:collapse; width:100%;'>";
    html += "<tr style='background-color:#1F4E79; color:white;'>"
            "<th>ID</th><th>Intitule</th><th>Type</th><th>Lieu</th>"
            "<th>Date</th><th>Priorite</th><th>Etat</th></tr>";

    QSqlQuery query("SELECT ID_MISSION, INTITULE, TYPE_INTERVENTION, LIEU, "
                    "TO_CHAR(DATE_MISSION, 'YYYY-MM-DD'), PRIORITE, ETAT FROM MISSION");
    while (query.next()) {
        QString rowColor = "";
        if (query.value(5).toString() == "Haute")
            rowColor = " style='background-color:#FDE8E8;'";

        html += "<tr" + rowColor + ">";
        for (int i = 0; i < 7; i++) {
            html += "<td>" + query.value(i).toString() + "</td>";
        }
        html += "</tr>";
    }
    html += "</table>";

    doc.setHtml(html);
    doc.print(&printer);

    QMessageBox::information(this, "Export", "Export PDF realise avec succes !");
}

// --- Statistiques (texte detaille) ---
void MainWindow::on_btnStatistiques_clicked()
{
    Mission m;
    QString stats = "Statistiques des Missions\n";
    stats += "===========================\n\n";

    stats += "Total : " + QString::number(m.compterTotal()) + " mission(s)\n\n";

    stats += "Par etat :\n";
    stats += "   Planifiee : " + QString::number(m.compterParEtat("Planifiee")) + "\n";
    stats += "   En cours  : " + QString::number(m.compterParEtat("En cours")) + "\n";
    stats += "   Terminee  : " + QString::number(m.compterParEtat("Terminee")) + "\n";
    stats += "   Annulee   : " + QString::number(m.compterParEtat("Annulee")) + "\n";

    stats += "\nPar priorite :\n";
    stats += "   Haute  : " + QString::number(m.compterParPriorite("Haute")) + "\n";
    stats += "   Moyenne: " + QString::number(m.compterParPriorite("Moyenne")) + "\n";
    stats += "   Basse  : " + QString::number(m.compterParPriorite("Basse")) + "\n";

    stats += "\nPar type d'intervention :\n";
    QSqlQuery qType("SELECT TYPE_INTERVENTION, COUNT(*) FROM MISSION GROUP BY TYPE_INTERVENTION");
    while (qType.next()) {
        stats += "   " + qType.value(0).toString() + " : " + qType.value(1).toString() + "\n";
    }

    QMessageBox::information(this, "Statistiques", stats);
}

// --- Graphique donut par type d'intervention ---
void MainWindow::mettreAJourGraphique()
{
    // Palette de couleurs theme bleu/rouge
    QList<QColor> couleurs = {
        QColor("#1F4E79"),  // Bleu fonce
        QColor("#DC3C2D"),  // Rouge
        QColor("#2A6090"),  // Bleu moyen
        QColor("#E8A317"),  // Orange
        QColor("#27AE60"),  // Vert
        QColor("#8E44AD"),  // Violet
        QColor("#16A085"),  // Turquoise
    };

    // Recuperer les donnees par TYPE_INTERVENTION
    QSqlQuery query("SELECT TYPE_INTERVENTION, COUNT(*) AS NB "
                    "FROM MISSION GROUP BY TYPE_INTERVENTION ORDER BY NB DESC");

    QPieSeries *series = new QPieSeries();
    series->setHoleSize(0.42);  // Donut

    int total = 0;
    QList<QPair<QString, int>> donnees;

    while (query.next()) {
        QString type = query.value(0).toString();
        int nb = query.value(1).toInt();
        total += nb;
        donnees.append(qMakePair(type, nb));
    }

    // Si aucune donnee
    if (total == 0) {
        QPieSlice *sliceVide = series->append("Aucune mission", 1);
        sliceVide->setColor(QColor("#E0E0E0"));
        sliceVide->setLabelVisible(false);
        ui->lblLegende->setText("<i style='color:#999;'>Aucune mission enregistree.</i>");
    } else {
        for (int i = 0; i < donnees.size(); i++) {
            QPieSlice *slice = series->append(donnees[i].first, donnees[i].second);
            slice->setColor(couleurs[i % couleurs.size()]);
            slice->setBorderColor(QColor("#FFFFFF"));
            slice->setBorderWidth(2);
            slice->setLabelVisible(false);
        }

        // Legende HTML
        QString legendeHtml;
        for (int i = 0; i < donnees.size(); i++) {
            int pct = (total > 0) ? qRound(donnees[i].second * 100.0 / total) : 0;
            QString color = couleurs[i % couleurs.size()].name();
            legendeHtml += QString(
                "<span style='background-color:%1; color:%1; font-size:14px;'>&#9632;</span> "
                "<span style='font-size:11px; color:#333;'>%2 %3 (%4%%)</span><br/>")
                .arg(color)
                .arg(donnees[i].first)
                .arg(donnees[i].second)
                .arg(pct);
        }
        ui->lblLegende->setText(legendeHtml);
    }

    // Creer le chart
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("");
    chart->legend()->hide();
    chart->setBackgroundVisible(false);
    chart->setMargins(QMargins(0, 0, 0, 0));
    chart->setBackgroundRoundness(0);

    // Texte central (total)
    // On utilise un label superpose
    // -> on ajoute un label sur le QChartView plus bas

    // Creer ou recycler le QChartView
    if (m_chartView) {
        delete m_chartView;
        m_chartView = nullptr;
    }

    m_chartView = new QChartView(chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setStyleSheet("background: transparent; border: none;");
    m_chartView->setMinimumHeight(190);

    // Ajouter dans le placeholder
    QLayout *lay = ui->chartPlaceholder->layout();
    // Supprimer les anciens widgets
    QLayoutItem *child;
    while ((child = lay->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }

    // Conteneur avec label central
    QWidget *container = new QWidget();
    container->setStyleSheet("background: transparent;");
    QVBoxLayout *vl = new QVBoxLayout(container);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->addWidget(m_chartView);

    // Label total au centre (superpose via position absolue)
    QLabel *lblTotal = new QLabel(container);
    lblTotal->setText(QString("<div style='text-align:center; color:#1F4E79; "
                              "font-size:18px; font-weight:bold; font-family:Arial;'>%1</div>"
                              "<div style='text-align:center; color:#666; "
                              "font-size:9px; font-family:Arial;'>TOTAL</div>")
                      .arg(total));
    lblTotal->setAlignment(Qt::AlignCenter);
    lblTotal->setStyleSheet("background: transparent; border: none;");
    lblTotal->setAttribute(Qt::WA_TransparentForMouseEvents);
    // Positionner au centre du donut apres affichage
    lblTotal->setGeometry(80, 60, 80, 50);

    lay->addWidget(container);

    // Repositionner le label total au centre une fois affiche
    QObject::connect(chart, &QChart::plotAreaChanged, [lblTotal](const QRectF &plotArea) {
        QPointF center = plotArea.center();
        int w = 80, h = 50;
        lblTotal->setGeometry(
            static_cast<int>(center.x()) - w/2,
            static_cast<int>(center.y()) - h/2,
            w, h
        );
    });
}

// --- Helpers ---
void MainWindow::rafraichirTableau()
{
    Mission m;
    QSqlQueryModel *model = m.afficher();
    ui->tableMissions->setModel(model);
    ui->tableMissions->horizontalHeader()->setStretchLastSection(true);
    ui->tableMissions->resizeColumnsToContents();
    ui->lblNbMissions->setText(QString::number(model->rowCount()) + " mission(s) affichee(s)");
    ui->lblAlerte->clear();
}

void MainWindow::viderFormulaire()
{
    ui->lineId->clear();
    ui->lineIntitule->clear();
    ui->comboType->setCurrentIndex(0);
    ui->lineLieu->clear();
    ui->dateEdit->setDate(QDate::currentDate());
    ui->comboPriorite->setCurrentIndex(1);
    ui->comboEtat->setCurrentIndex(0);
    ui->textDescription->clear();
    resetStylesFormulaire();
}
