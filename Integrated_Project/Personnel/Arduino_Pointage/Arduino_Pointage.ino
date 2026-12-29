/*
 * BORNE DE POINTAGE - Arduino Uno + clavier matriciel 4x4
 *
 * Principe : l'agent tape son code badge (1 a 6 chiffres) puis '#',
 * l'Arduino envoie au PC la ligne "ID:<code>\n" (exemple : "ID:015\n")
 * a 9600 bauds. Le PC (Qt) retrouve l'agent et enregistre l'entree
 * ou la sortie dans Oracle.
 *
 * Cablage (compatible avec le cablage partage Arduino_SmartFireStation) :
 *           lignes R1..R4   -> A0, D8, D7, D6  (R1 sur A0 car D9 = RC522 RST)
 *           colonnes C1..C4 -> D5, D4, D3, D2
 */

#include <Keypad.h>          // bibliotheque qui lit le clavier matriciel

// Le clavier 4x4 a 4 lignes et 4 colonnes.
const byte LIGNES = 4;       // nombre de lignes du clavier
const byte COLONNES = 4;     // nombre de colonnes du clavier

// Chaque case = la touche qui se trouve a cet endroit du clavier physique.
char touches[LIGNES][COLONNES] = {
    {'1', '2', '3', 'A'},    // premiere ligne du clavier
    {'4', '5', '6', 'B'},    // deuxieme ligne
    {'7', '8', '9', 'C'},    // troisieme ligne
    {'*', '0', '#', 'D'}     // quatrieme ligne (* = effacer, # = valider)
};

// Branchement physique des broches de l'Arduino (R1 sur A0 pour liberer D9 au RC522).
byte brochesLignes[LIGNES]     = {A0, 8, 7, 6};  // lignes R1..R4 -> A0, D8, D7, D6
byte brochesColonnes[COLONNES] = {5, 4, 3, 2};   // colonnes C1..C4 -> D5, D4, D3, D2

// On cree le clavier avec sa disposition de touches et ses broches.
Keypad clavier = Keypad(makeKeymap(touches), brochesLignes, brochesColonnes, LIGNES, COLONNES);

// Memoire de la saisie en cours : 6 chiffres max + le caractere de fin.
const byte LONGUEUR_MAX_ID = 6;       // un code badge = 1 a 6 chiffres
char idSaisi[LONGUEUR_MAX_ID + 1];    // le code tape (ex : "015")
byte longueur = 0;                    // nombre de chiffres deja tapes

// Vide la saisie pour recommencer a zero.
void reinitialiserSaisie()
{
    longueur = 0;          // aucun chiffre tape
    idSaisi[0] = '\0';     // chaine vide (fin de texte)
}

// setup() s'execute UNE seule fois au demarrage de l'Arduino.
void setup()
{
    Serial.begin(9600);    // ouvre la liaison USB a 9600 bauds (meme vitesse que Qt)
    reinitialiserSaisie(); // on demarre avec une saisie vide
}

// loop() tourne en boucle SANS ARRET tant que l'Arduino est alimente.
void loop()
{
    char touche = clavier.getKey();   // lit la touche appuyee (ou NO_KEY)

    if (touche == NO_KEY) {
        return;                       // aucune touche appuyee : on ne fait rien
    }

    if (touche >= '0' && touche <= '9') {
        // C'est un chiffre : on l'ajoute si on a encore de la place.
        if (longueur < LONGUEUR_MAX_ID) {
            idSaisi[longueur] = touche;   // on range le chiffre dans le code
            longueur++;                   // un chiffre de plus dans la saisie
            idSaisi[longueur] = '\0';     // on termine la chaine de texte
        }
    }
    else if (touche == '*') {
        reinitialiserSaisie();   // '*' efface tout ce qui est tape
    }
    else if (touche == '#') {
        // '#' valide : on envoie le code au PC sous la forme "ID:015\n".
        if (longueur >= 1 && longueur <= LONGUEUR_MAX_ID) {
            Serial.print("ID:");         // mot-cle reconnu par l'application Qt
            Serial.print(idSaisi);       // le code tape (ex : 015)
            Serial.print('\n');          // fin de ligne = fin du message
        }
        reinitialiserSaisie();           // pret pour la personne suivante
    }
    // Les touches A, B, C, D ne servent pas : on les ignore.
}
