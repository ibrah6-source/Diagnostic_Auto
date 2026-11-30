#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QGridLayout>
#include <QStringList>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Banc de Test Combiné PSA - MuxDLL (CAN LS 125 kbit/s)");
    resize(840, 740);

    // Création de l'objet métier gérant la carte USB-MUX
    diag = new AppOutilsDiagnostic(this);

    // Widget central et mise en page verticale principale
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);


    // 1. GROUPE CONNEXION INTERFACE USB-MUX
    QGroupBox *grpConn = new QGroupBox("1. Connexion Interface USB-MUX (CAN Low Speed 125 kb/s)", this);
    QVBoxLayout *connVLayout = new QVBoxLayout(grpConn);

    comboCartes   = new QComboBox(this);
    btnRechercher = new QPushButton("1. Rechercher cartes", this);
    btnOuvrir     = new QPushButton("2. Ouvrir & Configurer", this);
    btnInit       = new QPushButton("3. Démarrer trames cycliques", this);
    btnFermer     = new QPushButton("4. Fermer", this);

    // Désactivation des boutons tant qu'aucune carte n'est détectée
    btnOuvrir->setEnabled(false);
    btnInit->setEnabled(false);
    btnFermer->setEnabled(false);

    QHBoxLayout *topLayout = new QHBoxLayout();
    topLayout->addWidget(comboCartes);
    topLayout->addWidget(btnRechercher);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(btnOuvrir);
    btnLayout->addWidget(btnInit);
    btnLayout->addWidget(btnFermer);

    connVLayout->addLayout(topLayout);
    connVLayout->addLayout(btnLayout);
    mainLayout->addWidget(grpConn);

    // 2. GROUPE SIMULATION DÉMARRAGE VÉHICULE (Slider à 3 états : 0, 1, 2)

    QGroupBox *grpDem = new QGroupBox("2. Simulation démarrage véhicule", this);
    QHBoxLayout *demLayout = new QHBoxLayout(grpDem);
    sldDemarrage = new QSlider(Qt::Horizontal, this);
    sldDemarrage->setRange(0, 2); // 0 = Éteint, 1 = Contact, 2 = Démarré
    sldDemarrage->setTickPosition(QSlider::TicksBelow);
    sldDemarrage->setTickInterval(1);
    lblDemarrage = new QLabel("0 : Véhicule Éteint", this);
    lblDemarrage->setMinimumWidth(180);
    demLayout->addWidget(new QLabel("État clé :", this));
    demLayout->addWidget(sldDemarrage);
    demLayout->addWidget(lblDemarrage);
    mainLayout->addWidget(grpDem);

    // 3. GROUPE TEST DES VOYANTS (Globaux + Boutons individuels 1 par 1)

    QGroupBox *grpVoy = new QGroupBox("3. Test des voyants, feux et clignotants (Global & Unitaire)", this);
    QVBoxLayout *voyMainLayout = new QVBoxLayout(grpVoy);

    // Boutons d'action globale
    QHBoxLayout *voyGlobalLayout = new QHBoxLayout();
    btnAllumerVoyants = new QPushButton("Tout allumer", this);
    btnEteindreVoyants = new QPushButton("Tout éteindre", this);
    btnAllumerVoyants->setStyleSheet("background-color: #d9534f; color: white; font-weight: bold; padding: 6px;");
    btnEteindreVoyants->setStyleSheet("background-color: #5bc0de; color: white; font-weight: bold; padding: 6px;");
    voyGlobalLayout->addWidget(btnAllumerVoyants);
    voyGlobalLayout->addWidget(btnEteindreVoyants);
    voyMainLayout->addLayout(voyGlobalLayout);

    // Structure associant chaque libellé de bouton à son adresse exacte (ID CAN, Octet, Bit)
    struct DefVoyant {
        QString nom;
        unsigned long id;
        int octet;
        int bit;
    };

    // Catalogue des 13 voyants conservés sur le combiné
    const QList<DefVoyant> catalogueVoyants = {
        // Feux et clignotants (trame 0x128, octet 4)
        { "Clignotant Gauche",    0x128, 4, 1 },
        { "Clignotant Droit",     0x128, 4, 2 },
        { "Feux de Position",     0x128, 4, 7 },
        { "Feux de Croisement",   0x128, 4, 6 },
        { "Feux de Route",        0x128, 4, 5 },
        { "Antibrouillard AV",    0x128, 4, 4 },

        // Voyants d'état et freinage (trame 0x128)
        { "STOP",                 0x128, 1, 6 },
        { "Réserve Essence",      0x128, 0, 4 },
        { "Préchauffage",         0x128, 0, 3 },
        { "ABS (État)",           0x128, 1, 1 },
        { "Pied sur Frein",       0x128, 3, 0 },

        // Alertes température (trame 0x168, octet 0)
        { "Alerte T° Eau",        0x168, 0, 6 },
        { "Alerte T° Huile",      0x168, 0, 7 },

        // Ceintures et Airbag
        { "Ceinture Conducteur",  0x128, 0, 6 },
        { "Ceinture 2 (Pass.)",   0x128, 1, 4 },
        { "Airbag Conducteur",    0x168, 4, 5 }
    };

    // Génération dynamique de la grille de boutons à bascule (4 colonnes)
    QGridLayout *gridVoyants = new QGridLayout();
    int colMax = 4;
    for (int i = 0; i < catalogueVoyants.size(); ++i) {
        const DefVoyant &v = catalogueVoyants[i];
        QPushButton *btn = new QPushButton(v.nom, this);
        btn->setCheckable(true); // Permet au bouton de rester enfoncé (ON/OFF)
        btn->setStyleSheet(
            "QPushButton { padding: 5px; background-color: #f0f0f0; border: 1px solid #999; border-radius: 3px; }"
            "QPushButton:checked { background-color: #f0ad4e; color: black; font-weight: bold; border: 1px solid #d58512; }"
            );

        // Connexion individuelle : chaque clic met à jour uniquement le bit correspondant
        connect(btn, &QPushButton::toggled, this, [=](bool checked) {
            diag->setVoyantUnitaire(v.id, v.octet, v.bit, checked);
            logText->append(QString("Voyant [%1] -> %2").arg(v.nom, checked ? "ALLUMÉ" : "ÉTEINT"));
        });

        listeBoutonsVoyants.append(btn);
        gridVoyants->addWidget(btn, i / colMax, i % colMax);
    }
    voyMainLayout->addLayout(gridVoyants);
    mainLayout->addWidget(grpVoy);

    // 4. GROUPE MICRO-MOTEURS / AIGUILLES

    QGroupBox *grpAig = new QGroupBox("4. Test des micro-moteurs (Aiguilles)", this);
    QGridLayout *aigLayout = new QGridLayout(grpAig);

    // Compte-tours (0 à 7000 tr/min)
    sldRpm = new QSlider(Qt::Horizontal, this);
    sldRpm->setRange(0, 7000);
    lblRpm = new QLabel("0 tr/min", this);
    lblRpm->setMinimumWidth(80);
    aigLayout->addWidget(new QLabel("Compte-tours :", this), 0, 0);
    aigLayout->addWidget(sldRpm, 0, 1);
    aigLayout->addWidget(lblRpm, 0, 2);

    // Compteur de vitesse (0 à 220 km/h)
    sldVitesse = new QSlider(Qt::Horizontal, this);
    sldVitesse->setRange(0, 220);
    lblVitesse = new QLabel("0 km/h", this);
    aigLayout->addWidget(new QLabel("Vitesse :", this), 1, 0);
    aigLayout->addWidget(sldVitesse, 1, 1);
    aigLayout->addWidget(lblVitesse, 1, 2);

    // Jauge d'essence (0 à 100 %)
    sldEssence = new QSlider(Qt::Horizontal, this);
    sldEssence->setRange(0, 100);
    lblEssence = new QLabel("0 %", this);
    aigLayout->addWidget(new QLabel("Jauge essence :", this), 2, 0);
    aigLayout->addWidget(sldEssence, 2, 1);
    aigLayout->addWidget(lblEssence, 2, 2);

    // Température d'eau (40 à 130 °C)
    sldTempEau = new QSlider(Qt::Horizontal, this);
    sldTempEau->setRange(40, 130);
    sldTempEau->setValue(40);
    lblTempEau = new QLabel("40 °C", this);
    aigLayout->addWidget(new QLabel("Température eau :", this), 3, 0);
    aigLayout->addWidget(sldTempEau, 3, 1);
    aigLayout->addWidget(lblTempEau, 3, 2);

    mainLayout->addWidget(grpAig);

    // 5 & 6. BOÎTE AUTOMATIQUE (0..9 : P, R, N, D, 6, 5, 4, 3, 2, 1) & LUMIÈRE

    QHBoxLayout *bottomControlsLayout = new QHBoxLayout();

    QGroupBox *grpBva = new QGroupBox("5. Rapports boîte automatique", this);
    QHBoxLayout *bvaLayout = new QHBoxLayout(grpBva);
    sldRapportBVA = new QSlider(Qt::Horizontal, this);
    sldRapportBVA->setRange(0, 9); // 10 positions : P, R, N, D, 6, 5, 4, 3, 2, 1
    sldRapportBVA->setTickPosition(QSlider::TicksBelow);
    sldRapportBVA->setTickInterval(1);
    lblRapportBVA = new QLabel("P (Parking)", this);
    lblRapportBVA->setMinimumWidth(100);
    bvaLayout->addWidget(sldRapportBVA);
    bvaLayout->addWidget(lblRapportBVA);

    QGroupBox *grpLum = new QGroupBox("6. Rétro-éclairage combiné", this);
    QHBoxLayout *lumLayout = new QHBoxLayout(grpLum);
    sldLumiere = new QSlider(Qt::Horizontal, this);
    sldLumiere->setRange(0, 100); // Intensité de 0 % à 100 %
    lblLumiere = new QLabel("0 % (Éteint)", this);
    lblLumiere->setMinimumWidth(100);
    lumLayout->addWidget(sldLumiere);
    lumLayout->addWidget(lblLumiere);

    bottomControlsLayout->addWidget(grpBva);
    bottomControlsLayout->addWidget(grpLum);
    mainLayout->addLayout(bottomControlsLayout);

    // JOURNAL DES ÉVÉNEMENTS (Logs)

    logText = new QTextEdit(this);
    logText->setReadOnly(true);
    logText->setMaximumHeight(75);
    mainLayout->addWidget(logText);

    // CONNEXIONS DES SIGNAUX / SLOTS

    // Recherche des boîtiers USB-MUX
    connect(btnRechercher, &QPushButton::clicked, this, [=]() {
        comboCartes->clear();
        QStringList cartes = diag->rechercherCartes();
        comboCartes->addItems(cartes);
        logText->append(QString("%1 carte(s) détectée(s).").arg(cartes.size()));
        btnOuvrir->setEnabled(!cartes.isEmpty());
    });

    // Ouverture et initialisation CAN LS 125 kbit/s
    connect(btnOuvrir, &QPushButton::clicked, this, [=]() {
        if (comboCartes->count() == 0) return;
        unsigned short idCarte = static_cast<unsigned short>(comboCartes->currentIndex());

        if (diag->ouvrirEtConfigurerCom(idCarte)) {
            logText->append(QString("Carte %1 ouverte et configurée en CAN Low Speed 125 kbit/s.").arg(idCarte));
            btnOuvrir->setEnabled(false);
            btnInit->setEnabled(true);
            btnFermer->setEnabled(true);
        } else {
            logText->append("ERREUR lors de l'ouverture ou de la configuration CAN LS.");
        }
    });

    // Lancement de la boucle d'émission des trames (100 ms)
    connect(btnInit, &QPushButton::clicked, this, [=]() {
        diag->envoyerTramesInitPSA();
        sldDemarrage->setValue(1); // Passe automatiquement sur Contact (+APC)
        logText->append("Envoi cyclique des trames combiné démarré (125 kbit/s LS).");
    });

    // Fermeture de la communication
    connect(btnFermer, &QPushButton::clicked, this, [=]() {
        diag->fermerCom();
        logText->append("Communication fermée.");
        btnOuvrir->setEnabled(true);
        btnInit->setEnabled(false);
        btnFermer->setEnabled(false);
    });

    // Changement d'état du slider de démarrage
    connect(sldDemarrage, &QSlider::valueChanged, this, [=](int val) {
        QStringList etats = {"0 : Véhicule Éteint", "1 : Contact Mis (+APC)", "2 : Moteur Démarré"};
        lblDemarrage->setText(etats.value(val));
        diag->setEtatDemarrage(val);
    });

    // Bouton "Tout allumer" : active les trames et coche tous les boutons individuels sans déclencher 13 logs
    connect(btnAllumerVoyants, &QPushButton::clicked, this, [=]() {
        diag->setTousVoyants(true);
        for (QPushButton *btn : listeBoutonsVoyants) {
            btn->blockSignals(true);
            btn->setChecked(true);
            btn->blockSignals(false);
        }
        logText->append("Commande globale : Tous les voyants et feux ALLUMÉS.");
    });

    // Bouton "Tout éteindre" : éteint tous les voyants et décoche tous les boutons individuels
    connect(btnEteindreVoyants, &QPushButton::clicked, this, [=]() {
        diag->setTousVoyants(false);
        for (QPushButton *btn : listeBoutonsVoyants) {
            btn->blockSignals(true);
            btn->setChecked(false);
            btn->blockSignals(false);
        }
        logText->append("Commande globale : Tous les voyants et feux ÉTEINTS.");
    });

    // Liaison des 4 sliders d'aiguilles vers la méthode commune majAiguilles()
    connect(sldRpm, &QSlider::valueChanged, this, [=](int) { majAiguilles(); });
    connect(sldVitesse, &QSlider::valueChanged, this, [=](int) { majAiguilles(); });
    connect(sldEssence, &QSlider::valueChanged, this, [=](int) { majAiguilles(); });
    connect(sldTempEau, &QSlider::valueChanged, this, [=](int) { majAiguilles(); });

    // Liaison du slider de boîte automatique (rapports P à 1)
    connect(sldRapportBVA, &QSlider::valueChanged, this, [=](int idxBva) {
        QStringList rapports = {
            "P (Parking)", "R (Marche AR)", "N (Neutre)", "D (Drive)",
            "6", "5", "4", "3", "2", "1"
        };
        lblRapportBVA->setText(rapports.value(idxBva));
        diag->setRapportBVA(idxBva);
    });

    // Liaison du slider de rétro-éclairage
    connect(sldLumiere, &QSlider::valueChanged, this, [=](int val) {
        if (val == 0) {
            lblLumiere->setText("0 % (Éteint)");
            diag->setRetroeclairage(0, false);
        } else {
            lblLumiere->setText(QString("%1 % (Allumé)").arg(val));
            diag->setRetroeclairage(val, true);
        }
    });
}


void MainWindow::majAiguilles()
{
    int rpm = sldRpm->value();
    int vit = sldVitesse->value();
    int ess = sldEssence->value();
    int eau = sldTempEau->value();

    lblRpm->setText(QString("%1 tr/min").arg(rpm));
    lblVitesse->setText(QString("%1 km/h").arg(vit));
    lblEssence->setText(QString("%1 %").arg(ess));
    lblTempEau->setText(QString("%1 °C").arg(eau));

    diag->setAiguilles(rpm, vit, ess, eau);
}

MainWindow::~MainWindow()
{
}
