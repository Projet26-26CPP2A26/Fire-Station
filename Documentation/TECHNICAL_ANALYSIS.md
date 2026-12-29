# SmartFireStation — Technical Integration Analysis (Phase 1)

**Date:** 2026-12-28  
**Role:** Senior Qt/C++ Architect, Oracle SQL Developer & Integration Engineer  
**Target Environment:** Qt 6.12.0 (MinGW 64-bit, g++ 13.1.0), C++17, Oracle 11g XE via `QODBC` (`Oracle in XE` 64-bit)

---

## 1. Environment Inspection

Verified on the local development machine:

| Component | Detected Version / Status |
|---|---|
| Qt | `6.12.0` (`C:\Qt\6.12.0\mingw_64`) |
| Compiler | `g++ 13.1.0` (`x86_64-posix-seh-rev1`, MinGW-Builds) |
| Build tool | `qmake 3.1` (`C:\Qt\6.12.0\mingw_64\bin\qmake.exe`), CMake 3.30.5, Ninja 1.12.1 |
| Required Qt modules | `Core`, `Gui`, `Widgets`, `Sql`, `SerialPort`, `Network`, `PrintSupport`, `Charts` — **ALL installed** |
| Qt SQL plugins | `qsqlodbc.dll`, `qsqloci.dll`, `qsqlite.dll`, `qsqlpsql.dll`, `qsqlibase.dll`, `qsqlmimer.dll` |
| System ODBC driver | `Oracle in XE` (64-bit) — **Installed** (`HKLM:\SOFTWARE\ODBC\ODBCINST.INI\ODBC Drivers`) |

---

## 2. Inventory of Original Archives (Preserved Untouched)

### 2.1 Personnel (`Original_Personnel/Fire-Station-personnel/`)
Three versions exist:
1. `Personnel (Fares)/` — 1,288 lines (`personnel.cpp`): basic CRUD + UI.
2. `Personnel - Metiers avances (Fares)/` — 1,502 lines (`personnel.cpp`): adds authentication, SHA-256, forgot password, role-based access rights.
3. **`Personnel - Pointage Arduino (Fares)/` (SELECTED)** — 2,044 lines (`personnel.cpp`) + `pointage.h/.cpp` (285 lines) + `Arduino_Pointage/Arduino_Pointage.ino`.
   - **Strict superset** of versions 1 and 2.
   - Already matches `database (1).sql` (`PERSONNEL` columns `role`, `code_badge`, `dernier_pointage`, `dernier_sens`; **no** separate `POINTAGE` table).
   - **Qt modules:** `core gui widgets sql serialport`, `c++17`.
   - **Features:** CRUD, live search, multi-criteria sort, SHA-256 login (5-attempt cap), secret-question password reset, 4-role RBAC matrix (`Administrateur`, `Ressources humaines`, `Chef de garde`, `Pompier`), grade pie chart, PDF export (`QPdfWriter`), Arduino 4x4 keypad attendance (`QSerialPort`, 9600 baud, `ID:<code>\n`), ENTREE/SORTIE alternation, manual scan simulator, attendance history table.
   - **Database implementation:** Singleton `Connection` hardcoding DSN/user/pass `"fares"`.

### 2.2 Vehicles (`Original_Vehicles/Fire-Station-gestion-vehicules/`)
Contains:
- **`Qt_Project/` (SELECTED)** — `Vehicules.pro` + `CMakeLists.txt` + `gsmartfirestation.h/.cpp/.ui` (2,967 lines) + `maintenancemail.h/.cpp` + `rfidprotocol.h` + `rfidmanager.h/.cpp` + `rfidservice.h/.cpp` + `rfiddialog.h/.cpp`.
- `firestation integrated/` — older pre-RFID/pre-mail base copy.
- `Arduino_RFID/` — Arduino Uno + MFRC522 RC522 sketch (`9600` baud) & README.
- `Database_Shared/` — historical SQL scripts (contains legacy `MISSION_VEHICULE`/`MISSION_PERSONNEL`/`RFID_VEHICULE` migration notes — **not** used because `database (1).sql` is authoritative).
- **Qt modules:** `core gui widgets sql network serialport`.
- **Features:** Vehicle CRUD (inline editor + table), search, bubble sort (`Etat`, `Type`), PDF export, donut chart + fleet availability KPI bars, preventive maintenance auto-retirement, SMTP email maintenance alerts (`QSslSocket`, SSL 465 / STARTTLS 587), vehicle recommendation engine (`Choix adapté à la mission`), Arduino RC522 RFID badge reader (`RfidManager`, `RfidService`, `RfidDialog`).
- **Database implementation:** Static `DatabaseManager` with interactive `QInputDialog` prompts, `QODBC`, `DRIVER={Oracle in XE};DBQ=//host:port/sid;`, optional `ALTER SESSION SET CURRENT_SCHEMA`, named connection `"SmartFireStationOracle"`.
- **Schema notes / incompatibilities:**
  - `gsmartfirestation.cpp` originally queried `MISSION_VEHICULE` (in `affecterVehiculeOracle()`) and `MISSION_PERSONNEL` (in `chargerPersonnelExemple()`). Both tables **do not exist** in `database (1).sql` and MUST be replaced with `MISSION.id_vehicule` and `MISSION.id_personnel` foreign keys.
  - `RfidService` queries optional table `RFID_VEHICULE`, which is absent from `database (1).sql`. We preserve `RfidService` intact and handle `ORA-00942` gracefully with a clear message (never crashing and never creating unauthorized tables).
  - `gsmartfirestation.h` includes a simplified mock `Personnel` class (`STANDALONE_PERSONNEL` / demo data). It must **not** overwrite Fares' full `Personnel` module.
  - Date binding in `enregistrerVehiculeInline()` uses raw `QDate`; switching to `TO_DATE(:date, 'YYYY-MM-DD')` guarantees Oracle ODBC NLS safety.

