#include <QtTest>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include "rfidmanager.h"
#include "rfidprotocol.h"
#include "rfidservice.h"

class TestRfid : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void uidValidation_data();
    void uidValidation();
    void parserFragmentedMessages();
    void parserInvalidUidAndDeviceError();
    void parserBufferOverflow();
    void unknownCardDoesNotChangeStatus();
    void disponibleAndMissionToggleUsingOracleStatus();
    void maintenanceStatusIsNotChanged();
    void rawOracleStatusIsUsedForCompareAndSwap();
    void updateFailureRollsBack();
    void compareAndSwapConflictDoesNotChangeStatus();
    void associationIsUniqueAndCanBeReplaced();
    void missingMigrationTableIsReported();

private:
    QSqlDatabase m_db;
};

void TestRfid::initTestCase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE", "rfid-tests");
    m_db.setDatabaseName(":memory:");
    QVERIFY(m_db.open());

    QSqlQuery creation(m_db);
    QVERIFY2(creation.exec("CREATE TABLE IF NOT EXISTS vehicule ("
                           "id_vehicule INTEGER PRIMARY KEY, "
                           "immatriculation TEXT NOT NULL UNIQUE, "
                           "disponibilite TEXT NOT NULL)"), creation.lastError().text().toUtf8().constData());
    QVERIFY2(creation.exec("CREATE TABLE IF NOT EXISTS rfid_vehicule ("
                           "rfid_uid TEXT PRIMARY KEY, "
                           "id_vehicule INTEGER NOT NULL UNIQUE "
                           "REFERENCES vehicule(id_vehicule) ON DELETE CASCADE)"),
             creation.lastError().text().toUtf8().constData());
}

void TestRfid::cleanupTestCase()
{
    m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase("rfid-tests");
}

void TestRfid::init()
{
    QSqlQuery reset(m_db);
    QVERIFY(reset.exec("DROP TRIGGER IF EXISTS rfid_test_fail"));
    QVERIFY(reset.exec("DROP TRIGGER IF EXISTS rfid_test_conflict"));
    QVERIFY(reset.exec("DELETE FROM rfid_vehicule"));
    QVERIFY(reset.exec("DELETE FROM vehicule"));

    QVERIFY(reset.prepare("INSERT INTO vehicule (id_vehicule, immatriculation, disponibilite) "
                          "VALUES (:id, :immat, :dispo)"));
    const QStringList immatriculations{"100 TUN 1000", "200 TUN 2000", "300 TUN 3000",
                                       "400 TUN 4000", "500 TUN 5000"};
    const QStringList statuts{"Disponible", "En mission", "En maintenance",
                              "Indisponible", "Disponible"};
    for (int i = 0; i < statuts.size(); ++i) {
        reset.bindValue(":id", i + 1);
        reset.bindValue(":immat", immatriculations.at(i));
        reset.bindValue(":dispo", statuts.at(i));
        QVERIFY2(reset.exec(), reset.lastError().text().toUtf8().constData());
    }

    const QStringList uids{"04A1B2C3", "04D4E5F6", "04070809", "04111213", "04151617"};
    for (int i = 0; i < uids.size(); ++i) {
        QSqlQuery association(m_db);
        association.prepare("INSERT INTO rfid_vehicule (rfid_uid, id_vehicule) VALUES (:uid, :id)");
        association.bindValue(":uid", uids.at(i));
        association.bindValue(":id", i + 1);
        QVERIFY2(association.exec(), association.lastError().text().toUtf8().constData());
    }
}

