#include "mainwindow.h"
#include "databasemanager.h"

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    a.setWindowIcon(QIcon(":/icons/faviconCashflood.svg"));

    // Nécessaire AVANT writableLocation : le nom détermine le dossier créé
    QCoreApplication::setOrganizationName("Cashflood");
    QCoreApplication::setApplicationName("Cashflood");

    const QString dossier =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dossier);   // crée le dossier s'il n'existe pas
    const QString chemin = dossier + "/cashflood.db";

    DatabaseManager gestionnaire;
    if (!gestionnaire.ouvrir(chemin)) {
        QMessageBox::critical(nullptr, "Erreur de base de données",
            "Impossible d'ouvrir la base :\n" + gestionnaire.derniereErreur()
            + "\n\nChemin : " + chemin);
        return 1;
    }

    MainWindow w;
    w.show();
    return a.exec();
}

