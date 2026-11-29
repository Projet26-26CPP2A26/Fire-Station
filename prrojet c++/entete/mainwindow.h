#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlDatabase>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QChart>
#include <QtCharts/QPieSlice>
#include "mission.h"
#include "connection.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Navigation
    void on_btnDashboard_clicked();
    void on_btnMissions_clicked();

    // CRUD Missions
    void on_btnAjouter_clicked();
    void on_btnModifier_clicked();
    void on_btnSupprimer_clicked();

    // Recherche et tri
    void on_lineRecherche_textChanged(const QString &text);
    void on_comboTri_currentIndexChanged(int index);

    // Selection dans le tableau
    void on_tableMissions_clicked(const QModelIndex &index);

    // Metiers innovants
    void on_btnPriorisation_clicked();
    void on_btnAffectation_clicked();

    // Export
    void on_btnExportPDF_clicked();

    // Statistiques
    void on_btnStatistiques_clicked();

private:
    Ui::MainWindow *ui;
    Mission m_mission;
    QChartView *m_chartView;
    void rafraichirTableau();
    void viderFormulaire();
    void mettreAJourGraphique();

    // Controle de saisie
    bool validerFormulaire(bool idObligatoire = false);
    void setStyleValide(QWidget *widget);
    void setStyleInvalide(QWidget *widget);
    void resetStylesFormulaire();
};

#endif // MAINWINDOW_H