void TestRfid::uidValidation_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    QTest::newRow("canonical") << "04A1B2C3" << "04A1B2C3";
    QTest::newRow("lowercase") << "04a1b2c3" << "04A1B2C3";
    QTest::newRow("colons") << "04:a1:b2:c3" << "04A1B2C3";
    QTest::newRow("hyphens") << "04-A1-B2-C3" << "04A1B2C3";
    QTest::newRow("spaces") << " 04 A1 B2 C3 " << "04A1B2C3";
    QTest::newRow("seven-bytes") << "04A1B2C3D4E5F6" << "04A1B2C3D4E5F6";
    QTest::newRow("ten-bytes") << "00112233445566778899" << "00112233445566778899";
    QTest::newRow("empty") << "" << "";
    QTest::newRow("too-short") << "1234" << "";
    QTest::newRow("odd-length") << "04A1B2C" << "";
    QTest::newRow("not-hex") << "04A1B2ZZ" << "";
    QTest::newRow("all-zero") << "00000000" << "";
    QTest::newRow("too-long") << "0011223344556677889900" << "";
}

void TestRfid::uidValidation()
{
    QFETCH(QString, input);
    QFETCH(QString, expected);
    QCOMPARE(normaliserUidRfid(input), expected);
}

void TestRfid::parserFragmentedMessages()
{
    RfidLineParser parser;
    QList<RfidLineMessage> messages;
    messages.append(parser.feed("UI"));
    messages.append(parser.feed("D:04A1"));
    messages.append(parser.feed("B2C3\r\nDBG:test\nREADY:ok\n"));

    QCOMPARE(messages.size(), 3);
    QCOMPARE(messages.at(0).type, RfidLineMessage::Uid);
    QCOMPARE(messages.at(0).text, QString("04A1B2C3"));
    QCOMPARE(messages.at(1).type, RfidLineMessage::Debug);
    QCOMPARE(messages.at(2).type, RfidLineMessage::Ready);
}

void TestRfid::parserInvalidUidAndDeviceError()
{
    RfidLineParser parser;
    const QList<RfidLineMessage> messages = parser.feed(
        "UID:00000000\nUID:123\nERR:READ_FAILED\n");

    QCOMPARE(messages.size(), 3);
    QCOMPARE(messages.at(0).type, RfidLineMessage::InvalidUid);
    QCOMPARE(messages.at(1).type, RfidLineMessage::InvalidUid);
    QCOMPARE(messages.at(2).type, RfidLineMessage::DeviceError);
    QCOMPARE(messages.at(2).text, QString("Arduino : READ_FAILED"));
}

void TestRfid::parserBufferOverflow()
{
    RfidLineParser parser;
    const QList<RfidLineMessage> overflow = parser.feed(QByteArray(5000, 'A'));
    QCOMPARE(overflow.size(), 1);
    QCOMPARE(overflow.first().type, RfidLineMessage::DeviceError);

    const QList<RfidLineMessage> recovered = parser.feed("UID:04A1B2C3\n");
    QCOMPARE(recovered.size(), 1);
    QCOMPARE(recovered.first().type, RfidLineMessage::Uid);
}

void TestRfid::unknownCardDoesNotChangeStatus()
{
    const RfidToggleResult result = RfidService::toggle(m_db, "04DEADBE");
    QCOMPARE(result.outcome, RfidToggleResult::UnknownCard);

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT COUNT(*) FROM vehicule WHERE disponibilite <> CASE id_vehicule "
                       "WHEN 1 THEN 'Disponible' WHEN 2 THEN 'En mission' "
                       "WHEN 3 THEN 'En maintenance' WHEN 4 THEN 'Indisponible' "
                       "ELSE 'Disponible' END"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 0);
}

void TestRfid::disponibleAndMissionToggleUsingOracleStatus()
{
    RfidToggleResult result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::Updated);
    QCOMPARE(result.oldStatus, QString("Disponible"));
    QCOMPARE(result.newStatus, QString("En mission"));

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT disponibilite FROM vehicule WHERE id_vehicule=1"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("En mission"));

    result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::Updated);
    QCOMPARE(result.oldStatus, QString("En mission"));
    QCOMPARE(result.newStatus, QString("Disponible"));
}

void TestRfid::maintenanceStatusIsNotChanged()
{
    const RfidToggleResult result = RfidService::toggle(m_db, "04070809");
    QCOMPARE(result.outcome, RfidToggleResult::UnsupportedStatus);

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT disponibilite FROM vehicule WHERE id_vehicule=3"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("En maintenance"));
}

