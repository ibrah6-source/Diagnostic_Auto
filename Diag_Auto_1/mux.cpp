#include "mux.h"
#include <QLibrary>
#include <QDebug>

MUX::MUX() {
    maDll.setFileName("muxdll");
}

MUX::~MUX() {
    fermerComCarte();
}

int MUX::rechercherCartes() {
    if (!maDll.load()) return -1;

    typedef int (*Func)();
    Func f = (Func) maDll.resolve("MuxPciCountCard");

    return f ? f() : -2;
}

int MUX::initDriverCarte() {
    if (!maDll.isLoaded() && !maDll.load()) return -1;

    typedef int (*Func)();
    Func f = (Func) maDll.resolve("MuxOpen");

    return f ? f() : -2;
}

int MUX::fermerComCarte() {
    if (!maDll.isLoaded()) return 0;

    typedef int (*Func)();
    Func f = (Func) maDll.resolve("MuxClose");

    if (f) {
        f();
        return 1;
    }
    return -1;
}