### 2.3 Missions (`Original_Missions/Fire-Station-gestion-missions/`)
Contains:
- **Root project (SELECTED)** — `smartfire.pro`, `entete/{connection.h, mainwindow.h, mission.h}`, `source/{connection.cpp, main.cpp, mainwindow.cpp, mission.cpp}` (351 lines in `mission.cpp`), `formulaire/mainwindow.ui`, `ressources.qrc`, `ressources/logo.png`.
- `prrojet c++/` — slightly older snapshot (340 lines in `mission.cpp`, lacks manual ID insert branch).
- `firestation integrated/` — duplicate copy of the older `gsmartfirestation` snapshot.
- `build/Desktop_Qt_6_12_0_MinGW_64_bit_Debug/` — confirms Qt 6.12.0 MinGW 64-bit is the team's exact kit.
- **Qt modules:** `core gui widgets sql printsupport charts`.
- **Features:** Mission CRUD (optional manual ID or Oracle trigger auto-generation), live search, multi-criteria sort, auto-prioritization (`btnPriorisation`), resource assignment proposition (`btnAffectation`), QtCharts donut chart by intervention type, PDF export (`QPrinter`), detailed statistics popup, green/red input validation feedback.
- **Database implementation:** Singleton `Connection` hardcoding `"Source_Projet2A" / "abdelmajid" / "esprit18"`.
- **Schema notes / incompatibilities:**
  - `Mission::proposerAffectation()`, `affecterPersonnel()`, `affecterVehicule()`, `desaffecterPersonnel()`, `desaffecterVehicule()`, `getPersonnelAffecte()`, `getVehiculesAffectes()` all referenced legacy tables `MISSION_PERSONNEL` and `MISSION_VEHICULE`.
  - In `database (1).sql`, `MISSION` stores **one** responsible agent (`id_personnel` FK -> `PERSONNEL`, `ON DELETE SET NULL`) and **one** assigned vehicle (`id_vehicule` FK -> `VEHICULE`, `ON DELETE SET NULL`).
  - `Mission::afficher()`, `rechercher()`, `trier()`, `priorisation()` must add `LEFT JOIN PERSONNEL` and `LEFT JOIN VEHICULE` to show live assigned names/plates.
  - `Mission::ajouter()` / `modifier()` must bind `id_personnel` and `id_vehicule` with proper SQL `NULL` support.
  - All `QSqlQuery` objects used the default unnamed connection; all must explicitly use `DatabaseManager::database()`.
  - `QSqlQueryModel` instances allocated on `rechercher()` / `trier()` / `rafraichirTableau()` were never deleted when replaced on `QTableView`; add proper cleanup to prevent memory leaks.

---

## 3. Identified Class & Symbol Conflicts

| Conflicting Name | Personnel | Vehicles | Missions | Resolution in SmartFireStation |
|---|---|---|---|---|
| `Connection` | `personnel.h` (ODBC `"fares"`) | — | `connection.h` (ODBC `"abdelmajid"`) | **Removed both**; single centralized `DatabaseManager` in `Database/` |
| `DatabaseManager` | — | `gsmartfirestation.h` | — | **Promoted & upgraded** in `Database/databasemanager.h/.cpp` (unified dialog, INI config without password, host/port/service/user/password/optional schema, default user `FS_APP`) |
| `MainWindow` | `personnel.h` | `GSmartFireStation` | `mainwindow.h` | Unified `SmartFireStationWindow` (`MainWindow/`); module views extracted as `PersonnelWidget`, `PointageWidget`, `VehiclesWidget`, `MissionsWidget` |
| `Personnel` | Full entity + SQL + RBAC + SHA-256 | Simplified mock entity | — | Keep **Fares' full `Personnel`** (`Personnel/personnel.h/.cpp`); remove mock `Personnel` CRUD from Vehicles; Dashboard & Missions read real Oracle `PERSONNEL` |
| `PieChartWidget` | `(QWidget *parent)` | `(const QString &centerLabel, QWidget *parent)` | — | Personnel keeps `PersonnelPieChartWidget`; Vehicles uses `VehiculeDonutWidget` |
| `Ui::MainWindow` | — | `Ui::GSmartFireStation` | `Ui::MainWindow` | Extracted `Ui::VehiclesForm` (`Vehicles/vehicules.ui`) and `Ui::MissionsForm` (`Missions/missionswidget.ui`) |
| Resource files | `resources.qrc` (`:/images/*`, `:/style/style.qss`) | `resources.qrc` (`:/images/*`, `:/style/style.qss`) | `ressources.qrc` (`:/ressources/logo.png`) | Unified `Resources/resources.qrc` keeping all images, icons, stylesheet, and alias `:/ressources/logo.png` |