void TestRfid::rawOracleStatusIsUsedForCompareAndSwap()
{
    QSqlQuery update(m_db);
    QVERIFY(update.exec("UPDATE vehicule SET disponibilite='EN_MISSION' WHERE id_vehicule=1"));
    const RfidToggleResult result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::Updated);
    QCOMPARE(result.newStatus, QString("Disponible"));
}

void TestRfid::updateFailureRollsBack()
{
    QSqlQuery trigger(m_db);
    QVERIFY2(trigger.exec("CREATE TRIGGER rfid_test_fail BEFORE UPDATE OF disponibilite ON vehicule "
                          "WHEN NEW.disponibilite='En mission' "
                          "BEGIN SELECT RAISE(ABORT, 'forced failure'); END;"),
             trigger.lastError().text().toUtf8().constData());

    const RfidToggleResult result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::DatabaseError);

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT disponibilite FROM vehicule WHERE id_vehicule=1"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("Disponible"));
}

void TestRfid::compareAndSwapConflictDoesNotChangeStatus()
{
    QSqlQuery trigger(m_db);
    QVERIFY2(trigger.exec("CREATE TRIGGER rfid_test_conflict BEFORE UPDATE OF disponibilite ON vehicule "
                          "WHEN NEW.id_vehicule=1 AND NEW.disponibilite='En mission' "
                          "BEGIN SELECT RAISE(IGNORE); END;"),
             trigger.lastError().text().toUtf8().constData());

    const RfidToggleResult result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::ConcurrentChange);

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT disponibilite FROM vehicule WHERE id_vehicule=1"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("Disponible"));
}

void TestRfid::associationIsUniqueAndCanBeReplaced()
{
    RfidAssociationResult result = RfidService::associate(m_db, "04A1B2C3", 1);
    QCOMPARE(result.outcome, RfidAssociationResult::AlreadyAssociated);

    result = RfidService::associate(m_db, "04AABBCC", 1);
    QCOMPARE(result.outcome, RfidAssociationResult::Reassociated);
    QVERIFY(!RfidService::lookup(m_db, "04A1B2C3").found);
    QCOMPARE(RfidService::lookup(m_db, "04AABBCC").id, 1);

    result = RfidService::associate(m_db, "04AABBCC", 2);
    QCOMPARE(result.outcome, RfidAssociationResult::DatabaseError);

    result = RfidService::associate(m_db, "04DDEEFF", 1);
    QCOMPARE(result.outcome, RfidAssociationResult::Reassociated);
    QVERIFY(!RfidService::lookup(m_db, "04AABBCC").found);

    QSqlQuery duplicate(m_db);
    QVERIFY(!duplicate.exec("INSERT INTO rfid_vehicule (rfid_uid, id_vehicule) "
                            "VALUES ('04DDEEFF', 2)"));
    QVERIFY(!duplicate.exec("INSERT INTO rfid_vehicule (rfid_uid, id_vehicule) "
                            "VALUES ('04EEFF00', 1)"));

    result = RfidService::associate(m_db, "04DDEEFF", 999);
    QCOMPARE(result.outcome, RfidAssociationResult::VehicleNotFound);
}

void TestRfid::missingMigrationTableIsReported()
{
    QSqlQuery drop(m_db);
    QVERIFY(drop.exec("DROP TABLE rfid_vehicule"));
    const RfidToggleResult result = RfidService::toggle(m_db, "04A1B2C3");
    QCOMPARE(result.outcome, RfidToggleResult::DatabaseError);
    QVERIFY(!result.error.isEmpty());

    QSqlQuery query(m_db);
    QVERIFY(query.exec("SELECT disponibilite FROM vehicule WHERE id_vehicule=1"));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toString(), QString("Disponible"));
}

QTEST_GUILESS_MAIN(TestRfid)

#include "tst_rfid.moc"
