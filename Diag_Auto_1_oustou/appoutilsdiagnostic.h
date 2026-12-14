#ifndef APPOUTILSDIAGNOSTIC_H
#define APPOUTILSDIAGNOSTIC_H

#include <QObject>
#include <QStringList>
#include <QLibrary>
#include "refmux.h"
#include <QTimer>

class AppOutilsDiagnostic : public QObject
{
    Q_OBJECT
public:
    explicit AppOutilsDiagnostic(QObject *parent = nullptr);
    ~AppOutilsDiagnostic();

    QStringList rechercherCartes();
    bool ouvrirEtConfigurerCom(unsigned short numCarte);
    void envoyerTramesInitPSA();
    void fermerCom();

    // Commandes du banc de test combiné
    void setEtatDemarrage(int etat); // 0: Off, 1: Contact, 2: Démarré
    void setTousVoyants(bool allumer);
    void setVoyantUnitaire(unsigned long trameId, int octet, int bit, bool actif);
    void setAiguilles(int rpm, int vitesseKmh, int jaugeEssencePct, int tempEauDeg);
    void setRapportBVA(int rapportBVA);
    void setRetroeclairage(int intensitePct, bool feuxPosition);

private:
    QLibrary *libMux = nullptr;
    unsigned short wCard = 0;
    unsigned short wBus = 0;
    bool estOuvert = false;

    // Buffers dynamiques des 6 trames cycliques PSA (100 ms)
    unsigned char data0F6[8] = { 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    unsigned char data036[8] = { 0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA0 };
    unsigned char data168[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    unsigned char data128[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00 };
    unsigned char data0B6[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    unsigned char data161[8] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
};

#endif // APPOUTILSDIAGNOSTIC_H
