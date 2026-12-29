#ifndef MISSIONSWIDGET_H
#define MISSIONSWIDGET_H

// =====================================================================
//  SMART FIRE STATION - MissionsWidget
//  Extracted from original Missions MainWindow + formulaire/mainwindow.ui.
//  Enhanced with live Oracle Personnel & Vehicle FK assignment combos
//  and Mission Details dialog.
// =====================================================================

#include "mission.h"

#include <QSqlQueryModel>
#include <QWidget>
#include <QtCharts/QChartView>

class QComboBox;
class QPushButton;

QT_BEGIN_NAMESPACE
namespace Ui {
class MissionsForm;
}
QT_END_NAMESPACE

class MissionsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MissionsWidget(QWidget *parent = nullptr);
    ~MissionsWidget() override;

    void refreshView();
    void refreshResourceCombos();
    void showStatisticsDialog();
    void exportPdf();

signals:
    void statusMessage(const QString &message, int timeoutMs = 5000);
    void missionsChanged();

private slots:
    void on_btnAjouter_clicked();
    void on_btnModifier_clicked();
    void on_btnSupprimer_clicked();
    void on_lineRecherche_textChanged(const QString &text);
    void on_comboTri_currentIndexChanged(int index);
    void on_tableMissions_clicked(const QModelIndex &index);
    void on_tableMissions_doubleClicked(const QModelIndex &index);
    void on_btnPriorisation_clicked();
    void on_btnAffectation_clicked();
    void ouvrirDetailsMission();
    void viderFormulaire();

private:
    void setupAssignmentControls();
    void setTableModel(QSqlQueryModel *newModel);
    void rafraichirTableau();
    void mettreAJourGraphique();
    void selectComboByData(QComboBox *combo, int value);

    bool validerFormulaire(bool idObligatoire = false);
    void setStyleValide(QWidget *widget);
    void setStyleInvalide(QWidget *widget);
    void resetStylesFormulaire();

    Ui::MissionsForm *ui;
    Mission m_mission;
    QSqlQueryModel *m_model = nullptr;
    QChartView *m_chartView = nullptr;

    QComboBox *m_comboPersonnel = nullptr;
    QComboBox *m_comboVehicule = nullptr;
    QPushButton *m_btnDetails = nullptr;
    QPushButton *m_btnPdf = nullptr;
    QPushButton *m_btnStats = nullptr;
    QPushButton *m_btnClear = nullptr;
};

#endif // MISSIONSWIDGET_H
