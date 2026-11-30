#include "appoutilsdiagnostic.h"
#include <cstring>
#include <QDebug>

AppOutilsDiagnostic::AppOutilsDiagnostic(QObject *parent)
    : QObject(parent), wCard(0), wBus(0), estOuvert(false)
{
    libMux = new QLibrary("MuxDLL", this);
    libMux->load();
}


AppOutilsDiagnostic::~AppOutilsDiagnostic()
{
    fermerCom();
}

QStringList AppOutilsDiagnostic::rechercherCartes()
{
    QStringList listeCartes;

    // Vérifie que MuxDLL.dll est bien présente dans le dossier de l'exécutable
    if (!libMux->isLoaded() && !libMux->load()) {
        listeCartes.append("Erreur : MuxDLL.dll manquante dans le dossier debug !");
        return listeCartes;
    }

    // Demande au driver le nombre de boîtiers USB-MUX connectés
    unsigned long nbCartes = 0;
    if (MuxCountCards(&nbCartes) != STATUS_OK || nbCartes == 0) {
        return listeCartes;
    }

    // Parcourt chaque interface détectée pour lire ses informations
    for (unsigned long i = 0; i < nbCartes; ++i) {
        unsigned short numCarte = static_cast<unsigned short>(i);
        tMuxInformations infos;
        std::memset(&infos, 0, sizeof(infos));

        // 1. Initialise les structures internes du driver pour cette carte
        MuxInit(numCarte);
        tMuxStatus st = MuxGetInformations(numCarte, &infos);

        // 2. Certains firmwares nécessitent une ouverture temporaire pour lire le numéro de série
        if (st != STATUS_OK || infos.szSerialNumber[0] == '\0') {
            tMuxConfigMode cfg;
            std::memset(&cfg, 0, sizeof(cfg));
            cfg.eMuxMode = MODE_APPLI;
            cfg.wBusInterface = 0;

            if (MuxOpen(numCarte, &cfg) == STATUS_OK) {
                st = MuxGetInformations(numCarte, &infos);
                MuxClose(numCarte);
            }
        }

        // 3. Formate la chaîne affichée dans la liste déroulante de l'IHM
        QString numSerie = QString::fromLatin1(infos.szSerialNumber).trimmed();
        if (st == STATUS_OK && !numSerie.isEmpty()) {
            listeCartes.append(QString("%1 - Interface USB-MUX - %2").arg(i).arg(numSerie));
        } else {
            listeCartes.append(QString("%1 - Interface USB-MUX (occupée)").arg(i));
        }
    }

    return listeCartes;
}


bool AppOutilsDiagnostic::ouvrirEtConfigurerCom(unsigned short numCarte)
{
    // Si une communication était déjà active, on la ferme proprement avant de réouvrir
    if (estOuvert) {
        fermerCom();
    }

    wCard = numCarte;
    wBus  = 0;

    // Fonction lambda utilitaire pour afficher les codes d'erreur MuxDLL dans la console Qt
    auto afficherErreurMux = [](const QString &etape, tMuxStatus st) {
        char *errStr = nullptr;
        MuxGetLastErrorString(&errStr);
        qDebug() << "[ERREUR MuxDLL]" << etape
                 << "| Code =" << st
                 << "| Detail =" << (errStr ? errStr : "aucun");
    };

    // Étape 1 : Initialisation logicielle de la carte
    tMuxStatus st = MuxInit(wCard);
    if (st != STATUS_OK) {
        afficherErreurMux("MuxInit", st);
        return false;
    }

    // Étape 2 : Ouverture de la carte en mode application standard
    tMuxConfigMode cfgMode;
    cfgMode.eMuxMode = MODE_APPLI;
    cfgMode.wBusInterface = 0;
    st = MuxOpen(wCard, &cfgMode);
    if (st != STATUS_OK) {
        afficherErreurMux("MuxOpen", st);
        return false;
    }

    // Étape 3 : Configuration du mode opératoire en FIFO (file d'attentes)
    tCanOper canOper;
    canOper.eCanOperMode = CAN_OPER_ANA_FIFO;
    canOper.wFifoSize = 256;
    st = CanConfigOper(wCard, wBus, &canOper);
    if (st != STATUS_OK) {
        afficherErreurMux("CanConfigOper", st);
        MuxClose(wCard);
        return false;
    }

    // Étape 4 : Configuration du Bit Timing pour 125 kbit/s
    tCanBus canBus;
    canBus.wBRP   = 4;
    canBus.wTSEG1 = 12;
    canBus.wTSEG2 = 3;
    canBus.wSJW   = 1;
    canBus.wSPL   = 1;
    st = CanConfigBus(wCard, wBus, &canBus);
    if (st != STATUS_OK) {
        afficherErreurMux("CanConfigBus", st);
        MuxClose(wCard);
        return false;
    }

    // Étape 5 : Basculement de l'interface physique sur le transceiver Low Speed
    // Indispensable pour dialoguer avec le bus CAN Carrosserie (CAN LS) du combiné PSA
    st = CanSelectTransceiverHS(wCard, wBus, static_cast<tCanType>(0));
    if (st != STATUS_OK) {
        afficherErreurMux("CanSelectTransceiverHS(LS)", st);
        MuxClose(wCard);
        return false;
    }
    CanConfigTransceiverLS(wCard, wBus, 1, 1, 0);
    CanConfigTerminationLS(wCard, wBus, 1);

    // Étape 6 : Activation effective du contrôleur CAN sur le bus
    st = CanActivate(wCard, wBus);
    if (st != STATUS_OK) {
        afficherErreurMux("CanActivate", st);
        MuxClose(wCard);
        return false;
    }

    estOuvert = true;
    return true;
}


