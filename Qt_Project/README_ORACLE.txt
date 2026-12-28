SMART FIRE STATION — Qt + Oracle integration (Module Véhicules)
================================================

This project uses Qt SQL with the QODBC driver (Oracle ODBC driver "Oracle in XE").

1. Prepare the database (Oracle SQL Developer, F5 = Run Script)
   - Fresh database: run database.sql with the Oracle user that will own the
     tables. It creates PERSONNEL, VEHICULE, MISSION, MISSION_PERSONNEL,
     MISSION_VEHICULE, sequences, ID triggers, and sample rows.
   - Existing database (5 tables already created from the old schema): run
     mise_a_jour_personnel.sql ONCE instead. It adds the new Personnel columns
     (mot_de_passe, question_secrete, reponse_secrete) and constraints.
     Do NOT run both.
   - RFID: run rfid_migration.sql with the owner of VEHICULE (FS_APP here).
     It only creates RFID_VEHICULE and does not modify existing vehicle data.
     The script is not executed automatically by Qt.

2. Open the Qt project
   - Open Vehicules.pro in Qt Creator (CMakeLists.txt is also provided).
   - Select your Qt kit (e.g. Desktop Qt 6.12.0 MinGW 64-bit).
   - The kit must include the Qt SerialPort add-on for Arduino communication.
   - Run qmake / Configure Project, then build and run.

3. First launch
   - The application asks for Oracle host, port, SID/service, username, password.
   - Defaults are localhost, 1521, and XE. Change them to match your Oracle setup.
   - The password is entered at runtime and is not saved in the project.
   - If the connection is cancelled or fails, the app opens with demo data.
     Changes made in demo mode are not saved to Oracle.

4. QODBC prerequisites
   - Qt SQL module and the QODBC driver plugin (included with Qt).
   - Oracle ODBC driver "Oracle in XE" installed (Oracle Instant Client + ODBC
     package), same architecture as your Qt kit (64-bit).
   - If the connection fails, read the error message, verify the service name
     and that the Oracle listener is running.

5. RFID vehicle workflow
   - Upload Arduino_RFID/Arduino_RFID.ino to the Uno and use 9600 bauds.
   - In Gestion des vehicules, click "RFID / associer", select the Arduino COM
     port, connect, then associate each physical card with an Oracle vehicle.
   - A known card toggles Disponible <-> En mission using Oracle's current
     VEHICULE.DISPONIBILITE value. Maintenance and unsupported statuses are
     never changed. An unknown card displays CARTE INCONNUE.
   - Full architecture, migration, tests and hardware checklist: README_RFID.md.
   - For automated tests without opening a COM port, launch with --no-serial.

Database mapping notes
----------------------
- Oracle numeric IDs are shown as V001/V002... in the UI.
- UI labels are mapped to schema values: Citerne <-> Camion-citerne and
  Bon <-> Operationnel.
- The BEFORE INSERT triggers fill the IDs automatically (do not remove them:
  the Qt INSERT statements do not provide id_vehicule).
- Personnel test accounts (module Personnel): ahmed@station.tn / sami@station.tn,
  password Admin123, secret answer "tunis" (stored as SHA-256 hashes).

Shared database (Personnel module by Fares) — added 2026-12-07
--------------------------------------------------------------
- Run Database_Shared/shared_db_vehicules_migration.sql MANUALLY, once, as the OWNER of the shared
  tables (PERSONNEL / VEHICULE / MISSION). It is additive and re-runnable: it creates
  only RFID_VEHICULE, MISSION_VEHICULE and MISSION_PERSONNEL when missing.
  It replaces rfid_migration.sql, whose PL/SQL block does not compile. Do NOT run
  database.sql or mise_a_jour_personnel.sql on the shared database.
- Connection: a new prompt "Schéma partagé" appears after the password. Leave it empty
  if you own the tables; otherwise enter the owner's schema name (the app runs
  ALTER SESSION SET CURRENT_SCHEMA). The owner must grant you access first
  (Fares' oracle_shared_permissions.sql + section 4 of the migration above).
  Only the schema name is remembered; username and password never are.

NOTE: all SQL scripts now live in ../Database_Shared (see README_DATABASE.md there).
Qt_Project/database.sql is the same file as Fares' database.sql: never run it on a populated shared database.
