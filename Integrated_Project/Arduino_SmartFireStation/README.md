# Câblage Combiné — 1 Seul Arduino Uno (RFID Véhicules + Clavier 4×4 Personnel)

Ce dossier permet de brancher **le lecteur RFID-RC522 (module Véhicules)** et **le clavier matriciel 4×4 (module Personnel / Pointage)** en même temps sur **une seule carte Arduino Uno** et un seul câble USB.

## Ce qui change par rapport aux deux anciens schémas

Il n'y avait **qu'un seul conflit de broche** : **`D9`** était utilisé par `RC522 RST` et `Clavier R1`.  
**Solution :** déplacez **uniquement `R1` du clavier de `D9` vers `A0`**. Tous les autres fils restent identiques.

---

## Tableau de câblage complet (Arduino Uno)

### 1. Lecteur RFID-RC522 (Module Véhicules)

| Broche RC522 | Broche Arduino Uno | Remarque |
|---|---|---|
| `3.3V` | `3.3V` | **⚠️ NE JAMAIS brancher sur `5V` !** |
| `GND` | `GND` | Masse commune |
| `RST` | `D9` | Reset du lecteur |
| `SDA / SS / CS` | `D10` | Sélection SPI |
| `MOSI` | `D11` | Données vers RC522 |
| `MISO` | `D12` | Données depuis RC522 |
| `SCK` | `D13` | Horloge SPI |
| `IRQ` | Non connecté | Non utilisé |

### 2. Clavier matriciel 4×4 (Module Personnel — Pointage)

| Broche clavier | Broche Arduino Uno | Remarque |
|---|---|---|
| `R1` (ligne 1) | **`A0`** | **Déplacée de `D9` → `A0`** (fonctionne en broche numérique) |
| `R2` (ligne 2) | `D8` | Inchangée |
| `R3` (ligne 3) | `D7` | Inchangée |
| `R4` (ligne 4) | `D6` | Inchangée |
| `C1` (colonne 1) | `D5` | Inchangée |
| `C2` (colonne 2) | `D4` | Inchangée |
| `C3` (colonne 3) | `D3` | Inchangée |
| `C4` (colonne 4) | `D2` | Inchangée |

> **Broches encore libres :** `A1`, `A2`, `A3`, `A4`, `A5` (et `D0`/`D1` réservées à l'USB Série).

---

## Bibliothèques Arduino IDE à installer

1. **`MFRC522`** by *GithubCommunity*
2. **`Keypad`** by *Mark Stanley, Alexander Brevig*
3. (`SPI` est déjà incluse avec `arduino:avr`.)

## Téléversement

1. Ouvrir `SmartFireStation_Arduino.ino` dans Arduino IDE.
2. **Outils → Type de carte → Arduino Uno**.
3. **Outils → Port →** sélectionner le port COM de l'Arduino.
4. Cliquer **Téléverser**.
5. *(Optionnel)* Ouvrir le Moniteur série à **9600 bauds** :
   - Au démarrage : `READY:SmartFireStation Arduino (RFID RC522 + Clavier 4x4) pret`
   - En scannant une carte RFID : `UID:04A1B2C3`
   - En tapant `001` puis `#` sur le clavier : `ID:001`
6. **Fermez le Moniteur série** avant de lancer `SmartFireStation.exe` (pour libérer le port COM).

## Comment Qt partage le même port USB

`SmartFireStation` ouvre **une seule fois** le port COM de l'Arduino (via `RfidManager`) et route automatiquement :
- les lignes **`UID:...`** vers le module **Véhicules** (RFID),
- les lignes **`ID:...`** vers le module **Personnel → Pointage** (clavier 4×4).

Les deux modules fonctionnent donc **simultanément avec un seul câble USB** — sans erreur `Permission denied` sur le port COM.
