#include "databasemanager.h"
#include "personnel.h"
#include "smartfirestationwindow.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("SmartFireStation"));
    app.setOrganizationName(QStringLiteral("Team 2A"));
    app.setWindowIcon(QIcon(QStringLiteral(":/images/icon.png")));

    // Unified Fusion style + shared stylesheet
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QFile styleFile(QStringLiteral(":/style/style.qss"));
    if (styleFile.open(QFile::ReadOnly | QFile::Text))
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    // 1) Central Oracle DB connection (never hardcoded password; allows offline continuation)
    const bool dbConnected = DatabaseManager::connectInteractive(nullptr, true);

    SmartFireStationWindow window;

    // 2) Authenticate against real Oracle PERSONNEL table when connected
    if (dbConnected) {
        Personnel authUser;
        if (!PersonnelWidget::execLoginDialog(nullptr, authUser))
            return 0;
        window.setAuthenticatedUser(authUser);
    } else {
        window.setOfflineMode(true);
    }

    window.show();
    return app.exec();
}