---

## 4. Authoritative Database Mapping (`database (1).sql`)

No tables are created, altered, or dropped by the application.

- **Tables used:** `PERSONNEL`, `VEHICULE`, `MISSION`.
- **Forbidden legacy tables NOT referenced in SQL:** `MISSION_PERSONNEL`, `MISSION_VEHICULE`, `POINTAGE`.
- **Optional RFID table:** `RFID_VEHICULE` is only queried if the user actively uses the Vehicles RFID pairing/scanning feature; missing table (`ORA-00942`) is reported gracefully without crashing.
- **Transactions:** Assigning/unassigning personnel or vehicles to a mission executes inside `db.transaction()` / `db.commit()` / `db.rollback()` so `MISSION` and `PERSONNEL`/`VEHICULE.disponibilite` remain consistent.
- **Credentials:** Centralized `DatabaseManager` defaults to host `localhost`, port `1521`, service `XE`, username `FS_APP`. Passwords are **never** hardcoded and **never** saved to disk.

---

## 5. Planned Unified Structure

```
Integrated_Project/
├── SmartFireStation.pro
├── main.cpp
├── database_config.example.ini
├── README.md
├── Database/
│   ├── databasemanager.h
│   └── databasemanager.cpp
├── Shared/
│   ├── styleutils.h
│   ├── donutchartwidget.h
│   └── donutchartwidget.cpp
├── Personnel/
│   ├── personnel.h
│   ├── personnel.cpp
│   ├── pointage.h
│   ├── pointage.cpp
│   └── Arduino_Pointage/Arduino_Pointage.ino
├── Vehicles/
│   ├── vehicule.h
│   ├── vehicule.cpp
│   ├── vehicules.ui
│   ├── maintenancemail.h
│   ├── maintenancemail.cpp
│   ├── rfidprotocol.h
│   ├── rfidmanager.h
│   ├── rfidmanager.cpp
│   ├── rfidservice.h
│   ├── rfidservice.cpp
│   ├── rfiddialog.h
│   ├── rfiddialog.cpp
│   └── Arduino_RFID/{Arduino_RFID.ino, README.md}
├── Missions/
│   ├── mission.h
│   ├── mission.cpp
│   ├── missionswidget.h
│   ├── missionswidget.cpp
│   └── missionswidget.ui
├── MainWindow/
│   ├── smartfirestationwindow.h
│   └── smartfirestationwindow.cpp
└── Resources/
    ├── resources.qrc
    ├── images/{logo.png, icon.png, arrow_down.png, arrow_up.png}
    └── style/style.qss
```

## 6. Navigation Architecture

Single unified `SmartFireStationWindow` sidebar with 6 active views:
1. **Dashboard** — Live KPIs from Oracle (`PERSONNEL`, `VEHICULE`, `MISSION`), availability bars, overload detection, maintenance alerts, high-priority missions, quick navigation & combined statistics dialog.
2. **Personnel** — Full `PersonnelWidget` (Fares' module: CRUD, search, sort, RBAC, PDF export, grade pie chart).
3. **Véhicules** — Full `VehiclesWidget` (CRUD, search, sort, PDF export, donut + KPI bars, preventive maintenance, SMTP alerts, mission recommender, Arduino RC522 RFID).
4. **Missions** — Full `MissionsWidget` (CRUD with live Personnel & Vehicle FKs, search, sort, auto-prioritization, assignment dialog, QtCharts donut, PDF export, statistics, mission details).
5. **Pointage** — Full `PointageWidget` (Arduino 4x4 keypad USB serial, manual simulator, live ENTREE/SORTIE alternation, attendance history).
6. **Paramètres / Déconnexion** — Oracle connection settings & reconnect, role rights matrix, logout (returns to SHA-256 login dialog), quit.

---

## 7. Verification Strategy

1. Build incrementally with `C:\Qt\6.12.0\mingw_64\bin\qmake.exe` + `C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe`.
2. Verify zero compiler warnings/errors after each integration step.
3. Verify offline startup (no Oracle password / no Arduino hardware) launches cleanly with clear status messages.
4. Report only tests actually executed — clearly distinguish compile/runtime/UI checks performed from live Oracle or physical Arduino tests requiring user credentials/hardware.
