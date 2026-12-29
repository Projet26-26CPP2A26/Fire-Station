#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10
#define RST_PIN 9

const unsigned long BAUD_RATE = 9600;
const unsigned long SCAN_DELAY_MS = 80;

// Exemple uniquement : les vraies cartes seront associees dans Oracle via Qt.
#define UID_PLACEHOLDER_1 "04A1B2C3"
#define UID_PLACEHOLDER_2 "04D4E5F6"

MFRC522 mfrc522(SS_PIN, RST_PIN);
String dernierUid;
bool cartePresente = false;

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

    bool auMoinsUnOctetNonNul = false;
    for (byte i = 0; i < uid.size; ++i) {
        if (uid.uidByte[i] != 0)
            auMoinsUnOctetNonNul = true;
    }
    return auMoinsUnOctetNonNul;
}

void setup()
{
    Serial.begin(BAUD_RATE);
    while (!Serial) {
        ;
    }
    SPI.begin();
    mfrc522.PCD_Init();
    Serial.println(F("READY:Arduino RFID RC522 pret"));
    Serial.print(F("DBG:Baudrate="));
    Serial.println(BAUD_RATE);
    Serial.print(F("DBG:UID placeholder 1=" UID_PLACEHOLDER_1));
    Serial.print(F(" | placeholder 2=" UID_PLACEHOLDER_2 "\n"));
    Serial.println(F("DBG:Scannez une carte. Oracle reste la source de verite."));
}

void loop()
{
    if (!mfrc522.PICC_IsNewCardPresent()) {
        if (cartePresente) {
            cartePresente = false;
            Serial.println(F("DBG:Carte retiree"));
        }
        delay(SCAN_DELAY_MS);
        return;
    }

    if (!mfrc522.PICC_ReadCardSerial()) {
        Serial.println(F("ERR:READ_FAILED"));
        delay(SCAN_DELAY_MS);
        return;
    }

    const String uid = uidEnHex(mfrc522.uid);
    if (!uidValide(mfrc522.uid)) {
        Serial.println(F("ERR:INVALID_UID"));
    } else if (!cartePresente || uid != dernierUid) {
        // Une seule ligne UID par presence de carte : pas deliste blanche ici.
        Serial.print(F("UID:"));
        Serial.println(uid);
        dernierUid = uid;
        cartePresente = true;
    }

    mfrc522.PICC_HaltA();
    delay(SCAN_DELAY_MS);
}
