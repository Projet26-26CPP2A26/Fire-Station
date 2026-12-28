-- =====================================================================
-- SMART FIRE STATION - Association RFID des vehicules
-- Oracle 11g XE - a executer avec l'utilisateur proprietaire de VEHICULE
-- (par exemple FS_APP), jamais avec SYSTEM pour les donnees applicatives.
--
-- Cette migration est NON DESTRUCTIVE :
--   - elle ne modifie aucune colonne de VEHICULE ;
--   - elle ne supprime aucune table, donnee ou contrainte ;
--   - elle cree uniquement la table d'association RFID_VEHICULE ;
--   - elle peut etre relancee si la table existe deja (ORA-00955 ignore).
--
-- Une carte possede un UID unique. Un vehicule possede au maximum une carte.
-- La disponibilite reste exclusivement dans VEHICULE.DISPONIBILITE.
-- =====================================================================

BEGIN
    EXECUTE IMMEDIATE '
        CREATE TABLE RFID_VEHICULE (
            rfid_uid    VARCHAR2(20 CHAR) NOT NULL,
            id_vehicule NUMBER            NOT NULL,
            CONSTRAINT pk_rfid_vehicule PRIMARY KEY (rfid_uid),
            CONSTRAINT uq_rfid_vehicule_vehicule UNIQUE (id_vehicule),
            CONSTRAINT ck_rfid_vehicule_uid
                CHECK (REGEXP_LIKE(rfid_uid, ''^[0-9A-F]{8,20}$'')
                       AND MOD(LENGTH(rfid_uid), 2) = 0),
            CONSTRAINT fk_rfid_vehicule_vehicule
                FOREIGN KEY (id_vehicule)
                REFERENCES VEHICULE (id_vehicule)
                ON DELETE CASCADE
        )
    ';
EXCEPTION
    WHEN ORA-00955 THEN
        NULL; -- La table existe deja : aucune modification destructive.
END;
/

COMMENT ON TABLE RFID_VEHICULE IS 'Association un UID RFID vers un vehicule ; source de verite de la disponibilite : VEHICULE.DISPONIBILITE.';
COMMENT ON COLUMN RFID_VEHICULE.RFID_UID IS 'UID hexadecimal majuscule, 8 a 20 chiffres hexadecimaux (4 a 10 octets).';
COMMENT ON COLUMN RFID_VEHICULE.ID_VEHICULE IS 'Vehicule associe ; unique pour garantir une seule carte par vehicule.';

-- Verification : ces trois lignes doivent exister apres execution.
SELECT table_name
FROM user_tables
WHERE table_name = 'RFID_VEHICULE';

SELECT column_name, data_type, data_length, nullable
FROM user_tab_columns
WHERE table_name = 'RFID_VEHICULE'
ORDER BY column_id;

SELECT constraint_name, constraint_type
FROM user_constraints
WHERE table_name = 'RFID_VEHICULE'
ORDER BY constraint_name;

-- Association manuelle facultative (remplacer l'UID et l'immatriculation) :
-- INSERT INTO RFID_VEHICULE (rfid_uid, id_vehicule)
-- SELECT '04A1B2C3', id_vehicule
-- FROM VEHICULE
-- WHERE immatriculation = '123 TUN 4567';
-- COMMIT;

-- Le bouton « RFID / associer » de Qt effectue la meme association sans saisir de SQL.
