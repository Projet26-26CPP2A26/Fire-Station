# SmartFireStation — Fire Station Management System

Complete unified Qt 6 / C++17 / Oracle desktop application integrating the three original university modules:

1. **Personnel** (from `Personnel - Pointage Arduino (Fares)`)
   - Full CRUD, live search, multi-criteria sorting, grade pie chart, PDF export.
   - SHA-256 authentication, 5-attempt lockout, forgot password via secret question.
   - 4-role access control matrix (`Administrateur`, `Ressources humaines`, `Chef de garde`, `Pompier`).
   - **Arduino 4x4 Keypad Attendance** (`Pointage` page, `QSerialPort`, 9600 baud, `ID:<code>\n`, ENTREE/SORTIE alternation, manual simulator, attendance history).
   - Reference Arduino sketch: `Personnel/Arduino_Pointage/Arduino_Pointage.ino`.

2. **Véhicules** (from `Fire-Station-gestion-vehicules/Qt_Project`)
   - Full CRUD (inline editor + table), search, bubble sorting (`État`, `Type`), PDF export.
   - Donut chart + live fleet availability KPI bars.
   - Preventive maintenance auto-retirement.
   - SMTP maintenance email alerts (`QSslSocket`, SSL 465 / STARTTLS 587).
   - Intelligent mission-vehicle recommender (`Choisir un véhicule`), persisting directly to Oracle `MISSION.id_vehicule` in a transaction.
   - Arduino MFRC522 RFID panel & pairing dialog (optional; handles missing `RFID_VEHICULE` table gracefully).
   - Reference Arduino sketch: `Vehicles/Arduino_RFID/Arduino_RFID.ino`.

3. **Missions** (from `Fire-Station-gestion-missions`)
   - Full CRUD (auto-generated ID via Oracle trigger or optional manual ID), live search, multi-criteria sort.
   - Real Oracle foreign-key selectors for **Personnel** (`MISSION.id_personnel`) and **Véhicule** (`MISSION.id_vehicule`).
   - Mission Details dialog (double-click any row or click **Détails**) with unassign controls.
   - Auto-prioritization, real assignment proposition, QtCharts donut chart by intervention type, PDF export, detailed statistics dialog, and green/red input validation.

---

## Authoritative Oracle Database Schema

Uses **`database (1).sql`** without creating any extra or legacy junction tables:
- `PERSONNEL` (`id_personnel`, `nom`, `prenom`, `grade`, `poste`, `telephone`, `email`, `mot_de_passe`, `question_secrete`, `reponse_secrete`, `disponibilite`, `role`, `code_badge`, `dernier_pointage`, `dernier_sens`)
- `VEHICULE` (`id_vehicule`, `immatriculation`, `type_vehicule`, `modele`, `etat`, `disponibilite`, `date_maintenance`)
- `MISSION` (`id_mission`, `intitule`, `type_intervention`, `lieu`, `date_mission`, `priorite`, `etat`, `description`, `id_personnel` FK, `id_vehicule` FK)

**NOT used:** `MISSION_PERSONNEL`, `MISSION_VEHICULE`, `POINTAGE`.

---

## Quick Start

1. Open `SmartFireStation.pro` in **Qt Creator** using kit **Desktop Qt 6.12.0 MinGW 64-bit**.
2. Ensure the Oracle ODBC driver (`Oracle in XE`, 64-bit) is installed (already checked on Windows 64-bit).
3. Build and run.
4. At startup, configure your Oracle connection:
   - Host: `localhost`
   - Port: `1521`
   - Service/SID: `XE`
   - Username: `FS_APP`
   - Password: *(entered at runtime — never hardcoded or saved to disk)*
5. If Oracle is unavailable, click **Mode hors ligne** to inspect the UI and configure Oracle later from **Paramètres**.
6. If Arduino hardware is unavailable, the application starts normally with clear disconnected status messages; use the manual scan simulator on the **Pointage** page to test attendance workflows.

## Test Accounts (from `database (1).sql`)
Password for all seed accounts: `Admin123` (secret answer: `tunis`)
- `admin@station.tn` — Administrateur
- `rh@station.tn` — Ressources humaines
- `sami@station.tn` — Chef de garde
- `ahmed@station.tn` — Pompier

## Configuration File (Optional)
Copy `database_config.example.ini` next to the compiled executable as `database_config.ini`. **Never store passwords in this file.**
