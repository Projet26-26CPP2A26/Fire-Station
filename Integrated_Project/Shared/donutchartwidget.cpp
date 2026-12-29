#include "donutchartwidget.h"

#include <QFont>
#include <QPainter>
#include <QPaintEvent>
#include <QRectF>

VehiculeDonutWidget::VehiculeDonutWidget(const QString &centerLabel, QWidget *parent)
    : QWidget(parent), m_centerLabel(centerLabel)
{
    setMinimumHeight(150);
    setMaximumHeight(165);
    setMinimumWidth(0);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
}

void VehiculeDonutWidget::setData(const QStringList &labels, const QList<int> &values)
{
    m_labels = labels;
    m_values = values;
    const int rowH = 22;
    const int neededH = qMax(155, m_labels.size() * rowH + 20);
    setMinimumHeight(neededH);
    setMaximumHeight(qMax(165, neededH + 10));
    update();
}

void VehiculeDonutWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(rect(), Qt::white);

    const QColor colors[] = {
        QColor(QStringLiteral("#2F6FB3")), QColor(QStringLiteral("#E83B3B")),
        QColor(QStringLiteral("#36A269")), QColor(QStringLiteral("#E67E22")),
        QColor(QStringLiteral("#8055D6")), QColor(QStringLiteral("#0891B2")),
        QColor(QStringLiteral("#64748B")), QColor(QStringLiteral("#DB2777"))
    };

    int total = 0;
    for (int v : m_values)
        total += qMax(0, v);

    const int d = qMin(116, qMax(88, height() - 28));
    const int px = 4;
    const int py = (height() - d) / 2;
    QRectF pie(px, py, d, d);

    if (total > 0) {
        int start = 90 * 16;
        for (int i = 0; i < m_values.size(); ++i) {
            const int val = qMax(0, m_values[i]);
            if (!val)
                continue;
            const int span = -qRound(360.0 * 16 * val / total);
            p.setPen(QPen(Qt::white, 1.5));
            p.setBrush(colors[i % 8]);
            p.drawPie(pie, start, span);
            start += span;
        }
        const int hole = d / 3;
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(pie.adjusted(hole, hole, -hole, -hole));
        QFont f = p.font();
        f.setBold(true);
        f.setPointSize(16);
        p.setFont(f);
        p.setPen(QColor(QStringLiteral("#1F2937")));
        p.drawText(QRectF(pie.x(), pie.y() + d / 2 - 17, d, 23),
                   Qt::AlignCenter, QString::number(total));
        f.setBold(false);
        f.setPointSize(8);
        p.setFont(f);
        p.setPen(QColor(QStringLiteral("#64748B")));
        p.drawText(QRectF(pie.x(), pie.y() + d / 2 + 5, d, 16),
                   Qt::AlignCenter, QStringLiteral("Total"));
    } else {
        p.setPen(QPen(QColor(QStringLiteral("#E5E7EB")), 15));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(pie.adjusted(8, 8, -8, -8));
        p.setPen(QColor(QStringLiteral("#64748B")));
        p.drawText(pie, Qt::AlignCenter, QStringLiteral("Aucune donnée"));
    }

    QFont f = p.font();
    f.setPointSize(9);
    p.setFont(f);
    const int nRows = qMin(m_labels.size(), m_values.size());
    const int rh = nRows > 0 ? qMin(23, qMax(19, (height() - 16) / nRows)) : 23;
    const int totalLegendH = nRows * rh;
    const int startY = qMax(8, (height() - totalLegendH) / 2);
    const int lx = px + d + 10;
    const int labelX = lx + 14;
    const int percentX = width() - 40;
    const int countX = percentX - 28;
    const int labelWidth = qMax(48, countX - labelX - 4);
    for (int i = 0; i < nRows; ++i) {
        const int y = startY + i * rh;
        p.setPen(Qt::NoPen);
        p.setBrush(colors[i % 8]);
        p.drawEllipse(QRectF(lx, y + (rh - 8) / 2.0, 8, 8));
        p.setPen(QColor(QStringLiteral("#334155")));
        const int value = qMax(0, m_values[i]);
        const double pct = total ? 100.0 * value / total : 0.0;
        p.drawText(QRectF(labelX, y, labelWidth, rh), Qt::AlignLeft | Qt::AlignVCenter, m_labels[i]);
        p.drawText(QRectF(countX, y, 24, rh), Qt::AlignRight | Qt::AlignVCenter, QString::number(value));
        p.setPen(QColor(QStringLiteral("#64748B")));
        p.drawText(QRectF(percentX, y, 38, rh), Qt::AlignRight | Qt::AlignVCenter,
                   QStringLiteral("%1 %").arg(qRound(pct)));
    }
}