void AppOutilsDiagnostic::envoyerTramesInitPSA()
{
    if (!estOuvert) {
        return;
    }

    // Si le véhicule est encore à l'état "Éteint", on force la mise du contact
    if (data0F6[0] == 0x00) {
        setEtatDemarrage(1);
    }

    // Recherche ou création d'un QTimer nommé "timerPSA"
    QTimer *timer = findChild<QTimer *>("timerPSA");
    if (!timer) {
        timer = new QTimer(this);
        timer->setObjectName("timerPSA");

        // À chaque tick du timer (16 ms), on envoie la trame suivante dans la table
        connect(timer, &QTimer::timeout, this, [this]() {
            if (!estOuvert) {
                return;
            }

            struct TramePSA {
                unsigned long id;
                unsigned char *data;
            };

            // Table des 6 identifiants CAN attendus par le combiné
            const TramePSA tableTrames[6] = {
                { 0x0F6, data0F6 },
                { 0x036, data036 },
                { 0x168, data168 },
                { 0x128, data128 },
                { 0x0B6, data0B6 },
                { 0x161, data161 }
            };

            static int idxTrame = 0;
            const TramePSA &trame = tableTrames[idxTrame];

            // Préparation de la structure de message MuxDLL
            tCanMsg msg;
            std::memset(&msg, 0, sizeof(msg));
            msg.eTypeId  = CAN_ID_STD;            // Identifiant standard 11 bits
            msg.eService = CAN_SVC_TRANSMIT_DATA; // Trame de données (pas une requête RTR)
            msg.dwIdent  = trame.id;
            msg.wDataLen = 8;                     // Longueur fixe de 8 octets
            std::memcpy(msg.bData, trame.data, 8);

            // Envoi immédiat sur le bus CAN
            CanSendMsg(wCard, wBus, &msg);

            // Passage à la trame suivante (boucle modulo 6)
            idxTrame = (idxTrame + 1) % 6;
        });
    }

    timer->start(16); //
}

