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

private:
    QLibrary *libMux = nullptr;
    unsigned short wCard = 0;
    unsigned short wBus = 0;
    bool estOuvert = false;
};

#endif // APPOUTILSDIAGNOSTIC_H
