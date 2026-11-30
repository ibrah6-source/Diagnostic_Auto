#include "can.h"
#include <QDebug>

CAN::CAN()
{
}

void CAN::configurerBus()
{
    tMuxStatus Status;
    unsigned short wCard = 0;
    unsigned short wBus = 0;
    tCanOper hCanOper = {};
    hCanOper.eCanOperMode = CAN_OPER_ANA_FIFO;
    hCanOper.wFifoSize = 0x200;
    Status = CanConfigOper(wCard, wBus, &hCanOper);
    qDebug() << "CanConfigOper Status :" << Status;

    if (Status != STATUS_OK)
        return;

    //Configuration des Paramètres de CAN
    tCanParam hCanParam = {};
    hCanParam.dwFiltIdent = 0x000;
    hCanParam.eTypeId = CAN_ID_STD;
    hCanParam.dwFiltMask = 0x000;
    hCanParam.eAckEnable = CAN_TRUE;
    hCanParam.wSpecialModes = 0x000;

    Status = CanConfigParam(wCard, wBus, &hCanParam);
    qDebug() << "CanConfigParam Status :" << Status;

    if (Status != STATUS_OK)
        return;

    // Configuration du bus a 125 kBits/s
    tCanBus hCanBus = {};
    hCanBus.wBRP = 4;
    hCanBus.wTSEG1 = 12;
    hCanBus.wTSEG2 = 3;
    hCanBus.wSJW = 1;
    hCanBus.wSPL = 1;

    Status = CanConfigBus(wCard, wBus, &hCanBus);
    qDebug() << "CanConfigBus Status :" << Status;

    if (Status != STATUS_OK)
        return;

    //Configuration CAN
    Status = CanConfigTransceiverHS(
        wCard, wBus, CAN_SLOPE_HIGH_SPEED);

    qDebug() << "CanConfigTransceiverHS Status :" << Status;

    if (Status != STATUS_OK)
        return;

    //Démarrage de la communication CAN
    Status = CanActivate(wCard, wBus);
    qDebug() << "CanActivate Status :" << Status;

    if (Status != STATUS_OK)
        return;

    tCanMsg hCanMsg;
    hCanMsg.wHandleMsg = 0;
    hCanMsg.dwIdent = 0x000;
    hCanMsg.eTypeId = CAN_ID_STD;
    hCanMsg.dwMask = 0x000;
    hCanMsg.eService = CAN_SVC_TRANSMIT_DATA;
    hCanMsg.lPeriod = 100;
    hCanMsg.dwReserved1 = 0x000;
    hCanMsg.dwReserved2 = 0x000;
    hCanMsg.wDataLen = 0x0000;
    hCanMsg.bData[0] = 0x0000;
    Status = CanConfigPeriodic(wCard, wBus, 0, 1, &hCanMsg);
    qDebug() << "CanConfigPeriodic Status :" << Status;
}

void CAN::envoyerMsgPeriodique(
    unsigned short position,
    unsigned long identifiant,
    unsigned long periode,
    const unsigned char donnees[],
    unsigned short longueur)
{
    tMuxStatus Status;

    unsigned short wCard = 0;
    unsigned short wBus = 0;

    if (identifiant > 0x7FF || longueur > 8 ||
        (longueur > 0 && donnees == nullptr))
    {
        qDebug() << "Parametres CAN invalides";
        return;
    }

    tCanMsg hCanMsg = {};
    hCanMsg.dwIdent = identifiant;
    hCanMsg.eTypeId = CAN_ID_STD;
    hCanMsg.eService = CAN_SVC_TRANSMIT_DATA;
    hCanMsg.lPeriod = periode;
    hCanMsg.wDataLen = longueur;

    for (unsigned short i = 0; i < longueur; i++)
    {
        hCanMsg.bData[i] = donnees[i];
    }

    Status = CanConfigPeriodic(wCard, wBus, position, 1, &hCanMsg);

    qDebug() << "CanConfigPeriodic Status :" << Status;
}

void CAN::recevoirMsg()
{
    unsigned short wCard = 0;
    unsigned short wBus = 0;
    tCanEvent hCanEvent = {};
    tMuxStatus Status = CanGetEvent(wCard, wBus, &hCanEvent);

    if (Status != STATUS_OK)
    {
        qDebug() << "CanGetEvent Status :" << Status;
        return;
    }

    if (hCanEvent.eTypeEvent == EVENT_CAN_MSGRX)
    {
        QString donnees;

        for (unsigned short i = 0; i < hCanEvent.wDataLen && i < 8; i++)
        {
            donnees += QString("%1 ")
                           .arg(hCanEvent.bData[i], 2, 16, QChar('0'))
                           .toUpper();
        }

        qDebug() << "Trame CAN recue";
        qDebug() << "Identifiant :"
                 << QString::number(hCanEvent.dwIdent, 16).toUpper();
        qDebug() << "Donnees :" << donnees.trimmed();
    }
    else if (hCanEvent.eTypeEvent == EVENT_EMPTY)
    {
        qDebug() << "Aucune trame CAN recue";
    }
}

void CAN::fermerComCarte()
{
    tMuxStatus Status;
    unsigned short wCard = 0;
    unsigned short wBus = 0;
    Status = CanDeactivate(wCard, wBus);
    qDebug() << "CanDeactivate Status :" << Status;

    if (Status != STATUS_OK)
        return;

    Status = MuxClose(wCard);
    qDebug() << "MuxClose Status :" << Status;
}