void AppOutilsDiagnostic::setEtatDemarrage(int etat)
{
    if (etat == 0) {
        // État 0 : Véhicule éteint -> mise en veille du combiné
        data0F6[0] = 0x00;
        data036[3] &= 0x0F; // Conserve uniquement le réglage d'intensité lumineuse
        data036[4] = 0x00;
    } else if (etat == 1) {
        // État 1 : Contact mis  -> réveil de l'électronique et des écrans
        data0F6[0] = 0xC8;
        data036[3] = (data036[3] & 0x0F) | 0x30; // Bits hauts = activation du panel
        data036[4] = 0x01;                       // Mode de fonctionnement normal
    } else if (etat == 2) {
        // État 2 : Moteur démarré -> information alternateur actif
        data0F6[0] = 0xCA;
        data036[3] = (data036[3] & 0x0F) | 0x30;
        data036[4] = 0x01;
    }
}
void AppOutilsDiagnostic::setTousVoyants(bool allumer)
{
    if (allumer) {
        // Trame 0x128 :
        // Octet 0 : Ceinture conducteur (bit 6) + Frein à main (5) + Réserve (4) + Préchauffage (3) -> 0x78
        data128[0] = 0x78;
        // Octet 1 : Service (7) + STOP (6) + Ceinture 2 / Passager (4) + ABS (1) -> 0xD2
        data128[1] = 0xD2;
        // Octet 2 : ESP inhibé (4) + ASR inhibé (3) + Warning (1) -> 0x1A
        data128[2] = 0x1A;
        // Octet 3 : Pied sur frein (bit 0) -> 0x01
        data128[3] = 0x01;
        // Octet 4 : Tous les feux + Clignotants G/D -> 0xFE
        data128[4] = 0xFE;
        // Octet 5 : Maintien combiné actif -> 0x80
        data128[5] = 0x80;

        // Trame 0x168 :
        data168[0] = 0xC0; // Alerte T° huile (bit 7) + Alerte T° eau (bit 6)
        data168[2] = 0x10; // Ceinture 2 (variante combiné phase 2, bit 4)
        data168[3] = 0xF8; // Défauts niveau liquide, suspension, ABS, ASR, BV
        data168[4] = 0x3E; // Airbag conducteur (bit 5) + Airbag passager (4) + Antipollution (3) + Batterie (2) + Défaut (1)
        data168[5] = 0x01; // Défaut moteur (bit 0)
    } else {
        data128[0] = 0x00;
        data128[1] = 0x00;
        data128[2] = 0x00;
        data128[3] = 0x00;
        data128[4] = 0x00;
        data128[5] = 0x80;

        std::memset(data168, 0, 8);
    }
}

void AppOutilsDiagnostic::setVoyantUnitaire(unsigned long trameId, int octet, int bit, bool actif)
{
    if (octet < 0 || octet > 7 || bit < 0 || bit > 7) return;

    // Sélectionne le buffer correspondant à l'identifiant CAN
    unsigned char *cible = nullptr;
    if (trameId == 0x128) {
        cible = data128;
    } else if (trameId == 0x168) {
        cible = data168;
    } else {
        return;
    }

    if (actif) {
        // Opération OU logique (|=) pour passer uniquement le bit ciblé à 1
        cible[octet] |= static_cast<unsigned char>(1 << bit);
    } else {
        // Opération ET logique avec complément (~) pour passer uniquement le bit ciblé à 0
        cible[octet] &= static_cast<unsigned char>(~(1 << bit));
    }

    // Sécurité : garantit que le bit 7 de l'octet 5 de 0x128 reste toujours à 1
    data128[5] |= 0x80;
}


void AppOutilsDiagnostic::setAiguilles(int rpm, int vitesseKmh, int jaugeEssencePct, int tempEauDeg)
{
    // 1. Compte-tours (0x0B6 )
    unsigned short rawRpm = static_cast<unsigned short>(rpm * 8);
    data0B6[0] = (rawRpm >> 8) & 0xFF; // Octet de poids fort (MSB)
    data0B6[1] = rawRpm & 0xFF;        // Octet de poids faible (LSB)

    // 2. Compteur de vitesse (0x0B6 )
    unsigned short rawVit = static_cast<unsigned short>(vitesseKmh * 100);
    data0B6[2] = (rawVit >> 8) & 0xFF; // Octet de poids fort (MSB)
    data0B6[3] = rawVit & 0xFF;        // Octet de poids faible (LSB)

    // 3. Température d'eau (0x0F6)
    data0F6[1] = static_cast<unsigned char>(tempEauDeg + 40);

    // 4. Jauge à carburant (0x161 )
    data161[3] = static_cast<unsigned char>(jaugeEssencePct);
}


void AppOutilsDiagnostic::setRapportBVA(int rapportBVA)
{
    data128[6] = static_cast<unsigned char>((rapportBVA & 0x0F) << 4);
}

void AppOutilsDiagnostic::setRetroeclairage(int intensitePct, bool feuxPosition)
{
    // Convertit le pourcentage
    unsigned char niveau = static_cast<unsigned char>((intensitePct * 15) / 100);
    data036[3] = (data036[3] & 0xF0) | (niveau & 0x0F);

    // Le combiné passe en éclairage nocturne lorsque le bit 7 (feux de position) de 0x128[4] est à 1
    if (feuxPosition && intensitePct > 0) {
        data128[4] |= 0x80;
    } else {
        data128[4] &= ~0x80;
    }
}


void AppOutilsDiagnostic::fermerCom()
{
    if (QTimer *timer = findChild<QTimer *>("timerPSA")) {
        timer->stop();
    }

    if (estOuvert) {
        CanDeactivate(wCard, wBus);
        MuxClose(wCard);
        estOuvert = false;
    }
}
