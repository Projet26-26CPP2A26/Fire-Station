/*
 * =====================================================================
 *  SMART FIRE STATION — ARDUINO UNO UNIQUE PARTAGE
 *  Module Véhicules (RFID RC522) + Module Personnel (Clavier 4x4)
 * =====================================================================
 *
 *  Un seul Arduino Uno + un seul cable USB (9600 bauds).
 *  Le seul fil deplace par rapport aux anciens schemas :
 *     Clavier R1 : D9  --->  A0   (car D9 est utilise par RC522 RST)
 *
 *  CABLAGE LECTEUR RFID-RC522 (Vehicules) :
 *     3.3V     -> 3.3V   (!!! JAMAIS EN 5V !!!)
 *     GND      -> GND
 *     RST      -> D9
 *     SDA / SS -> D10
 *     MOSI     -> D11
 *     MISO     -> D12
 *     SCK      -> D13
 *     IRQ      -> non connecte
 *
 *  CABLAGE CLAVIER MATRICIEL 4x4 (Personnel - Pointage) :
 *     Lignes   R1, R2, R3, R4 -> A0, D8, D7, D6
 *     Colonnes C1, C2, C3, C4 -> D5, D4, D3, D2
 *
 *  PROTOCOLE SERIE (9600 bauds, 1 ligne = '\n') :
 *     - Demarrage     : READY:SmartFireStation Arduino (RFID + Clavier 4x4) pret
 *     - Carte RFID    : UID:04A1B2C3          (module Vehicules)
 *     - Code badge    : ID:001                (module Personnel - touche '#')
 *     - Diagnostics   : DBG:... / ERR:...
 *
 *  BIBLIOTHEQUES A INSTALLER (Gestionnaire de bibliotheques Arduino IDE) :
 *     - MFRC522 by GithubCommunity (SPI est incluse avec arduino:avr)
 *     - Keypad  by Mark Stanley, Alexander Brevig
 */

#include <SPI.h>
#include <MFRC522.h>
#include <Keypad.h>

// ---------------------------------------------------------------------
//  Configuration commune
// ---------------------------------------------------------------------
const unsigned long BAUD_RATE = 9600;
const unsigned long RFID_POLL_INTERVAL_MS = 80; // non-bloquant (pas de delay())

// ---------------------------------------------------------------------
//  1) Lecteur RFID RC522 (Module Vehicules)
// ---------------------------------------------------------------------
#define SS_PIN  10
#define RST_PIN 9

MFRC522 mfrc522(SS_PIN, RST_PIN);
String dernierUid;
bool cartePresente = false;
unsigned long dernierPollRfidMs = 0;

String uidEnHex(const MFRC522::Uid &uid)
{
    String resultat;
    for (byte i = 0; i < uid.size; ++i) {
        if (uid.uidByte[i] < 0x10)
            resultat += '0';
        resultat += String(uid.uidByte[i], HEX);
    }
    resultat.toUpperCase();
    return resultat;
}

bool uidValide(const MFRC522::Uid &uid)
{
    if (uid.size < 4 || uid.size > 10)
        return false;

    for (byte i = 0; i < uid.size; ++i) {
        if (uid.uidByte[i] != 0)
            return true;
    }
    return false;
}

void gererRfid()
{
    const unsigned long maintenant = millis();
    if (maintenant - dernierPollRfidMs < RFID_POLL_INTERVAL_MS)
        return;
    dernierPollRfidMs = maintenant;

    if (!mfrc522.PICC_IsNewCardPresent()) {
        if (cartePresente) {
            cartePresente = false;
            Serial.println(F("DBG:Carte retiree"));
        }
        return;
    }

    if (!mfrc522.PICC_ReadCardSerial()) {
        Serial.println(F("ERR:READ_FAILED"));
        return;
    }

    const String uid = uidEnHex(mfrc522.uid);
    if (!uidValide(mfrc522.uid)) {
        Serial.println(F("ERR:INVALID_UID"));
    } else if (!cartePresente || uid != dernierUid) {
        Serial.print(F("UID:"));
        Serial.println(uid);
        dernierUid = uid;
        cartePresente = true;
    }

    mfrc522.PICC_HaltA();
}

// ---------------------------------------------------------------------
//  2) Clavier matriciel 4x4 (Module Personnel - Pointage)
//     R1 deplace de D9 -> A0 pour eviter le conflit avec RC522 RST (D9)
// ---------------------------------------------------------------------
const byte LIGNES = 4;
const byte COLONNES = 4;

char touches[LIGNES][COLONNES] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

byte brochesLignes[LIGNES]     = {A0, 8, 7, 6}; // R1..R4 (R1 sur A0 !)
byte brochesColonnes[COLONNES] = {5, 4, 3, 2};  // C1..C4

Keypad clavier = Keypad(makeKeymap(touches), brochesLignes, brochesColonnes, LIGNES, COLONNES);

const byte LONGUEUR_MAX_ID = 6;
char idSaisi[LONGUEUR_MAX_ID + 1];
byte longueur = 0;

void reinitialiserSaisie()
{
    longueur = 0;
    idSaisi[0] = '\0';
}

void gererClavier()
{
    const char touche = clavier.getKey();
    if (touche == NO_KEY)
        return;

    if (touche >= '0' && touche <= '9') {
        if (longueur < LONGUEUR_MAX_ID) {
            idSaisi[longueur] = touche;
            longueur++;
            idSaisi[longueur] = '\0';
        }
    } else if (touche == '*') {
        reinitialiserSaisie();
    } else if (touche == '#') {
        if (longueur >= 1 && longueur <= LONGUEUR_MAX_ID) {
            Serial.print(F("ID:"));
            Serial.print(idSaisi);
            Serial.print('\n');
        }
        reinitialiserSaisie();
    }
}

// ---------------------------------------------------------------------
//  setup() / loop()
// ---------------------------------------------------------------------
void setup()
{
    Serial.begin(BAUD_RATE);
    while (!Serial) {
        ;
    }

    reinitialiserSaisie();
    SPI.begin();
    mfrc522.PCD_Init();

    Serial.println(F("READY:SmartFireStation Arduino (RFID RC522 + Clavier 4x4) pret"));
    Serial.println(F("DBG:Baudrate=9600 | RFID: RST=D9 SDA=D10 MOSI=D11 MISO=D12 SCK=D13"));
    Serial.println(F("DBG:Clavier 4x4: R1=A0 R2=D8 R3=D7 R4=D6 | C1=D5 C2=D4 C3=D3 C4=D2"));
}

void loop()
{
    // Non-bloquant : le clavier et le RFID fonctionnent en meme temps
    gererClavier();
    gererRfid();
}
