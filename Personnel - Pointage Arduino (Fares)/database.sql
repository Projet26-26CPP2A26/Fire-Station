-- =====================================================================
--  SMART FIRE STATION MANAGEMENT  -  Modele physique (Oracle 11g XE)
--  Team 2A  -  Projet C++ 2A26  -  2025/2026
--  Executer avec F5 (Run Script) dans SQL Developer,
--  connecte avec VOTRE utilisateur (pas system).
--
--  ATTENTION : ce script REINITIALISE la base.
--  Il supprime les anciennes tables (y compris mission_personnel et
--  mission_vehicule de l'ancienne version) puis recree les 3 tables :
--      personnel  <--  mission  -->  vehicule     (cles etrangeres)
--  Les donnees de test sont re-inserees a chaque execution.
-- =====================================================================

-- ---------------------------------------------------------------------
-- 0. Nettoyage automatique : on supprime uniquement ce qui existe,
--    donc le script peut etre relance autant de fois que necessaire.
-- ---------------------------------------------------------------------
BEGIN
    FOR t IN (SELECT table_name FROM user_tables
              WHERE table_name IN ('MISSION_PERSONNEL', 'MISSION_VEHICULE',
                                   'MISSION', 'VEHICULE', 'PERSONNEL', 'POINTAGE')) LOOP
        EXECUTE IMMEDIATE 'DROP TABLE ' || t.table_name || ' CASCADE CONSTRAINTS';
    END LOOP;

    FOR s IN (SELECT sequence_name FROM user_sequences
              WHERE sequence_name IN ('SEQ_PERSONNEL', 'SEQ_VEHICULE', 'SEQ_MISSION', 'SEQ_POINTAGE')) LOOP
        EXECUTE IMMEDIATE 'DROP SEQUENCE ' || s.sequence_name;
    END LOOP;
END;
/

-- ---------------------------------------------------------------------
-- 1. Sequences (Oracle 11g n'a pas d'auto-increment : on utilise
--    une sequence + un trigger pour generer les ID)
-- ---------------------------------------------------------------------
CREATE SEQUENCE seq_personnel   START WITH 1 INCREMENT BY 1 NOCACHE;
CREATE SEQUENCE seq_vehicule    START WITH 1 INCREMENT BY 1 NOCACHE;
CREATE SEQUENCE seq_mission     START WITH 1 INCREMENT BY 1 NOCACHE;

-- ---------------------------------------------------------------------
-- 2. Tables
-- ---------------------------------------------------------------------

-- Module 1 : Gestion du personnel
-- mot_de_passe et reponse_secrete contiennent des empreintes SHA-256 (jamais le texte en clair).
CREATE TABLE personnel (
    id_personnel     NUMBER         PRIMARY KEY,
    nom              VARCHAR2(50)   NOT NULL,
    prenom           VARCHAR2(50)   NOT NULL,
    grade            VARCHAR2(30),
    poste            VARCHAR2(50),
    telephone        VARCHAR2(15),
    email            VARCHAR2(100)  NOT NULL,
    mot_de_passe     VARCHAR2(255)  NOT NULL,
    question_secrete VARCHAR2(200)  NOT NULL,
    reponse_secrete  VARCHAR2(255)  NOT NULL,
    disponibilite    VARCHAR2(20)   DEFAULT 'Disponible' NOT NULL,
    -- role = niveau d'acces dans l'application (metier avance : gestion des acces par role)
    role             VARCHAR2(30)   DEFAULT 'Pompier' NOT NULL,
    -- Pointage Arduino (borne clavier 4x4) : pas de table POINTAGE separee.
    -- Le dernier passage de chaque agent est stocke dans sa propre ligne :
    --   code_badge       = 1 a 6 chiffres tapes sur le clavier (ex: '001')
    --   dernier_pointage = date + heure du dernier scan (SYSDATE)
    --   dernier_sens     = ENTREE ou SORTIE ( alternance automatique )
    code_badge       VARCHAR2(20),
    dernier_pointage DATE,
    dernier_sens     VARCHAR2(10),
    -- Contraintes d'integrite (memes regles que le controle de saisie en C++)
    CONSTRAINT ck_personnel_tel
        CHECK (telephone IS NULL OR REGEXP_LIKE(REPLACE(REPLACE(telephone, ' ', ''), '-', ''), '^[0-9]{8}$')),
    CONSTRAINT ck_personnel_email
        CHECK (email LIKE '%@%' AND email LIKE '%.%'),
    CONSTRAINT ck_personnel_dispo
        CHECK (disponibilite IN ('Disponible', 'En mission') OR disponibilite LIKE 'En cong%'),
    CONSTRAINT ck_personnel_role
        CHECK (role IN ('Administrateur', 'Ressources humaines', 'Chef de garde', 'Pompier')),
    CONSTRAINT ck_personnel_code_badge
        CHECK (code_badge IS NULL OR REGEXP_LIKE(code_badge, '^[0-9]{1,6}$')),
    CONSTRAINT ck_personnel_dernier_sens
        CHECK (dernier_sens IS NULL OR dernier_sens IN ('ENTREE', 'SORTIE'))
);

-- L'email sert d'identifiant de connexion : unique, sans tenir compte des majuscules
CREATE UNIQUE INDEX uq_personnel_email ON personnel (LOWER(email));

-- Le code badge sert de cle de pointage sur la borne Arduino : unique
CREATE UNIQUE INDEX uq_personnel_code_badge ON personnel (code_badge);

-- Module 2 : Gestion des vehicules
CREATE TABLE vehicule (
    id_vehicule      NUMBER         PRIMARY KEY,
    immatriculation  VARCHAR2(20)   NOT NULL UNIQUE,
    type_vehicule    VARCHAR2(30)   NOT NULL,
    modele           VARCHAR2(50),
    etat             VARCHAR2(20)   DEFAULT 'Operationnel' NOT NULL,
    disponibilite    VARCHAR2(20)   DEFAULT 'Disponible' NOT NULL,
    date_maintenance DATE
);

-- Module 3 : Gestion des missions
-- Une mission est reliee aux deux autres tables par des cles etrangeres :
--   id_personnel -> personnel (responsable de la mission)
--   id_vehicule  -> vehicule  (vehicule utilise)
-- Si le personnel ou le vehicule est supprime, la mission est conservee (la cle devient NULL).
CREATE TABLE mission (
    id_mission        NUMBER         PRIMARY KEY,
    intitule          VARCHAR2(100)  NOT NULL,
    type_intervention VARCHAR2(50)   NOT NULL,
    lieu              VARCHAR2(100),
    date_mission      DATE,
    priorite          VARCHAR2(20)   DEFAULT 'Moyenne' NOT NULL,
    etat              VARCHAR2(20)   DEFAULT 'Planifiee' NOT NULL,
    description       VARCHAR2(500),
    id_personnel      NUMBER,
    id_vehicule       NUMBER,
    CONSTRAINT fk_mission_personnel FOREIGN KEY (id_personnel)
        REFERENCES personnel(id_personnel) ON DELETE SET NULL,
    CONSTRAINT fk_mission_vehicule  FOREIGN KEY (id_vehicule)
        REFERENCES vehicule(id_vehicule)   ON DELETE SET NULL
);

-- ---------------------------------------------------------------------
-- 3. Triggers : remplissent l'ID automatiquement si on ne le donne pas
--    (ainsi, dans Qt : INSERT INTO personnel(nom, prenom, ...) VALUES(...))
-- ---------------------------------------------------------------------
CREATE OR REPLACE TRIGGER trg_personnel_bi
BEFORE INSERT ON personnel
FOR EACH ROW
WHEN (NEW.id_personnel IS NULL)
BEGIN
    SELECT seq_personnel.NEXTVAL INTO :NEW.id_personnel FROM dual;
END;
/

CREATE OR REPLACE TRIGGER trg_vehicule_bi
BEFORE INSERT ON vehicule
FOR EACH ROW
WHEN (NEW.id_vehicule IS NULL)
BEGIN
    SELECT seq_vehicule.NEXTVAL INTO :NEW.id_vehicule FROM dual;
END;
/

CREATE OR REPLACE TRIGGER trg_mission_bi
BEFORE INSERT ON mission
FOR EACH ROW
WHEN (NEW.id_mission IS NULL)
BEGIN
    SELECT seq_mission.NEXTVAL INTO :NEW.id_mission FROM dual;
END;
/

-- ---------------------------------------------------------------------
-- 4. Donnees de test (pour verifier que tout fonctionne)
--    Comptes de test : mot de passe = Admin123 ; reponse secrete = tunis
--    admin@station.tn  -> Administrateur      rh@station.tn   -> Ressources humaines
--    sami@station.tn   -> Chef de garde       ahmed@station.tn -> Pompier
-- ---------------------------------------------------------------------
INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, mot_de_passe, question_secrete, reponse_secrete, disponibilite, role, code_badge)
VALUES ('Ben Ali', 'Ahmed', 'Sergent', 'Intervention', '20123456', 'ahmed@station.tn',
        '3b612c75a7b5048a435fb6ec81e52ff92d6d795a8b5a9c17070f6a63c97a53b2', 'Quelle est votre ville de naissance ?', '8a61db0590ce9ed7ae779dc39aaff2aece6bb0eb490e159ff44f4c7aa8e50b0c', 'Disponible', 'Pompier', '001');
INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, mot_de_passe, question_secrete, reponse_secrete, disponibilite, role, code_badge)
VALUES ('Trabelsi', 'Sami', 'Lieutenant', 'Chef de garde', '22123456', 'sami@station.tn',
        '3b612c75a7b5048a435fb6ec81e52ff92d6d795a8b5a9c17070f6a63c97a53b2', 'Quelle est votre ville de naissance ?', '8a61db0590ce9ed7ae779dc39aaff2aece6bb0eb490e159ff44f4c7aa8e50b0c', 'Disponible', 'Chef de garde', '002');
INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, mot_de_passe, question_secrete, reponse_secrete, disponibilite, role, code_badge)
VALUES ('Gharbi', 'Nour', 'Capitaine', 'Administration', '25123456', 'rh@station.tn',
        '3b612c75a7b5048a435fb6ec81e52ff92d6d795a8b5a9c17070f6a63c97a53b2', 'Quelle est votre ville de naissance ?', '8a61db0590ce9ed7ae779dc39aaff2aece6bb0eb490e159ff44f4c7aa8e50b0c', 'Disponible', 'Ressources humaines', '003');
INSERT INTO personnel (nom, prenom, grade, poste, telephone, email, mot_de_passe, question_secrete, reponse_secrete, disponibilite, role, code_badge)
VALUES ('Mansour', 'Karim', 'Commandant', 'Administration', '29123456', 'admin@station.tn',
        '3b612c75a7b5048a435fb6ec81e52ff92d6d795a8b5a9c17070f6a63c97a53b2', 'Quelle est votre ville de naissance ?', '8a61db0590ce9ed7ae779dc39aaff2aece6bb0eb490e159ff44f4c7aa8e50b0c', 'Disponible', 'Administrateur', '004');

