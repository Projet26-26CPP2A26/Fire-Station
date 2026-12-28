# Smart Fire Station — RFID vehicle management

This document covers the Arduino Uno + MFRC522 RC522 implementation, the Qt/Oracle integration, the non-destructive database migration, validation results, and the checks that still require physical hardware.

## 1. Delivered files and preserved originals

The supplied portable ZIP contained runtime files but no Qt source. Matching source was recovered from a previous local project and verified against the supplied executable: both had SHA-256 `6f8ed8dfd5bbd0d15271b20389f95ba6d606c9cb35b8c7edc35167b07f6f626b`.

Preserved originals:

- `Vehicules_SmartFireStation_portable.original.zip`
  - SHA-256: `313d7af3d20c811c0458735fd64ee9be796d5431eeeaa68084d34904cde7545d`
- `Vehicules_SmartFireStation/` — extracted original portable application; its `Vehicules.exe` remains the old executable.
- `SmartFireStation/Backup/Qt_Project_original_2026-11-29.tar.gz`
  - SHA-256: `4b2012eeea48f1170577cd73b3d9f9b3b42062c177e72acc49ae8bf258181112`

New portable delivery:

- `Vehicules_SmartFireStation_RFID/`
- `Vehicules_SmartFireStation_RFID.zip`
  - SHA-256: `885031bcc881f4882930bdbc9a63bebab9b23cfd635a6518d2ca35f17b569aa2`
  - The packaged executable SHA-256 is `5657e9163d8b4e7efc2ca2831708e7fc25669f05f94ae59a6cc843c59b92b2e0`, identical to the tested CMake build.

## 2. Architecture

```text
13.56 MHz card
    |
MFRC522 RC522 -- SPI --> Arduino Uno -- USB serial 9600 baud
                                      |
                                      v
                               Qt RfidManager
                                      |
                                      v
                              RfidService / Oracle
                                      |
                                      v
                       RFID_VEHICULE + VEHICULE.DISPONIBILITE
                                      |
                                      v
                  Existing vehicle table, editor and dashboard refresh
```

### Arduino

- Initializes the RC522 over SPI.
- Sends one line per newly detected valid card: `UID:04A1B2C3`.
- Accepts UIDs of 4–10 bytes and rejects all-zero UIDs.
- Sends `READY:`, `DBG:` and `ERR:` diagnostic lines.
- Does not contain an authorization whitelist. Oracle decides whether a card is known.
- Sends a UID only once while the same card remains present; removing it resets detection.

### Qt serial layer

- Uses `QSerialPort` at 9600 baud, 8 data bits, no parity, one stop bit and no flow control.
- Accepts fragmented serial input, CRLF/LF framing and normalized UIDs.
- Rejects malformed UIDs, all-zero UIDs and oversized serial buffers.
- Applies a two-second repeated-scan filter in addition to the Arduino presence check.
- Detects disconnection and serial errors without issuing an Oracle update.
- Prefers the remembered COM port, then an Arduino-like USB serial device. If several unrecognized ports exist, the user chooses one in the RFID dialog.
- Remembers the successful port in `SmartFireStation / VehiculesRfid / portCom`.

### Oracle service

The live schema was inspected read-only before implementation:

- Owner: `FS_APP`
- Vehicle table: `VEHICULE`
- Primary key: `ID_VEHICULE`
- Status column: `DISPONIBILITE`
- Existing values included `Disponible`, `En mission` and `En maintenance`
- No RFID association table or RFID column existed

`RFID_VEHICULE` stores only the card-to-vehicle relationship. `VEHICULE.DISPONIBILITE` remains the sole source of truth for vehicle availability.

For a known card, `RfidService::toggle()`:

1. Looks up the vehicle from Oracle.
2. Reads Oracle's actual current status.
3. Maps only `Disponible -> En mission` and `En mission -> Disponible`.
4. Starts a transaction and performs a compare-and-swap update using the raw Oracle status.
5. Also verifies that the UID is still associated with the same vehicle at write time.
6. Commits only after a successful update; rolls back on errors or conflicts.

Unknown cards, maintenance statuses and unsupported statuses perform no write. Serial errors and a missing Oracle connection perform no write.

## 3. Oracle migration

`Database_Shared/shared_db_vehicules_migration.sql` (replaces the old rfid_migration.sql, which had a PL/SQL error) creates only:

```sql
RFID_VEHICULE (
    rfid_uid    VARCHAR2(20 CHAR) NOT NULL,
    id_vehicule NUMBER            NOT NULL,
    PRIMARY KEY (rfid_uid),
    UNIQUE (id_vehicule),
    FOREIGN KEY (id_vehicule) REFERENCES VEHICULE(id_vehicule) ON DELETE CASCADE
)
```

The UID check constraint permits 8–20 uppercase hexadecimal characters with an even length. One card maps to one vehicle, and one vehicle has at most one card.

The migration:

- Does not alter or drop `VEHICULE`, its columns, constraints or rows.
- Catches `ORA-00955`, so rerunning it after successful creation is safe.
- Includes verification queries and a commented manual-association example.
- **Has not been executed in this session.**

Run it with the owner of `VEHICULE` (`FS_APP` in the inspected database), not as `SYSTEM`:

- SQL Developer: open the script and press F5; or
- SQL*Plus: connect as the table owner and run `@Database_Shared/shared_db_vehicules_migration.sql`.

Afterward, the Qt **RFID / associer** dialog can create and replace associations without manual SQL. Replacing a vehicle's card removes only its old association; it does not change vehicle status.

## 4. Qt build requirements

- Qt 6.12.0 MinGW 64-bit was used.
- Required modules: Core, Gui, Widgets, Sql, Network and **SerialPort**.
- Qt SerialPort was missing from the original installation and was built/installed locally from the official `qtserialport` v6.12.0 source. On another machine, install the matching Qt SerialPort add-on before building.
- Oracle requires the 64-bit `Oracle in XE` ODBC driver and the Qt QODBC plugin.
- Credentials are entered at runtime and are not stored in the source.

CMake:

```bash
cmake -S Qt_Project -B Qt_Project/build-rfid -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build Qt_Project/build-rfid --parallel
```

qmake:

```bash
mkdir Qt_Project/build-qmake
qmake Qt_Project/Vehicules.pro -o Qt_Project/build-qmake/Makefile CONFIG+=release
mingw32-make -C Qt_Project/build-qmake -j4
```

## 5. Arduino wiring and upload

| RC522 pin | Arduino Uno pin |
|---|---|
| SDA / SS / CS | D10 |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |
| RST | D9 |
| IRQ | Not connected |
| GND | GND |
| 3.3V | 3.3V |

**Do not power the RC522 from 5 V.** Use a common ground.

In Arduino IDE:

1. Install **MFRC522 by GithubCommunity** 1.4.12 and the Arduino AVR **SPI** library.
2. Open `Arduino_RFID/Arduino_RFID.ino`.
3. Select **Arduino Uno** and its COM port.
4. Upload the sketch.
5. Open Serial Monitor at **9600 baud**.
6. Confirm `READY:Arduino RFID RC522 pret` appears.

Detailed wiring, protocol and troubleshooting are in `Arduino_RFID/README.md`.

## 6. Using the feature

1. Start Qt and connect to Oracle normally.
2. Open **Gestion des véhicules**.
3. Click **RFID / associer**.
4. Select the Arduino COM port and click **Connecter**.
5. Select a vehicle, then either scan a card with **Lire une carte** or enter its UID manually.
6. Click **Enregistrer l'association**.
7. Close the dialog and scan the card again to toggle availability.

Expected behavior:

- `Disponible -> En mission`
- `En mission -> Disponible`
- Unknown card: `CARTE INCONNUE`, no database write
- `En maintenance` or another unsupported status: explanatory message, no write
- Successful update: existing table, inline editor, statistics and dashboard refresh immediately
- Oracle conflict: list reloads and the user is asked to rescan
- Missing `RFID_VEHICULE`: the error explains how to run `Database_Shared/shared_db_vehicules_migration.sql`

For automated or COM-free use, launch with:

```text
Vehicules.exe --no-serial
```

## 7. Validation performed

### Passed

- Final Arduino Uno compilation:
  - Program storage: 7174 bytes (22%)
  - Dynamic memory: 232 bytes (11%)
- Clean CMake release build of the Qt application.
- qmake release build of the Qt application.
- Qt RFID test suite: **26 passed, 0 failed, 0 skipped**.
  - UID normalization and validation
  - Fragmented serial framing
  - Invalid UID and device errors
  - Parser overflow and recovery
  - Unknown card causes no status change
  - `Disponible <-> En mission`
  - Maintenance remains unchanged
  - Raw Oracle status used for compare-and-swap
  - Update failure rollback
  - Compare-and-swap conflict
  - Association uniqueness and replacement
  - Missing migration table reporting
