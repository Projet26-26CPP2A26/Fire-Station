-- =====================================================================
--  SMART FIRE STATION MANAGEMENT - Droits Oracle pour compte partage
--  Base cible : Oracle 11g XE (meme base partagee, sans creer une 2e base)
--
--  QUAND L'EXECUTER ?
--    Si le proprietaire des tables (ex: compte A) souhaite qu'un deuxieme
--    utilisateur Oracle (ex: compte B) utilise l'application avec ses
--    propres identifiants Oracle sur la meme base partagee.
--
--  SECURITE :
--    * Ne supprime, ne recree et ne modifie aucune donnee existante.
--    * Accorde uniquement les privileges necessaires aux operations Qt.
--
--  INSTRUCTIONS (SQL Developer, connecte avec le PROPRIETAIRE des tables) :
--    1. Remplacez MON_BINOME par le vrai nom d'utilisateur Oracle du 2e compte.
--    2. Executez la section 1 (F5).
--    3. Puis :
--       - Soit connectez-vous avec le 2e compte et executez la section 2
--         (en remplacant PROPRIETAIRE par le nom du schema proprietaire),
--       - Soit renseignez simplement le champ "Schema partage" dans la
--         fenetre de connexion Oracle de l'application Qt.
-- =====================================================================

-- ---------------------------------------------------------------------
-- SECTION 1 : A executer par le PROPRIETAIRE des tables (ou SYSTEM)
-- ---------------------------------------------------------------------
-- Remplacez MON_BINOME par le deuxieme compte Oracle :
GRANT SELECT, INSERT, UPDATE, DELETE ON personnel TO MON_BINOME;
GRANT SELECT ON seq_personnel TO MON_BINOME;

-- Table et sequence du pointage Arduino (apres migration_pointage_arduino.sql) :
GRANT SELECT, INSERT ON pointage TO MON_BINOME;
GRANT SELECT ON seq_pointage TO MON_BINOME;

-- Tables et sequences des modules lies (vehicules / missions) si necessaire :
GRANT SELECT, INSERT, UPDATE, DELETE ON vehicule TO MON_BINOME;
GRANT SELECT, INSERT, UPDATE, DELETE ON mission  TO MON_BINOME;
GRANT SELECT ON seq_vehicule TO MON_BINOME;
GRANT SELECT ON seq_mission  TO MON_BINOME;

-- ---------------------------------------------------------------------
-- SECTION 2 (Option A) : Synonymes a executer par le DEUXIEME compte
-- (Inutile si vous utilisez le champ "Schema partage" dans l'app Qt)
-- ---------------------------------------------------------------------
-- Remplacez PROPRIETAIRE par le nom du compte proprietaire des tables :
-- CREATE OR REPLACE SYNONYM personnel FOR PROPRIETAIRE.personnel;
-- CREATE OR REPLACE SYNONYM pointage  FOR PROPRIETAIRE.pointage;
-- CREATE OR REPLACE SYNONYM vehicule  FOR PROPRIETAIRE.vehicule;
-- CREATE OR REPLACE SYNONYM mission   FOR PROPRIETAIRE.mission;
-- CREATE OR REPLACE SYNONYM seq_personnel FOR PROPRIETAIRE.seq_personnel;
-- CREATE OR REPLACE SYNONYM seq_pointage  FOR PROPRIETAIRE.seq_pointage;
-- CREATE OR REPLACE SYNONYM seq_vehicule  FOR PROPRIETAIRE.seq_vehicule;
-- CREATE OR REPLACE SYNONYM seq_mission   FOR PROPRIETAIRE.seq_mission;

-- ---------------------------------------------------------------------
-- SECTION 3 : Verification des privileges (a lancer depuis le 2e compte)
-- ---------------------------------------------------------------------
SELECT owner, table_name, privilege
FROM   all_tab_privs
WHERE  table_name IN ('PERSONNEL', 'POINTAGE', 'VEHICULE', 'MISSION')
ORDER BY table_name, privilege;

SELECT sequence_owner, sequence_name
FROM   all_sequences
WHERE  sequence_name IN ('SEQ_PERSONNEL', 'SEQ_POINTAGE')
ORDER BY sequence_name;