INSERT INTO vehicule (immatriculation, type_vehicule, modele, etat, disponibilite, date_maintenance)
VALUES ('123 TUN 4567', 'Camion-citerne', 'Renault Midlum', 'Operationnel', 'Disponible',
        TO_DATE('2026-12-01', 'YYYY-MM-DD'));
INSERT INTO vehicule (immatriculation, type_vehicule, modele, etat, disponibilite, date_maintenance)
VALUES ('456 TUN 8910', 'Ambulance', 'Mercedes Sprinter', 'Operationnel', 'Disponible',
        TO_DATE('2026-10-20', 'YYYY-MM-DD'));

-- Missions : chacune pointe vers un personnel (responsable) et un vehicule
INSERT INTO mission (intitule, type_intervention, lieu, date_mission, priorite, etat, description, id_personnel, id_vehicule)
VALUES ('Incendie entrepot', 'Incendie', 'Ben Arous', TO_DATE('2026-10-14', 'YYYY-MM-DD'),
        'Haute', 'En cours', 'Feu signale dans un entrepot industriel', 1, 1);
INSERT INTO mission (intitule, type_intervention, lieu, date_mission, priorite, etat, description, id_personnel, id_vehicule)
VALUES ('Secours routier', 'Secours', 'Tunis', TO_DATE('2026-10-15', 'YYYY-MM-DD'),
        'Moyenne', 'Planifiee', 'Accident de la route', 2, 2);

COMMIT;

-- ---------------------------------------------------------------------
-- 5. Verification
-- ---------------------------------------------------------------------
SELECT id_personnel, nom, prenom, role, code_badge, dernier_sens, disponibilite FROM personnel;
SELECT id_vehicule, immatriculation, type_vehicule FROM vehicule;
SELECT id_mission, intitule, id_personnel, id_vehicule FROM mission;

-- Exemple de jointure : qui est responsable de quelle mission, avec quel vehicule ?
SELECT m.intitule, p.nom, p.prenom, p.role, v.immatriculation
FROM   mission m
LEFT JOIN personnel p ON p.id_personnel = m.id_personnel
LEFT JOIN vehicule  v ON v.id_vehicule  = m.id_vehicule;
