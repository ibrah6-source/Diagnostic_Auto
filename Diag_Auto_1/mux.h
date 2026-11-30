#ifndef MUX_H
#define MUX_H
#include <QLibrary>

class MUX {

private:
    QLibrary maDll;
public:
    MUX();
    ~MUX();

    int rechercherCartes();
    int initDriverCarte();
    int fermerComCarte();
};

#endif // MUX_H
