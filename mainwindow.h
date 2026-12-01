#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QTimer>
#include <QWidget>
#include "comptedao.h"
#include "operationdao.h"
#include "categoriedao.h"
#include "comptewidget.h"
#include "transactionwidget.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void initialiserEcranDemarrage();
    void initialiserPageAccueil();
    void initialiserNavigationPrincipale();
    void configurerTableauTransactions();
    void mettreAJourMenuLateral();
    void afficherPagePrincipale(int indexPage);

    Ui::MainWindow *ui;
    QStackedWidget *m_stackPages = nullptr;

    QWidget *m_accueilWidget = nullptr;
    CompteDao m_compteDao;
    OperationDao m_operationDao;
    CategorieDao m_categorieDao;

    CompteWidget *m_compteWidget = nullptr;
    TransactionWidget *m_transactionWidget = nullptr;

    bool m_menuEtendu = false;
    int m_progression = 0;
    bool m_themeSombre = false;
    void appliquerTheme(bool sombre);
};

#endif // MAINWINDOW_H
