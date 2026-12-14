#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QList>
#include "appoutilsdiagnostic.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    AppOutilsDiagnostic *diag = nullptr;
    QComboBox *comboCartes = nullptr;
    QPushButton *btnRechercher = nullptr;
    QPushButton *btnOuvrir = nullptr;
    QPushButton *btnInit = nullptr;
    QPushButton *btnFermer = nullptr;
    QTextEdit *logText = nullptr;

    // Démarrage
    QSlider *sldDemarrage = nullptr;
    QLabel  *lblDemarrage = nullptr;

    // Voyants globaux et individuels
    QPushButton *btnAllumerVoyants = nullptr;
    QPushButton *btnEteindreVoyants = nullptr;
    QList<QPushButton*> listeBoutonsVoyants;

    // Aiguilles
    QSlider *sldRpm = nullptr;
    QLabel  *lblRpm = nullptr;
    QSlider *sldVitesse = nullptr;
    QLabel  *lblVitesse = nullptr;
    QSlider *sldEssence = nullptr;
    QLabel  *lblEssence = nullptr;
    QSlider *sldTempEau = nullptr;
    QLabel  *lblTempEau = nullptr;

    // Boîte automatique (sans modes Sport/Hiver)
    QSlider *sldRapportBVA = nullptr;
    QLabel  *lblRapportBVA = nullptr;

    // Rétro-éclairage
    QSlider *sldLumiere = nullptr;
    QLabel  *lblLumiere = nullptr;

    void majAiguilles();
};

#endif // MAINWINDOW_H
