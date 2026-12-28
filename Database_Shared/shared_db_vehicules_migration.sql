-- =====================================================================
--  SMART FIRE STATION - Migration ADDITIVE du module Vehicules
--  pour la base Oracle partagee (schema de Fares : PERSONNEL, VEHICULE, MISSION)
--  Oracle 11g XE
--
--  A EXECUTER MANUELLEMENT (jamais automatiquement par Qt), avec F5
--  (Run Script) dans SQL Developer, connecte avec le PROPRIETAIRE des
--  tables PERSONNEL / VEHICULE / MISSION (pas un 2e compte sans droits).
--
--  CE QUE FAIT CE SCRIPT (uniquement des CREATE, jamais de perte) :
--    1. RFID_VEHICULE      : carte RFID -> vehicule (module RFID)
--    2. MISSION_VEHICULE   : liens mission <-> vehicule (affectation)
--    3. MISSION_PERSONNEL  : liens mission <-> personnel (compteurs)
--    4. (optionnel, commente) droits pour le 2e compte Oracle
--
--  CE QUE CE SCRIPT NE FAIT PAS :
--    * aucun DROP, DELETE, TRUNCATE ;
--    * aucune modification de PERSONNEL, VEHICULE, MISSION, POINTAGE ;
--    * aucune donnee inseree (le rattrapage depuis MISSION.ID_VEHICULE
--      est fourni en commentaire a la fin, a vous de decider).
--
--  Il est RELANCABLE : chaque objet n'est cree que s'il n'existe pas.
--  Il REMPLACE rfid_migration.sql (dont le bloc EXCEPTION contenait
--  "WHEN ORA-00955", syntaxe PL/SQL invalide : ce fichier-la ne compile pas).
--
--  SAUVEGARDE AVANT EXECUTION (recommande) :
--    SQL Developer > Outils > Exportation de base de donnees : cocher le
--    schema proprietaire, "Export DDL" + "Export Data", enregistrer le .sql.
--    OU en ligne de commande :  exp USERNAME/PASSWORD FILE=backup.dmp OWNER=USERNAME
--    OU simple copie de securite des 3 tables principales :
--      CREATE TABLE bak_vehicule  AS SELECT * FROM vehicule;
--      CREATE TABLE bak_personnel AS SELECT * FROM personnel;
--      CREATE TABLE bak_mission   AS SELECT * FROM mission;
--    (a supprimer vous-meme quand vous n'en avez plus besoin).
-- =====================================================================

SET SERVEROUTPUT ON

-- ---------------------------------------------------------------------
-- 0. Verification des prerequis : VEHICULE, MISSION et PERSONNEL doivent
--    deja exister dans CE schema. Sinon le script s'arrete avec un message
--    clair (rien n'est cree).
-- ---------------------------------------------------------------------
DECLARE
    v_n NUMBER;
BEGIN
    FOR t IN (SELECT 'VEHICULE' n FROM dual UNION ALL
              SELECT 'MISSION'  FROM dual UNION ALL
              SELECT 'PERSONNEL' FROM dual) LOOP
        SELECT COUNT(*) INTO v_n FROM user_tables WHERE table_name = t.n;
        IF v_n = 0 THEN
            RAISE_APPLICATION_ERROR(-20001,
                'Table ' || t.n || ' introuvable dans ce schema : connectez-vous avec le '
                || 'proprietaire des tables partagees avant de lancer ce script.');
        END IF;
    END LOOP;
END;
/

-- ---------------------------------------------------------------------
-- 1. RFID_VEHICULE : un UID de carte (cle primaire) -> un vehicule.
--    Un vehicule a au plus une carte (UNIQUE sur id_vehicule).
--    ON DELETE CASCADE : si le vehicule est supprime (CRUD existant), son
--    association RFID disparait avec lui. La disponibilite reste uniquement
--    dans VEHICULE.DISPONIBILITE.
-- ---------------------------------------------------------------------
DECLARE
    v_n NUMBER;
BEGIN
    SELECT COUNT(*) INTO v_n FROM user_tables WHERE table_name = 'RFID_VEHICULE';
    IF v_n = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE rfid_vehicule (
                rfid_uid    VARCHAR2(20 CHAR) NOT NULL,
                id_vehicule NUMBER            NOT NULL,
                CONSTRAINT pk_rfid_vehicule PRIMARY KEY (rfid_uid),
                CONSTRAINT uq_rfid_vehicule_vehicule UNIQUE (id_vehicule),
                CONSTRAINT ck_rfid_vehicule_uid
                    CHECK (REGEXP_LIKE(rfid_uid, ''^[0-9A-F]{8,20}$'')
                           AND MOD(LENGTH(rfid_uid), 2) = 0),
                CONSTRAINT fk_rfid_vehicule_vehicule
                    FOREIGN KEY (id_vehicule)
                    REFERENCES vehicule (id_vehicule)
                    ON DELETE CASCADE
            )';
        DBMS_OUTPUT.PUT_LINE('RFID_VEHICULE creee.');
    ELSE
        DBMS_OUTPUT.PUT_LINE('RFID_VEHICULE existe deja : rien a faire.');
    END IF;
END;
/

-- ---------------------------------------------------------------------
-- 2. MISSION_VEHICULE : table d'association N,N mission <-> vehicule,
--    utilisee par l'affectation « Utiliser ce vehicule » du module Vehicules.
--    Meme definition que votre database.sql d'origine.
--    NB : le schema de Fares garde MISSION.ID_VEHICULE (vehicule principal) ;
--    ces deux mecanismes cohabitent, aucun n'est modifie.
-- ---------------------------------------------------------------------
DECLARE
    v_n NUMBER;
BEGIN
    SELECT COUNT(*) INTO v_n FROM user_tables WHERE table_name = 'MISSION_VEHICULE';
    IF v_n = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE mission_vehicule (
                id_mission  NUMBER NOT NULL,
                id_vehicule NUMBER NOT NULL,
                CONSTRAINT pk_mission_vehicule PRIMARY KEY (id_mission, id_vehicule),
                CONSTRAINT fk_mv_mission  FOREIGN KEY (id_mission)
                    REFERENCES mission(id_mission)   ON DELETE CASCADE,
                CONSTRAINT fk_mv_vehicule FOREIGN KEY (id_vehicule)
                    REFERENCES vehicule(id_vehicule) ON DELETE CASCADE
            )';
        DBMS_OUTPUT.PUT_LINE('MISSION_VEHICULE creee.');
    ELSE
        DBMS_OUTPUT.PUT_LINE('MISSION_VEHICULE existe deja : rien a faire.');
    END IF;
END;
/

-- ---------------------------------------------------------------------
-- 3. MISSION_PERSONNEL : table d'association N,N mission <-> personnel.
--    Lue par le module Vehicules (compteur de missions en cours dans la
--    liste du personnel). Creee VIDE ; le module Personnel de Fares ne
--    l'utilise pas et n'est pas affecte.
-- ---------------------------------------------------------------------
DECLARE
    v_n NUMBER;
BEGIN
    SELECT COUNT(*) INTO v_n FROM user_tables WHERE table_name = 'MISSION_PERSONNEL';
    IF v_n = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE mission_personnel (
                id_mission   NUMBER NOT NULL,
                id_personnel NUMBER NOT NULL,
                CONSTRAINT pk_mission_personnel PRIMARY KEY (id_mission, id_personnel),
                CONSTRAINT fk_mp_mission   FOREIGN KEY (id_mission)
                    REFERENCES mission(id_mission)     ON DELETE CASCADE,
                CONSTRAINT fk_mp_personnel FOREIGN KEY (id_personnel)
                    REFERENCES personnel(id_personnel) ON DELETE CASCADE
            )';
        DBMS_OUTPUT.PUT_LINE('MISSION_PERSONNEL creee.');
    ELSE
        DBMS_OUTPUT.PUT_LINE('MISSION_PERSONNEL existe deja : rien a faire.');
    END IF;
END;
/

-- ---------------------------------------------------------------------
-- 4. DROITS POUR UN 2e COMPTE ORACLE (OPTIONNEL - decommenter et adapter)
--    A executer par le PROPRIETAIRE, apres oracle_shared_permissions.sql de
--    Fares (qui couvre deja PERSONNEL, VEHICULE, MISSION, POINTAGE et leurs
--    sequences, mais PAS les 3 tables ci-dessus).
--    Remplacez MON_BINOME par le nom du 2e compte Oracle.
-- ---------------------------------------------------------------------
-- GRANT SELECT, INSERT, UPDATE, DELETE ON rfid_vehicule     TO MON_BINOME;
-- GRANT SELECT, INSERT, UPDATE, DELETE ON mission_vehicule  TO MON_BINOME;
-- GRANT SELECT, INSERT, UPDATE, DELETE ON mission_personnel TO MON_BINOME;
--
-- Pour que ce 2e compte voie les tables sans prefixe :
--   soit il saisit le proprietaire dans le champ « Schema partage » de
--   l'application Qt (ALTER SESSION SET CURRENT_SCHEMA, aucun objet cree) ;
--   soit il cree des synonymes avec SON compte :
-- CREATE OR REPLACE SYNONYM rfid_vehicule     FOR PROPRIETAIRE.rfid_vehicule;
-- CREATE OR REPLACE SYNONYM mission_vehicule  FOR PROPRIETAIRE.mission_vehicule;
-- CREATE OR REPLACE SYNONYM mission_personnel FOR PROPRIETAIRE.mission_personnel;

-- ---------------------------------------------------------------------
-- 5. VERIFICATION (lecture seule) : les 3 tables doivent apparaitre.
-- ---------------------------------------------------------------------
SELECT table_name
FROM   user_tables
WHERE  table_name IN ('RFID_VEHICULE', 'MISSION_VEHICULE', 'MISSION_PERSONNEL')
ORDER  BY table_name;

SELECT table_name, constraint_name, constraint_type
FROM   user_constraints
WHERE  table_name IN ('RFID_VEHICULE', 'MISSION_VEHICULE', 'MISSION_PERSONNEL')
ORDER  BY table_name, constraint_name;

-- ---------------------------------------------------------------------
-- 6. OPTIONNEL (commente) : reprendre les vehicules deja affectes dans
--    MISSION.ID_VEHICULE vers MISSION_VEHICULE, pour que le module
--    Vehicules detecte aussi ces affectations dans ses controles de conflit.
--    C'est un INSERT (donc a vous de decider) ; il n'ajoute que les liens
--    absents et ne touche pas a MISSION.
-- ---------------------------------------------------------------------
-- INSERT INTO mission_vehicule (id_mission, id_vehicule)
-- SELECT m.id_mission, m.id_vehicule
-- FROM   mission m
-- WHERE  m.id_vehicule IS NOT NULL
-- AND    NOT EXISTS (SELECT 1 FROM mission_vehicule mv
--                    WHERE mv.id_mission = m.id_mission
--                    AND   mv.id_vehicule = m.id_vehicule);
-- COMMIT;

-- Association manuelle d'une carte RFID (facultatif ; le bouton « RFID / associer »
-- de Qt fait la meme chose sans SQL) :
-- INSERT INTO rfid_vehicule (rfid_uid, id_vehicule)
-- SELECT '04A1B2C3', id_vehicule FROM vehicule WHERE immatriculation = '123 TUN 4567';
-- COMMIT;
