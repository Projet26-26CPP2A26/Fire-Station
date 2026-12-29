#pragma once

#include <QString>

inline QString normaliserUidRfid(const QString &brut)
{
    QString uid = brut.trimmed().toUpper();
    uid.remove(' ');
    uid.remove(':');
    uid.remove('-');

    if (uid.size() < 8 || uid.size() > 20 || uid.size() % 2 != 0)
        return QString();

    bool octetNonNul = false;
    for (int i = 0; i < uid.size(); ++i) {
        const QChar c = uid.at(i);
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')))
            return QString();
        if (c != '0')
            octetNonNul = true;
    }
    return octetNonNul ? uid : QString();
}
