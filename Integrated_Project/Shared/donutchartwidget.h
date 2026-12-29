#ifndef DONUTCHARTWIDGET_H
#define DONUTCHARTWIDGET_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

// Donut chart widget used by the Vehicles module (renamed from Vehicles' PieChartWidget
// to avoid class collision with Personnel's PersonnelPieChartWidget).
class VehiculeDonutWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VehiculeDonutWidget(const QString &centerLabel, QWidget *parent = nullptr);
    void setData(const QStringList &labels, const QList<int> &values);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_centerLabel;
    QStringList m_labels;
    QList<int> m_values;
};

#endif // DONUTCHARTWIDGET_H
