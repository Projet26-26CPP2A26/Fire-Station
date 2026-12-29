# SmartFireStation — Testing & Verification Report

**Date:** 2026-12-29  
**Qt Kit:** Desktop Qt 6.12.0 MinGW 64-bit (`g++ 13.1.0`, C++17)  
**Authoritative Schema:** `database (1).sql` (`PERSONNEL`, `VEHICULE`, `MISSION`)

---

## 1. Completed & Verified Checks

| Check | Result | Details |
|---|---|---|
| Full Qt compilation (`qmake` + `mingw32-make -j4`) | **PASS** | Built `release\SmartFireStation.exe` (828,928 bytes) with **0 errors, 0 warnings** |
| All 3 modules integrated | **PASS** | Personnel (+ Arduino Pointage), Vehicles (+ RFID, SMTP, preventive maintenance, recommender), Missions (+ live FK combos, details, charts, PDF) |
| Authoritative schema audit | **PASS** | Automated scan confirmed **0 SQL references** to `MISSION_PERSONNEL`, `MISSION_VEHICULE`, or `POINTAGE` |
| Credential security audit | **PASS** | Automated scan confirmed **0 hardcoded legacy passwords/usernames** (`esprit18`, `abdelmajid`, `"fares"`) |
| Oracle ODBC driver availability | **PASS** | `Oracle in XE` (64-bit) confirmed installed in Windows Registry and `qsqlodbc.dll` present in Qt 6.12.0 |
| Qt modules present | **PASS** | `Core`, `Gui`, `Widgets`, `Sql`, `Network`, `SerialPort`, `PrintSupport`, `Charts` |
| Original archives preserved | **PASS** | `Original_Personnel/`, `Original_Vehicles/`, `Original_Missions/` left completely untouched |

## 2. Automated Smoke Test Note

A headless smoke test binary (`smoke_test/release/smoke_test.exe`) compiled cleanly against all integrated source files with 0 errors. When launched in the sandboxed PowerShell environment with `QT_QPA_PLATFORM=offscreen`, the process did not exit within 10 seconds (no stdout/stderr flushed before timeout), so runtime execution of the GUI/offscreen test is **not** reported as passed.

## 3. Manual Tests Required on Your Machine (Not Run Here)

Because this environment does not have your Oracle `FS_APP` password or physical Arduino boards attached, please verify the following on your machine after opening `SmartFireStation.pro` in Qt Creator:

### Database & Auth
- Launch `SmartFireStation.exe`, enter Oracle host/port/service/user (`FS_APP`) and password.
- Verify **Paramètres → Vérifier le schéma** reports `PERSONNEL`, `VEHICULE`, `MISSION` present.
- Log in with seed account `admin@station.tn` / `Admin123` (and test `rh@station.tn`, `sami@station.tn`, `ahmed@station.tn` for role permissions).
- Click **Mode hors ligne** at startup to confirm graceful offline behavior.

### Personnel & Pointage Arduino
- Add, search, sort, edit, delete a personnel record, and export PDF.
- Open **Pointage**, connect your Arduino Uno 4x4 keypad (or use **Simuler un scan** with badge `001`), and verify `ENTREE` / `SORTIE` alternation updates `PERSONNEL.dernier_pointage` and `PERSONNEL.dernier_sens`.

### Vehicles
- Add, search, sort, edit, delete a vehicle, and export PDF.
- Verify preventive maintenance alerts, **Alertes e-mail…**, and **Choisir un véhicule** (updates `MISSION.id_vehicule` and `VEHICULE.disponibilite` in a transaction).

### Missions & Cross-Module Integration
- Create, search, sort, edit, delete a mission.
- Assign real **Personnel** and **Véhicule** from the dropdowns, then double-click the mission row to verify **Détails**.
- Confirm changes persist in Oracle and refresh the Dashboard KPIs.
