#ifndef CAN_H
#define CAN_H

#include "refmux.h"

class CAN
{
public:
    void configurerBus();

    void envoyerMsgPeriodique
        (unsigned short position,
         unsigned long identifiant,
         unsigned long periode,
         const unsigned char donnees[],
         unsigned short longueur);

    void recevoirMsg();
    void fermerComCarte();
    CAN();
};

#endif // CAN_H
