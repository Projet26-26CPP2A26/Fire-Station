#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>
#include <QWidget>

struct DatabaseConfig
{
    QString host = QStringLiteral("localhost");
    int port = 1521;
    QString service = QStringLiteral("XE");
    QString username = QStringLiteral("FS_APP");
    QString password;           // NEVER persisted to disk
    QString sharedSchema;       // Optional owner schema (ALTER SESSION SET CURRENT_SCHEMA)
    QString odbcDsn;            // Optional explicit Windows ODBC DSN (overrides host/port/service if set)
    QString odbcDriver = QStringLiteral("Oracle in XE");
};

class DatabaseManager
{
public:
    static QString connectionName();
    static DatabaseConfig loadConfig();
    static void saveConfigWithoutPassword(const DatabaseConfig &cfg);

    static bool connectInteractive(QWidget *parent, bool allowOfflineContinue = true);
    static bool connectWithConfig(const DatabaseConfig &cfg, QString *errorOut = nullptr);
    static bool testConnection(const DatabaseConfig &cfg, QString *errorOut = nullptr);

    static bool isConnected();
    static QSqlDatabase database();
    static QString lastError();
    static QString connectionSummary();
    static DatabaseConfig currentConfig();
    static void close();

    static bool schemaHasTable(const QString &tableName, QString *errorOut = nullptr);
    static bool validateAuthoritativeSchema(QStringList &missingTables);

private:
    static QString buildOdbcConnectionString(const DatabaseConfig &cfg);
    static bool isValidSchemaIdentifier(const QString &schema);

    static QSqlDatabase s_db;
    static bool s_connected;
    static QString s_lastError;
    static DatabaseConfig s_currentConfig;
};

#endif // DATABASEMANAGER_H
