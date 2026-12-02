#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QTimer>
#include <QWidget>
#include <QFrame>
#include "graphedepenseswidget.h"
#include "comptedao.h"
#include "operationdao.h"
#include "categoriedao.h"
#include "comptewidget.h"
#include "transactionwidget.h"
#include "budgetdao.h"
#include "budgetwidget.h"
#include "categoriewidget.h"
#include "serviceimportexport.h"
#include "parametrewidget.h"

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
    void actualiserStatsCategoriesEtBudgets(QWidget *conteneurAccueil, const QString &couleurNeutre, const QString &couleurAlerte);
    void rafraichirToutesLesPages();

    enum Page {
            PageAccueil,       // 0
            PageComptes,       // 1
            PageTransactions,  // 2
            PageCategories,    // 3
            PageBudgets,       // 4
            PageParametres     // 5
        };

    Ui::MainWindow *ui;
    QStackedWidget *m_stackPages = nullptr;

    QWidget *m_accueilWidget = nullptr;
    CompteDao m_compteDao;
    OperationDao m_operationDao;
    CategorieDao m_categorieDao;
    BudgetDao m_budgetDao;
    BudgetWidget *m_budgetWidget = nullptr;
    CategorieWidget *m_categorieWidget = nullptr;

    CompteWidget *m_compteWidget = nullptr;
    TransactionWidget *m_transactionWidget = nullptr;
    ParametreWidget *m_parametreWidget = nullptr;

    bool m_menuEtendu = false;
    int m_progression = 0;
    bool m_themeSombre = false;
    void appliquerTheme(bool sombre);

    QFrame *m_frameGrapheAccueil = nullptr;
    GrapheDepensesWidget *m_grapheDepenses = nullptr;
};

#endif // MAINWINDOW_H
