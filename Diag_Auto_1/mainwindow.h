#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QComboBox>
#include <QPushButton>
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
};

#endif // MAINWINDOW_H
