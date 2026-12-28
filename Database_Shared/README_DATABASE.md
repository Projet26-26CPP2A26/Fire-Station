# Base Oracle partagée — Smart Fire Station

Ces scripts sont **identiques à ceux du projet Personnel de Fares** (vérifiables par SHA-256) :
`database.sql`, `migration_pointage_arduino.sql`, `oracle_shared_permissions.sql`.
`Qt_Project/database.sql` est la même copie de `database.sql`.

## Ordre d'exécution (propriétaire des tables, SQL Developer, F5)
| Situation | Scripts à lancer |
|---|---|
| **Base déjà existante et partagée** (cas normal) | uniquement `shared_db_vehicules_migration.sql` |
| Base neuve, vide | 1) `database.sql`  2) `migration_pointage_arduino.sql`  3) `shared_db_vehicules_migration.sql` |
| 2e compte Oracle | le propriétaire lance `oracle_shared_permissions.sql` (section 1) puis la section 4 de `shared_db_vehicules_migration.sql` |

## ⚠ Attention
`database.sql` **supprime et recrée** PERSONNEL, VEHICULE, MISSION (et leurs données) : ne le lancez **jamais** sur la base partagée déjà remplie.

## Tables communes
PERSONNEL (+ ROLE, CODE_BADGE), VEHICULE, MISSION (ID_PERSONNEL, ID_VEHICULE), POINTAGE (module Personnel) ;
RFID_VEHICULE, MISSION_VEHICULE, MISSION_PERSONNEL (ajoutées par `shared_db_vehicules_migration.sql`, module Véhicules).

`ancien_module_vehicules/` : anciens scripts du module Véhicules, conservés pour mémoire et **à ne plus lancer**
(`rfid_migration…` contient une erreur PL/SQL ; `database_ancien_vehicules.sql` est l'ancien schéma sans ROLE).
