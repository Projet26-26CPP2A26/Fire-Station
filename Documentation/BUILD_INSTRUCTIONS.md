# Build Instructions — SmartFireStation

## Prerequisites

- **Qt:** 6.12.0 (MinGW 64-bit) — `C:\Qt\6.12.0\mingw_64`
- **Compiler:** MinGW-w64 g++ 13.1.0 — `C:\Qt\Tools\mingw1310_64\bin`
- **Qt Modules Required:** `core`, `gui`, `widgets`, `sql`, `network`, `serialport`, `printsupport`, `charts`
- **Oracle Driver:** 64-bit `Oracle in XE` ODBC driver (for runtime connection via `QODBC`)
- **Database Schema:** Run `database (1).sql` manually once as `FS_APP` on a fresh database (never on a populated production database — it drops/recreates tables)

## Build via Qt Creator (Recommended)

1. Launch Qt Creator.
2. Open `Integrated_Project/SmartFireStation.pro`.
3. Select kit **Desktop Qt 6.12.0 MinGW 64-bit**.
4. Run **Build → Run qmake**.
5. Run **Build → Build Project "SmartFireStation"**.
6. Run **Build → Run** (pass `--no-serial` as a command-line argument if you want to skip RFID auto-probing on startup).

## Build via Command Line (PowerShell)

```powershell
$env:PATH = "C:\Qt\6.12.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;" + $env:PATH
mkdir build_release
cd build_release
qmake.exe ..\Integrated_Project\SmartFireStation.pro
mingw32-make.exe -j4
```

## Deploying DLLs (Standalone Executable)

```powershell
C:\Qt\6.12.0\mingw_64\bin\windeployqt.exe release\SmartFireStation.exe
```

## Arduino Setup (Optional Hardware)

- **Personnel Keypad Attendance:** Open `Personnel/Arduino_Pointage/Arduino_Pointage.ino` in Arduino IDE, install `Keypad` library, upload to Arduino Uno (9600 baud).
- **Vehicles RFID:** Open `Vehicles/Arduino_RFID/Arduino_RFID.ino` in Arduino IDE, see `Vehicles/Arduino_RFID/README.md` for wiring and `MFRC522` library setup.
