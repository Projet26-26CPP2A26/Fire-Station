#include "databasemanager.h"

#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

QSqlDatabase DatabaseManager::s_db;
bool DatabaseManager::s_connected = false;
QString DatabaseManager::s_lastError;
DatabaseConfig DatabaseManager::s_currentConfig;

QString DatabaseManager::connectionName()
{
    return QStringLiteral("SmartFireStationOracle");
}

bool DatabaseManager::isValidSchemaIdentifier(const QString &schema)
{
    if (schema.isEmpty())
        return true;
    static const QRegularExpression re(QStringLiteral("^[A-Za-z][A-Za-z0-9_$#]{0,29}$"));
    return re.match(schema).hasMatch();
}

QString DatabaseManager::buildOdbcConnectionString(const DatabaseConfig &cfg)
{
    if (!cfg.odbcDsn.trimmed().isEmpty())
        return cfg.odbcDsn.trimmed();

    QString driver = cfg.odbcDriver.trimmed();
    if (driver.isEmpty())
        driver = QStringLiteral("Oracle in XE");

    return QStringLiteral("DRIVER={%1};DBQ=//%2:%3/%4;")
        .arg(driver, cfg.host.trimmed(), QString::number(cfg.port), cfg.service.trimmed());
}

DatabaseConfig DatabaseManager::loadConfig()
{
    DatabaseConfig cfg;

    // 1) Optional local database_config.ini beside the executable (never stores password)
    const QString localIni = QCoreApplication::applicationDirPath() + QStringLiteral("/database_config.ini");
    if (QFile::exists(localIni)) {
        QSettings ini(localIni, QSettings::IniFormat);
        ini.beginGroup(QStringLiteral("Oracle"));
        cfg.host = ini.value(QStringLiteral("host"), cfg.host).toString();
        cfg.port = ini.value(QStringLiteral("port"), cfg.port).toInt();
        cfg.service = ini.value(QStringLiteral("service"), cfg.service).toString();
        cfg.username = ini.value(QStringLiteral("username"), cfg.username).toString();
        cfg.sharedSchema = ini.value(QStringLiteral("sharedSchema"), cfg.sharedSchema).toString();
        cfg.odbcDsn = ini.value(QStringLiteral("odbcDsn"), cfg.odbcDsn).toString();
        cfg.odbcDriver = ini.value(QStringLiteral("odbcDriver"), cfg.odbcDriver).toString();
        ini.endGroup();
    }

    // 2) User scope settings override (password is never read or written)
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("SmartFireStation"), QStringLiteral("OracleConfig"));
    cfg.host = settings.value(QStringLiteral("host"), cfg.host).toString();
    cfg.port = settings.value(QStringLiteral("port"), cfg.port).toInt();
    cfg.service = settings.value(QStringLiteral("service"), cfg.service).toString();
    cfg.username = settings.value(QStringLiteral("username"), cfg.username).toString();
    cfg.sharedSchema = settings.value(QStringLiteral("sharedSchema"), cfg.sharedSchema).toString();
    cfg.odbcDsn = settings.value(QStringLiteral("odbcDsn"), cfg.odbcDsn).toString();
    cfg.odbcDriver = settings.value(QStringLiteral("odbcDriver"), cfg.odbcDriver).toString();

    if (cfg.host.trimmed().isEmpty())
        cfg.host = QStringLiteral("localhost");
    if (cfg.port <= 0 || cfg.port > 65535)
        cfg.port = 1521;
    if (cfg.service.trimmed().isEmpty())
        cfg.service = QStringLiteral("XE");
    if (cfg.username.trimmed().isEmpty())
        cfg.username = QStringLiteral("FS_APP");
    if (cfg.odbcDriver.trimmed().isEmpty())
        cfg.odbcDriver = QStringLiteral("Oracle in XE");

    return cfg;
}

void DatabaseManager::saveConfigWithoutPassword(const DatabaseConfig &cfg)
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                       QStringLiteral("SmartFireStation"), QStringLiteral("OracleConfig"));
    settings.setValue(QStringLiteral("host"), cfg.host.trimmed());
    settings.setValue(QStringLiteral("port"), cfg.port);
    settings.setValue(QStringLiteral("service"), cfg.service.trimmed());
    settings.setValue(QStringLiteral("username"), cfg.username.trimmed());
    settings.setValue(QStringLiteral("sharedSchema"), cfg.sharedSchema.trimmed());
    settings.setValue(QStringLiteral("odbcDsn"), cfg.odbcDsn.trimmed());
    settings.setValue(QStringLiteral("odbcDriver"), cfg.odbcDriver.trimmed());
    // Intentionally NEVER save cfg.password
    settings.sync();
}