- Offscreen GUI smoke test:
  - Seven demo vehicles loaded
  - RFID panel, status label, button and dialog were present
  - Existing vehicle add/modify/delete flow passed
  - RFID dialog opened and closed
- Portable deployment:
  - `windeployqt` included `Qt6SerialPort.dll` and the ODBC driver plugin
  - Packaged executable matched the tested build hash
  - Application remained running after an offscreen startup check with `--no-serial`

The database tests use equivalent in-memory SQLite tables. They validate SQL/transaction behavior but do not replace an Oracle write test.

### Not performed

- `Database_Shared/shared_db_vehicules_migration.sql` was **not executed** against Oracle.
- No live Oracle vehicle status or RFID association was changed.
- No Arduino Uno, RC522, card or physical COM connection was tested.
- Therefore physical RFID operation is **not claimed as verified**.

The offscreen test emitted font and platform-plugin warnings from the headless Qt environment; these did not cause test failures.

## 8. Automated test commands

Build tests:

```bash
cmake -S Qt_Project/tests -B Qt_Project/tests/build-rfid -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
cmake --build Qt_Project/tests/build-rfid --parallel
```

Run the database/parser suite:

```bash
Qt_Project/tests/build-rfid/tst_rfid.exe -o rfid-results.txt,txt
```

Run the GUI smoke test:

```bash
set QT_QPA_PLATFORM=offscreen
Qt_Project/tests/build-rfid/smoke_vehicules.exe --no-serial
```

## 9. Physical acceptance checklist

Perform these checks only after the migration is approved and run:

1. Verify every RC522 connection and confirm the reader is powered at 3.3 V.
2. Upload the sketch and confirm `READY:` at 9600 baud.
3. Scan a card and confirm exactly one `UID:` line while it remains present.
4. Remove and re-present the card and confirm a new `UID:` line appears.
5. Associate that card to a `Disponible` vehicle through Qt.
6. Scan it: verify Oracle and the Qt table show `En mission`.
7. Remove and rescan it: verify Oracle and Qt return to `Disponible`.
8. Scan an unassociated card: verify `CARTE INCONNUE` and no vehicle change.
9. Associate/scan a vehicle in maintenance: verify its status is unchanged.
10. Unplug USB during operation: verify the Qt connection indicator changes and no status changes.
11. Select a wrong COM port: verify a clear connection error.
12. Leave a card in place: verify the vehicle does not repeatedly toggle.
13. Confirm deleting a vehicle through existing CRUD also removes its RFID association through the foreign key.

A read-only Oracle check after a scan:

```sql
SELECT v.id_vehicule, v.immatriculation, v.disponibilite
FROM rfid_vehicule r
JOIN vehicule v ON v.id_vehicule = r.id_vehicule
WHERE r.rfid_uid = 'REPLACE_WITH_SCANNED_UID';
```

## 10. Source change inventory

### Modified existing files

- `Qt_Project/gsmartfirestation.h`
- `Qt_Project/gsmartfirestation.cpp`
- `Qt_Project/CMakeLists.txt`
- `Qt_Project/Vehicules.pro`
- `Qt_Project/README_ORACLE.txt`

### New Arduino files

- `Arduino_RFID/Arduino_RFID.ino`
- `Arduino_RFID/README.md`

### New Qt RFID files

- `Qt_Project/rfidprotocol.h`
- `Qt_Project/rfidmanager.h`
- `Qt_Project/rfidmanager.cpp`
- `Qt_Project/rfidservice.h`
- `Qt_Project/rfidservice.cpp`
- `Qt_Project/rfiddialog.h`
- `Qt_Project/rfiddialog.cpp`
- `Database_Shared/shared_db_vehicules_migration.sql` (replaces the old rfid_migration.sql, which had a PL/SQL error)
- `Qt_Project/README_RFID.md`

### New automated tests

- `Qt_Project/tests/CMakeLists.txt`
- `Qt_Project/tests/tst_rfid.cpp`
- `Qt_Project/tests/smoke_main.cpp`

`gsmartfirestation.ui`, `main.cpp`, `maintenancemail.cpp`, `maintenancemail.h`, `database.sql` and the existing CRUD implementation remain unchanged except for the RFID integration points in `gsmartfirestation.cpp/.h`. Build directories and portable runtime files are generated artifacts, not source changes.
