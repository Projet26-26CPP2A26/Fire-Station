# Arduino RFID RC522 — Smart Fire Station

## Materiel

- Arduino Uno
- Lecteur RFID-RC522 V2.0 (MFRC522)
- Cartes/tags RFID compatibles 13,56 MHz
- Cables jumper

## Cablage RC522 -> Arduino Uno

| Broche RC522 | Broche Arduino | Remarque |
|---|---|---|
| SDA / SS / CS | D10 | Selection SPI |
| SCK | D13 | Horloge SPI |
| MOSI | D11 | Donnees vers le lecteur |
| MISO | D12 | Donnees depuis le lecteur |
| IRQ | Non connecte | Non utilise |
| GND | GND | Masse commune |
| RST | D9 | Reinitialisation du lecteur |
| 3.3V | 3.3V | **Ne pas alimenter le RC522 en 5 V** |

Les broches SPI (`D10` a `D13`) et `RST=D9` sont fixees dans `Arduino_RFID.ino`.

## Bibliotheques

Dans Arduino IDE 2.3.11 :

1. Ouvrir **Gestionnaire de bibliotheques**.
2. Installer **MFRC522 by GithubCommunity** (version 1.4.12 utilisee pour la compilation).
3. Installer **SPI** si elle n'est pas deja fournie avec le package Arduino AVR.
4. Verifier le package **arduino:avr** pour la carte **Arduino Uno**.

## Televerser

1. Connecter l'Arduino Uno en USB.
2. Ouvrir `Arduino_RFID/Arduino_RFID.ino`.
3. Choisir **Outils > Type de carte > Arduino Uno**.
4. Choisir le port COM correspondant a l'Arduino dans **Outils > Port**.
5. Cliquer **Televerser**.
6. Ouvrir le moniteur serie a **9600 bauds**.

Au demarrage, le moniteur doit afficher `READY:Arduino RFID RC522 pret`.

## Protocole serie

L'Arduino envoie une ligne par carte detectee :

```text
UID:04A1B2C3
```

Autres messages :

```text
READY:Arduino RFID RC522 pret
DBG:Carte retiree
ERR:INVALID_UID
ERR:READ_FAILED
```

- L'UID est en hexadecimal majuscule, sans espace, `:` ni `-`.
- L'Arduino ne contient **aucune liste blanche** : il transmet les UID valides.
- Qt consulte `RFID_VEHICULE` dans Oracle. Une carte absente de cette table produit `CARTE INCONNUE`.
- Tant que la meme carte reste devant le lecteur, l'Arduino n'envoie qu'un seul `UID:`.
- Retirer la carte remet la detection a zero. Qt ajoute aussi un anti-rebond de 2 secondes.
- UID d'exemple pour les tests sans carte : `04A1B2C3` et `04D4E5F6`. Ce ne sont pas des autorisations.

## Tests avec le materiel

1. Verifier que `READY:` apparait au demarrage.
2. Approcher une carte : une seule ligne `UID:` doit apparaitre.
3. Laisser la carte en place : aucune repetition ne doit apparaitre.
4. Retirer puis reapprocher la carte : un nouveau `UID:` doit apparaitre.
5. Dans Qt, associer cette carte a un vehicule.
6. Scanner le vehicule `Disponible` : il doit passer a `En mission`.
7. Retirer puis rescanner : il doit revenir a `Disponible`.
8. Scanner une carte non associee : Qt doit afficher `CARTE INCONNUE`, sans modifier Oracle.

## Depannage

- **Aucun `READY:`** : verifier le port COM, le baudrate (9600), le televersement et l'alimentation USB.
- **`ERR:READ_FAILED` en boucle** : verifier les broches SPI, `RST=D9`, `SDA=D10` et la masse commune.
- **Lecteur non detecte** : verifier que le RC522 est alimente en **3,3 V**, pas en 5 V.
- **UID incoherent** : verifier le cablage et utiliser une carte 13,56 MHz compatible MIFARE.