bool DatabaseManager::testConnection(const DatabaseConfig &cfg, QString *errorOut)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QODBC"))) {
        if (errorOut)
            *errorOut = QStringLiteral("Le pilote Qt QODBC n'est pas disponible.");
        return false;
    }

    const QString schema = cfg.sharedSchema.trimmed();
    if (!isValidSchemaIdentifier(schema)) {
        if (errorOut)
            *errorOut = QStringLiteral("Nom de schéma invalide (lettres, chiffres, _, $, # ; max 30 caractères).");
        return false;
    }

    const QString testName = QStringLiteral("SmartFireStationOracleTest");
    bool ok = false;
    QString err;
    {
        if (QSqlDatabase::contains(testName))
            QSqlDatabase::removeDatabase(testName);

        QSqlDatabase testDb = QSqlDatabase::addDatabase(QStringLiteral("QODBC"), testName);
        testDb.setDatabaseName(buildOdbcConnectionString(cfg));
        testDb.setUserName(cfg.username.trimmed());
        testDb.setPassword(cfg.password);

        if (!testDb.open()) {
            err = testDb.lastError().text();
        } else {
            ok = true;
            if (!schema.isEmpty()) {
                QSqlQuery q(testDb);
                if (!q.exec(QStringLiteral("ALTER SESSION SET CURRENT_SCHEMA = ") + schema.toUpper())) {
                    ok = false;
                    err = QStringLiteral("Connexion réussie mais schéma inaccessible : ") + q.lastError().text();
                }
            }
            testDb.close();
        }
    }
    QSqlDatabase::removeDatabase(testName);
    if (errorOut)
        *errorOut = err;
    return ok;
}

bool DatabaseManager::connectWithConfig(const DatabaseConfig &cfg, QString *errorOut)
{
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QODBC"))) {
        s_lastError = QStringLiteral("Le pilote Qt QODBC n'est pas disponible.");
        if (errorOut)
            *errorOut = s_lastError;
        return false;
    }

    const QString schema = cfg.sharedSchema.trimmed();
    if (!isValidSchemaIdentifier(schema)) {
        s_lastError = QStringLiteral("Nom de schéma invalide.");
        if (errorOut)
            *errorOut = s_lastError;
        return false;
    }

    close();

    const QString connName = connectionName();
    if (QSqlDatabase::contains(connName))
        QSqlDatabase::removeDatabase(connName);

    s_db = QSqlDatabase::addDatabase(QStringLiteral("QODBC"), connName);
    s_db.setDatabaseName(buildOdbcConnectionString(cfg));
    s_db.setUserName(cfg.username.trimmed());
    s_db.setPassword(cfg.password);

    if (!s_db.open()) {
        s_lastError = s_db.lastError().text();
        s_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(connName);
        s_connected = false;
        if (errorOut)
            *errorOut = s_lastError;
        return false;
    }

    if (!schema.isEmpty()) {
        QSqlQuery q(s_db);
        if (!q.exec(QStringLiteral("ALTER SESSION SET CURRENT_SCHEMA = ") + schema.toUpper())) {
            s_lastError = QStringLiteral("Schéma partagé « %1 » inaccessible : %2")
                              .arg(schema, q.lastError().text());
            s_db.close();
            s_db = QSqlDatabase();
            QSqlDatabase::removeDatabase(connName);
            s_connected = false;
            if (errorOut)
                *errorOut = s_lastError;
            return false;
        }
    }

    s_currentConfig = cfg;
    s_currentConfig.password.clear(); // Do not keep password in memory after opening
    s_connected = true;
    s_lastError.clear();
    saveConfigWithoutPassword(s_currentConfig);
    return true;
}

