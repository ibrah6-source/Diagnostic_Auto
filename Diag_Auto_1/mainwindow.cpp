#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Outil Diagnostic PSA - MuxDLL");
    resize(480, 320);

    diag = new AppOutilsDiagnostic(this);

    // Création des composants de l'interface
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    comboCartes   = new QComboBox(this);
    btnRechercher = new QPushButton("1. Rechercher cartes", this);
    btnOuvrir     = new QPushButton("2. Ouvrir & Configurer", this);
    btnInit       = new QPushButton("3. Envoyer Init PSA", this);
    btnFermer     = new QPushButton("4. Fermer", this);

    btnOuvrir->setEnabled(false);
    btnInit->setEnabled(false);
    btnFermer->setEnabled(false);

    logText = new QTextEdit(this);
    logText->setReadOnly(true);

    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(comboCartes);
    topLayout->addWidget(btnRechercher);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(btnOuvrir);
    btnLayout->addWidget(btnInit);
    btnLayout->addWidget(btnFermer);

    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(btnLayout);
    mainLayout->addWidget(logText);

    // Connexions des boutons vers AppOutilsDiagnostic
    connect(btnRechercher, &QPushButton::clicked, this, [=]() {
        comboCartes->clear();
        QStringList cartes = diag->rechercherCartes();
        comboCartes->addItems(cartes);
        logText->append(QString("%1 carte(s) détectée(s).").arg(cartes.size()));
        btnOuvrir->setEnabled(!cartes.isEmpty());
    });

    connect(btnOuvrir, &QPushButton::clicked, this, [=]() {
        if (comboCartes->count() == 0) return;
        unsigned short idCarte = static_cast<unsigned short>(comboCartes->currentIndex());

        if (diag->ouvrirEtConfigurerCom(idCarte)) {
            logText->append(QString("Carte %1 ouverte et configurée en CAN 125 kbit/s.").arg(idCarte));
            btnOuvrir->setEnabled(false);
            btnInit->setEnabled(true);
            btnFermer->setEnabled(true);
        } else {
            logText->append("ERREUR lors de l'ouverture ou de la configuration CAN.");
        }
    });

    connect(btnInit, &QPushButton::clicked, this, [=]() {
        diag->envoyerTramesInitPSA();
        logText->append("Trames d'initialisation PSA envoyées (125 kbit/s) :");

    });

    connect(btnFermer, &QPushButton::clicked, this, [=]() {
        diag->fermerCom();
        logText->append("Communication fermée.");
        btnOuvrir->setEnabled(true);
        btnInit->setEnabled(false);
        btnFermer->setEnabled(false);
    });
}

MainWindow::~MainWindow()
{
}
