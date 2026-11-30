#include "appoutilsdiagnostic.h"
#include <cstring>
#include <QDebug>
#include <QThread>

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

    if (!libMux->isLoaded() && !libMux->load()) {
        listeCartes.append("Erreur : MuxDLL.dll manquante dans le dossier debug !");
        return listeCartes;
    }

    unsigned long nbCartes = 0;
    if (MuxCountCards(&nbCartes) != STATUS_OK || nbCartes == 0) {
        return listeCartes;
    }

    for (unsigned long i = 0; i < nbCartes; ++i) {
        unsigned short numCarte = static_cast<unsigned short>(i);
        tMuxInformations infos;
        std::memset(&infos, 0, sizeof(infos));

        // 1. Initialisation des structures internes de la carte avant interrogation
        MuxInit(numCarte);
        tMuxStatus st = MuxGetInformations(numCarte, &infos);

        // 2. Si le driver exige une ouverture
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

        // 3. Récupération du numéro de série (1131, 107, 1116...)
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
    if (estOuvert) {
        fermerCom();
    }

    wCard = numCarte;
    wBus  = 0;

    auto afficherErreurMux = [](const QString &etape, tMuxStatus st) {
        char *errStr = nullptr;
        MuxGetLastErrorString(&errStr);
        qDebug() << "[ERREUR MuxDLL]" << etape
                 << "| Code =" << st
                 << "| Detail =" << (errStr ? errStr : "aucun");
    };

    // 1. Initialisation
    tMuxStatus st = MuxInit(wCard);
    if (st != STATUS_OK) {
        afficherErreurMux("MuxInit", st);
        return false;
    }

    // 2. Ouverture
    tMuxConfigMode cfgMode;
    cfgMode.eMuxMode = MODE_APPLI;
    cfgMode.wBusInterface = 0;
    st = MuxOpen(wCard, &cfgMode);
    if (st != STATUS_OK) {
        afficherErreurMux("MuxOpen", st);
        return false;
    }

    // 3. Mode FIFO
    tCanOper canOper;
    canOper.eCanOperMode = CAN_OPER_ANA_FIFO;
    canOper.wFifoSize = 256;
    st = CanConfigOper(wCard, wBus, &canOper);
    if (st != STATUS_OK) {
        afficherErreurMux("CanConfigOper", st);
        MuxClose(wCard);
        return false;
    }

    // 4. Configuration bus 125 kbit/s
    tCanBus canBus;
    canBus.wBRP   = 4;
    canBus.wTSEG1 = 11;
    canBus.wTSEG2 = 4;
    canBus.wSJW   = 1;
    canBus.wSPL   = 1;
    st = CanConfigBus(wCard, wBus, &canBus);
    if (st != STATUS_OK) {
        afficherErreurMux("CanConfigBus", st);
        MuxClose(wCard);
        return false;
    }
    // 5. Transceiver High-Speed (125 kbit/s)
    st = CanSelectTransceiverHS(wCard, wBus, CAN_HS);
    if (st != STATUS_OK) {
        afficherErreurMux("CanSelectTransceiverHS", st);
        MuxClose(wCard);
        return false;
    }

    // 6. Activation du bus CAN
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

    QTimer *timer = findChild<QTimer *>("timerPSA");
    if (!timer) {
        timer = new QTimer(this);
        timer->setObjectName("timerPSA");

        connect(timer, &QTimer::timeout, this, [this]() {
            if (!estOuvert) {
                return;
            }

            struct TramePSA {
                unsigned long id;
                unsigned short len;
                unsigned char data[8];
            };

            static const TramePSA tableTrames[6] = {
                { 0x0F6, 8, { 0x8E, 0x64, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00 } },
                { 0x036, 8, { 0x0E, 0x00, 0x00, 0x05, 0x01, 0x00, 0x00, 0xA0 } },
                { 0x168, 8, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
                { 0x128, 8, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
                { 0x0B6, 8, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
                { 0x161, 8, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } }
            };

            static int idxTrame = 0;
            const TramePSA &trame = tableTrames[idxTrame];

            tCanMsg msg;
            std::memset(&msg, 0, sizeof(msg));
            msg.eTypeId  = CAN_ID_STD;
            msg.eService = CAN_SVC_TRANSMIT_DATA;
            msg.dwIdent  = trame.id;
            msg.wDataLen = trame.len;
            std::memcpy(msg.bData, trame.data, trame.len);

            CanSendMsg(wCard, wBus, &msg);

            idxTrame = (idxTrame + 1) % 6;
        });
    }

    timer->start(16); // 1 trame toutes les 16 ms = cycle complet des 6 trames toutes les ~100 ms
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