bool DatabaseManager::connectInteractive(QWidget *parent, bool allowOfflineContinue)
{
    DatabaseConfig cfg = loadConfig();

    QDialog dlg(parent);
    dlg.setWindowTitle(QStringLiteral("Configuration Oracle — Smart Fire Station"));
    dlg.setMinimumWidth(460);

    QVBoxLayout *mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(22, 18, 22, 18);
    mainLay->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("Connexion à la base Oracle"));
    title->setProperty("class", QStringLiteral("cardTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral(
        "Le mot de passe n'est jamais enregistré sur disque ni écrit dans le code source."));
    subtitle->setProperty("class", QStringLiteral("pageSubtitle"));
    subtitle->setWordWrap(true);
    mainLay->addWidget(title);
    mainLay->addWidget(subtitle);

    QFormLayout *form = new QFormLayout();
    form->setSpacing(8);

    QLineEdit *editHost = new QLineEdit(cfg.host);
    editHost->setPlaceholderText(QStringLiteral("ex. localhost"));

    QSpinBox *spinPort = new QSpinBox();
    spinPort->setRange(1, 65535);
    spinPort->setValue(cfg.port);

    QLineEdit *editService = new QLineEdit(cfg.service);
    editService->setPlaceholderText(QStringLiteral("ex. XE ou XEPDB1"));

    QLineEdit *editUser = new QLineEdit(cfg.username);
    editUser->setPlaceholderText(QStringLiteral("FS_APP"));

    QLineEdit *editPass = new QLineEdit();
    editPass->setEchoMode(QLineEdit::Password);
    editPass->setPlaceholderText(QStringLiteral("Mot de passe Oracle (non mémorisé)"));

    QLineEdit *editSchema = new QLineEdit(cfg.sharedSchema);
    editSchema->setPlaceholderText(QStringLiteral("Optionnel (laisser vide si propriétaire)"));

    QLineEdit *editDsn = new QLineEdit(cfg.odbcDsn);
    editDsn->setPlaceholderText(QStringLiteral("Optionnel (ex. Source_Projet2A)"));

    QLineEdit *editDriver = new QLineEdit(cfg.odbcDriver);
    editDriver->setPlaceholderText(QStringLiteral("Oracle in XE"));

    form->addRow(QStringLiteral("Hôte :"), editHost);
    form->addRow(QStringLiteral("Port :"), spinPort);
    form->addRow(QStringLiteral("Service / SID :"), editService);
    form->addRow(QStringLiteral("Utilisateur :"), editUser);
    form->addRow(QStringLiteral("Mot de passe :"), editPass);
    form->addRow(QStringLiteral("Schéma partagé :"), editSchema);
    form->addRow(QStringLiteral("DSN ODBC (optionnel) :"), editDsn);
    form->addRow(QStringLiteral("Pilote ODBC :"), editDriver);
    mainLay->addLayout(form);

    QLabel *lblStatus = new QLabel();
    lblStatus->setWordWrap(true);
    lblStatus->setMinimumHeight(24);
    mainLay->addWidget(lblStatus);

    QHBoxLayout *btnRow = new QHBoxLayout();
    QPushButton *btnTest = new QPushButton(QStringLiteral("Tester"));
    btnTest->setProperty("class", QStringLiteral("btnSecondary"));
    QPushButton *btnConnect = new QPushButton(QStringLiteral("Connecter"));
    btnConnect->setProperty("class", QStringLiteral("btnPrimary"));
    btnConnect->setDefault(true);
    QPushButton *btnCancel = new QPushButton(
        allowOfflineContinue ? QStringLiteral("Mode hors ligne") : QStringLiteral("Annuler"));
    btnCancel->setProperty("class", QStringLiteral("btnSecondary"));

    btnRow->addWidget(btnTest);
    btnRow->addStretch();
    btnRow->addWidget(btnCancel);
    btnRow->addWidget(btnConnect);
    mainLay->addLayout(btnRow);

    auto readForm = [&]() -> DatabaseConfig {
        DatabaseConfig c;
        c.host = editHost->text().trimmed().isEmpty() ? QStringLiteral("localhost") : editHost->text().trimmed();
        c.port = spinPort->value();
        c.service = editService->text().trimmed().isEmpty() ? QStringLiteral("XE") : editService->text().trimmed();
        c.username = editUser->text().trimmed();
        c.password = editPass->text();
        c.sharedSchema = editSchema->text().trimmed();
        c.odbcDsn = editDsn->text().trimmed();
        c.odbcDriver = editDriver->text().trimmed().isEmpty() ? QStringLiteral("Oracle in XE") : editDriver->text().trimmed();
        return c;
    };

    QObject::connect(btnTest, &QPushButton::clicked, &dlg, [&]() {
        const DatabaseConfig c = readForm();
        if (c.username.isEmpty()) {
            lblStatus->setStyleSheet(QStringLiteral("color:#C00000; font-weight:bold;"));
            lblStatus->setText(QStringLiteral("Veuillez saisir le nom d'utilisateur Oracle."));
            return;
        }
        QString err;
        if (testConnection(c, &err)) {
            lblStatus->setStyleSheet(QStringLiteral("color:#2E7D32; font-weight:bold;"));
            lblStatus->setText(QStringLiteral("✔ Test de connexion Oracle réussi !"));
        } else {
            lblStatus->setStyleSheet(QStringLiteral("color:#C00000;"));
            lblStatus->setText(QStringLiteral("✘ Échec : ") + err);
        }
    });

    QObject::connect(btnConnect, &QPushButton::clicked, &dlg, [&]() {
        const DatabaseConfig c = readForm();
        if (c.username.isEmpty()) {
            lblStatus->setStyleSheet(QStringLiteral("color:#C00000; font-weight:bold;"));
            lblStatus->setText(QStringLiteral("Veuillez saisir le nom d'utilisateur Oracle."));
            return;
        }
        QString err;
        if (connectWithConfig(c, &err)) {
            dlg.accept();
        } else {
            lblStatus->setStyleSheet(QStringLiteral("color:#C00000;"));
            lblStatus->setText(QStringLiteral("✘ Connexion impossible : ") + err);
        }
    });

    QObject::connect(btnCancel, &QPushButton::clicked, &dlg, &QDialog::reject);

    editPass->setFocus();
    return dlg.exec() == QDialog::Accepted;
}

