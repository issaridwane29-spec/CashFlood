#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    auto *layoutCentral = new QVBoxLayout(ui->centralwidget);
    layoutCentral->setContentsMargins(0, 0, 0, 0);

    m_onglets = new QTabWidget(this);
    m_compteWidget = new CompteWidget(this);
    m_transactionWidget = new TransactionWidget(this);
    m_budgetWidget = new BudgetWidget(this);
    m_categorieWidget = new CategorieWidget(this);

    m_compteWidget->setCompteDao(&m_compteDao);
    m_transactionWidget->setDaos(&m_operationDao, &m_compteDao, &m_categorieDao);
    m_budgetWidget->setDaos(&m_budgetDao, &m_categorieDao );
    m_categorieWidget->setCategorieDao(&m_categorieDao);

    // Met à jour l'affichage des comptes dès qu'une transaction est ajoutée, modifiée ou supprimée
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            m_compteWidget, &CompteWidget::rafraichirComptes);

    // Met à jour les budgets lorsqu'une transaction ou un budget est modifié
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            m_budgetWidget, &BudgetWidget::rafraichirBudgets);
    connect(m_budgetWidget, &BudgetWidget::budgetsModifies,
            m_budgetWidget, &BudgetWidget::rafraichirBudgets);

    // Rafraîchit les onglets lors d'un changement d'onglet
    connect(m_onglets, &QTabWidget::currentChanged, this, [this](int index) {
        QWidget *courant = m_onglets->widget(index);
        if (courant == m_transactionWidget) {
            m_transactionWidget->rafraichirTransactions();
        } else if (courant == m_compteWidget) {
            m_compteWidget->rafraichirComptes();
        } else if (courant == m_budgetWidget) {
            m_budgetWidget->rafraichirBudgets();
        }
    });

    m_onglets->addTab(m_compteWidget, "Mes Comptes");
    m_onglets->addTab(m_transactionWidget, "Transactions");
    m_onglets->addTab(m_budgetWidget, "Mes Budgets & Plafonds");
    m_onglets->addTab(m_categorieWidget, "Mes Catégories");

    layoutCentral->addWidget(m_onglets);
}

MainWindow::~MainWindow()
{
    delete ui;
}
