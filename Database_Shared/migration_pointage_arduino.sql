-- =====================================================================
--  SMART FIRE STATION MANAGEMENT - Migration additive Pointage Arduino
--  Base cible : Oracle 11g XE (compatible avec database.sql existant)
--  Executer avec F5 (Run Script) dans SQL Developer,
--  connecte avec VOTRE utilisateur applicatif (ex: fares).
--
--  SECURITE :
--    * Script STRICTEMENT ADDITIF et idempotent (relancable sans perte).
--    * Ne supprime, ne recree et n'ecrase aucune table existante.
--    * Ne modifie pas les tables VEHICULE et MISSION.
--    * Ajoute uniquement :
--        1. La colonne PERSONNEL.CODE_BADGE (1 a 6 chiffres, unique, nullable)
--        2. L'initialisation des badges manquants (ex: ID 1 -> '001')
--        3. La sequence SEQ_POINTAGE
--        4. La table POINTAGE + trigger TRG_POINTAGE_BI
-- =====================================================================

-- ---------------------------------------------------------------------
-- 1. Ajout de la colonne code_badge sur PERSONNEL (si absente)
-- ---------------------------------------------------------------------
DECLARE
    v_col_count NUMBER := 0;
    v_idx_count NUMBER := 0;
BEGIN
    SELECT COUNT(*)
    INTO   v_col_count
    FROM   user_tab_columns
    WHERE  table_name  = 'PERSONNEL'
    AND    column_name = 'CODE_BADGE';

    IF v_col_count = 0 THEN
        EXECUTE IMMEDIATE 'ALTER TABLE personnel ADD (code_badge VARCHAR2(20))';
        EXECUTE IMMEDIATE 'ALTER TABLE personnel ADD CONSTRAINT ck_personnel_code_badge '
                       || 'CHECK (code_badge IS NULL OR REGEXP_LIKE(code_badge, ''^[0-9]{1,6}$''))';
    END IF;

    SELECT COUNT(*)
    INTO   v_idx_count
    FROM   user_indexes
    WHERE  index_name = 'UQ_PERSONNEL_CODE_BADGE';

    IF v_idx_count = 0 THEN
        -- En Oracle, un index UNIQUE autorise plusieurs valeurs NULL
        EXECUTE IMMEDIATE 'CREATE UNIQUE INDEX uq_personnel_code_badge ON personnel (code_badge)';
    END IF;
END;
/

-- Attribution par defaut du code_badge = ID formate sur 3 chiffres (ex: 1 -> '001')
-- Uniquement pour les agents qui n'ont pas encore de badge (code_badge IS NULL).
UPDATE personnel p
SET    p.code_badge = LPAD(TO_CHAR(p.id_personnel), 3, '0')
WHERE  p.code_badge IS NULL
AND    p.id_personnel BETWEEN 1 AND 999999
AND    NOT EXISTS (
           SELECT 1
           FROM   personnel p2
           WHERE  p2.code_badge = LPAD(TO_CHAR(p.id_personnel), 3, '0')
       );

COMMIT;

-- ---------------------------------------------------------------------
-- 2. Sequence et table POINTAGE (si absentes)
-- ---------------------------------------------------------------------
DECLARE
    v_seq_count NUMBER := 0;
    v_tbl_count NUMBER := 0;
    v_idx_count NUMBER := 0;
BEGIN
    SELECT COUNT(*)
    INTO   v_seq_count
    FROM   user_sequences
    WHERE  sequence_name = 'SEQ_POINTAGE';

    IF v_seq_count = 0 THEN
        EXECUTE IMMEDIATE 'CREATE SEQUENCE seq_pointage START WITH 1 INCREMENT BY 1 NOCACHE';
    END IF;

    SELECT COUNT(*)
    INTO   v_tbl_count
    FROM   user_tables
    WHERE  table_name = 'POINTAGE';

    IF v_tbl_count = 0 THEN
        EXECUTE IMMEDIATE '
            CREATE TABLE pointage (
                id_pointage   NUMBER        PRIMARY KEY,
                id_personnel  NUMBER        NOT NULL,
                code_badge    VARCHAR2(20)  NOT NULL,
                sens          VARCHAR2(10)  NOT NULL,
                date_pointage DATE          DEFAULT SYSDATE NOT NULL,
                CONSTRAINT fk_pointage_personnel FOREIGN KEY (id_personnel)
                    REFERENCES personnel(id_personnel) ON DELETE CASCADE,
                CONSTRAINT ck_pointage_sens CHECK (sens IN (''ENTREE'', ''SORTIE''))
            )';
    END IF;

    SELECT COUNT(*)
    INTO   v_idx_count
    FROM   user_indexes
    WHERE  index_name = 'IDX_POINTAGE_PERS_DATE';

    IF v_idx_count = 0 THEN
        EXECUTE IMMEDIATE 'CREATE INDEX idx_pointage_pers_date ON pointage (id_personnel, date_pointage)';
    END IF;
END;
/

-- ---------------------------------------------------------------------
-- 3. Trigger auto-increment pour id_pointage
-- ---------------------------------------------------------------------
CREATE OR REPLACE TRIGGER trg_pointage_bi
BEFORE INSERT ON pointage
FOR EACH ROW
WHEN (NEW.id_pointage IS NULL)
BEGIN
    SELECT seq_pointage.NEXTVAL INTO :NEW.id_pointage FROM dual;
END;
/

-- ---------------------------------------------------------------------
-- 4. Verification (lecture seule)
-- ---------------------------------------------------------------------
SELECT id_personnel, nom, prenom, code_badge
FROM   personnel
ORDER BY id_personnel;

SELECT *
FROM   pointage
ORDER BY id_pointage DESC;