bool DatabaseManager::isConnected()
{
    return s_connected && s_db.isValid() && s_db.isOpen();
}

QSqlDatabase DatabaseManager::database()
{
    return s_db;
}

QString DatabaseManager::lastError()
{
    return s_lastError;
}

DatabaseConfig DatabaseManager::currentConfig()
{
    return s_currentConfig;
}

QString DatabaseManager::connectionSummary()
{
    if (!isConnected())
        return QStringLiteral("Oracle déconnecté (hors ligne)");
    if (!s_currentConfig.odbcDsn.isEmpty())
        return QStringLiteral("Connecté — DSN : %1 (Utilisateur : %2)")
            .arg(s_currentConfig.odbcDsn, s_currentConfig.username);
    QString summary = QStringLiteral("Connecté — %1@%2:%3/%4")
                          .arg(s_currentConfig.username,
                               s_currentConfig.host,
                               QString::number(s_currentConfig.port),
                               s_currentConfig.service);
    if (!s_currentConfig.sharedSchema.isEmpty())
        summary += QStringLiteral(" [schéma : %1]").arg(s_currentConfig.sharedSchema.toUpper());
    return summary;
}

void DatabaseManager::close()
{
    if (s_db.isValid() && s_db.isOpen())
        s_db.close();
    s_connected = false;
}

bool DatabaseManager::schemaHasTable(const QString &tableName, QString *errorOut)
{
    if (!isConnected()) {
        if (errorOut)
            *errorOut = QStringLiteral("Base de données Oracle déconnectée.");
        return false;
    }

    QSqlQuery q(s_db);
    // Works for both own schema and ALTER SESSION SET CURRENT_SCHEMA / granted tables
    q.prepare(QStringLiteral("SELECT 1 FROM %1 WHERE ROWNUM = 1").arg(tableName.toUpper()));
    if (!q.exec()) {
        if (errorOut)
            *errorOut = q.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::validateAuthoritativeSchema(QStringList &missingTables)
{
    missingTables.clear();
    if (!isConnected())
        return false;

    const QStringList required = {
        QStringLiteral("PERSONNEL"),
        QStringLiteral("VEHICULE"),
        QStringLiteral("MISSION")
    };
    for (const QString &tbl : required) {
        if (!schemaHasTable(tbl))
            missingTables.append(tbl);
    }
    return missingTables.isEmpty();
}
