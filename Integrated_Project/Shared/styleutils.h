#ifndef STYLEUTILS_H
#define STYLEUTILS_H

#include <QDateTime>
#include <QFileInfo>
#include <QList>
#include <QPdfWriter>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QTextDocument>
#include <QWidget>

namespace SmartFireUtils {

inline void repolish(QWidget *fenetre)
{
    if (!fenetre)
        return;
    const QList<QWidget *> widgets = fenetre->findChildren<QWidget *>();
    for (QWidget *w : widgets) {
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
    fenetre->style()->unpolish(fenetre);
    fenetre->style()->polish(fenetre);
}

inline QString sansAccents(const QString &texte)
{
    const QString decompose = texte.normalized(QString::NormalizationForm_D);
    QString resultat;
    resultat.reserve(decompose.size());
    for (int i = 0; i < decompose.size(); ++i) {
        if (decompose.at(i).category() != QChar::Mark_NonSpacing)
            resultat += decompose.at(i);
    }
    return resultat.trimmed().toLower();
}

inline bool creerPdfTableau(const QString &chemin, const QString &titre,
                            const QStringList &entetes, const QList<QStringList> &lignes)
{
    QString html = QStringLiteral("<h2 style='color:#1F4E79;'>Smart Fire Station Management</h2>");
    html += QStringLiteral("<h3>") + titre.toHtmlEscaped() + QStringLiteral("</h3>");
    html += QStringLiteral("<p>Exporté le ")
            + QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy HH:mm"))
            + QStringLiteral("</p>");
    html += QStringLiteral("<table border='1' cellspacing='0' cellpadding='5' width='100%'><tr>");
    for (const QString &h : entetes)
        html += QStringLiteral("<th bgcolor='#1F4E79' style='color:white;'>")
                + h.toHtmlEscaped() + QStringLiteral("</th>");
    html += QStringLiteral("</tr>");
    for (const QStringList &row : lignes) {
        html += QStringLiteral("<tr>");
        for (const QString &cell : row)
            html += QStringLiteral("<td>") + cell.toHtmlEscaped() + QStringLiteral("</td>");
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table>");

    QPdfWriter writer(chemin);
    QTextDocument document;
    document.setHtml(html);
    document.print(&writer);

    return QFileInfo(chemin).size() > 0;
}

} // namespace SmartFireUtils

#endif // STYLEUTILS_H
