#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "compteservice.h"
#include "budgetservice.h"
#include "parametrewidget.h"
#include "graphedepenseswidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QMessageBox>
#include <QTimer>
#include <QTableView>
#include <QTableWidget>
#include <QHeaderView>
#include <QScrollBar>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QInputDialog>
#include <QSettings>
#include <QFont>
#include <QColor>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Ca$hfl00d");

    initialiserNavigationPrincipale();
    mettreAJourMenuLateral();
    initialiserEcranDemarrage();

    if (m_compteWidget) {
            connect(m_compteWidget, &CompteWidget::virementEffectue, this, [this]() {
                if (m_transactionWidget) {
                    m_transactionWidget->rafraichirTransactions();
                }
                initialiserPageAccueil();
            });
        }
}

void MainWindow::configurerTableauTransactions()
{
    if (!m_transactionWidget) {
        return;
    }

    if (auto *tableWidget = m_transactionWidget->findChild<QTableWidget *>()) {
        tableWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        tableWidget->setMinimumHeight(240);
        tableWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        tableWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        tableWidget->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

        if (auto *header = tableWidget->horizontalHeader()) {
            header->setStretchLastSection(false);
            header->setMinimumSectionSize(80);
            for (int col = 0; col < header->count(); ++col) {
                header->setSectionResizeMode(col, QHeaderView::Interactive);
            }

            header->setSectionResizeMode(3, QHeaderView::Stretch);
        }
    }
}

/************************************************************
 =========== INITIALISER LA NAVIGUATION PRINCIPALE ========
************************************************************/

void MainWindow::initialiserNavigationPrincipale()
{
    initialiserPageAccueil();

    m_compteWidget = new CompteWidget(this);
    m_transactionWidget = new TransactionWidget(this);
    m_categorieWidget = new CategorieWidget(this);
    m_budgetWidget = new BudgetWidget(this);

    m_compteWidget->setCompteDao(&m_compteDao);
    m_transactionWidget->setDaos(&m_operationDao, &m_compteDao, &m_categorieDao);
    m_categorieWidget->setCategorieDao(&m_categorieDao);
    m_budgetWidget->setDaos(&m_budgetDao, &m_categorieDao);

    m_compteWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_transactionWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_categorieWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_budgetWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    configurerTableauTransactions();
    connect(m_compteWidget, &CompteWidget::comptesModifies,
            m_budgetWidget, &BudgetWidget::rafraichirBudgets);
    connect(m_compteWidget, &CompteWidget::comptesModifies,
            m_transactionWidget, &TransactionWidget::rechargerTout);
    connect(m_compteWidget, &CompteWidget::comptesModifies,
            this, &MainWindow::initialiserPageAccueil);

    // Bonus : les catégories alimentent aussi les filtres des transactions
    connect(m_categorieWidget, &CategorieWidget::categoriesModifiees,
            m_transactionWidget, &TransactionWidget::rechargerTout);
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            this, &MainWindow::initialiserPageAccueil);
    // Met à jour l'affichage des comptes dès qu'une transaction est modifiée
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            m_compteWidget, &CompteWidget::rafraichirComptes);

    // Synchronise les budgets lorsqu'une catégorie ou une transaction change
    connect(m_categorieWidget, &CategorieWidget::categoriesModifiees,
            m_budgetWidget, &BudgetWidget::rafraichirBudgets);
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            m_budgetWidget, &BudgetWidget::rafraichirBudgets);

    m_parametreWidget = new ParametreWidget(this);
    m_parametreWidget->setDaos(&m_compteDao, &m_categorieDao, &m_operationDao, &m_budgetDao);
    m_parametreWidget->appliquerTheme(m_themeSombre);
    connect(m_parametreWidget, &ParametreWidget::donneesModifiees,
            this, &MainWindow::rafraichirToutesLesPages);
    connect(m_parametreWidget, &ParametreWidget::quitterDemande,
            this, &MainWindow::close);
    // Pile des vues affichées à l'intérieur de frameCenter
    m_stackPages = new QStackedWidget(this);
    m_stackPages->addWidget(m_accueilWidget);     // index 0 : Accueil / Bienvenue
    m_stackPages->addWidget(m_compteWidget);      // index 1 : Comptes
    m_stackPages->addWidget(m_transactionWidget); // index 2 : Transactions
    m_stackPages->addWidget(m_categorieWidget);   // index 3 : Catégories
    m_stackPages->addWidget(m_budgetWidget);      // index 4 : Budgets
    m_stackPages->addWidget(m_parametreWidget);  // 5 : Paramètres
    m_stackPages->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    if (ui->frameContent) {
        ui->frameContent->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        if (!ui->frameContent->layout()) {
            auto *layoutContent = new QVBoxLayout(ui->frameContent);
            layoutContent->setContentsMargins(0, 0, 0, 0);

            if (QWidget *conteneur = ui->gridLayout->parentWidget()) {
                conteneur->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
                layoutContent->addWidget(conteneur);
            }
        }

        if (auto *layoutHome = qobject_cast<QHBoxLayout *>(ui->interfaceHome->layout())) {
            layoutHome->setStretchFactor(ui->frameMenu, 0);
            layoutHome->setStretchFactor(ui->frameContent, 1);
        }
    }

    if (ui->frameCenter) {
        ui->frameCenter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        ui->frameCenter->setMinimumWidth(0);
        ui->frameCenter->setMaximumWidth(QWIDGETSIZE_MAX);

        auto *layoutCentre = qobject_cast<QVBoxLayout *>(ui->frameCenter->layout());
        if (!layoutCentre) {
            layoutCentre = new QVBoxLayout(ui->frameCenter);
        }
        layoutCentre->setContentsMargins(4, 4, 4, 4);
        layoutCentre->setSpacing(0);
        layoutCentre->addWidget(m_stackPages, 1);
    }

    // Bouton d'extension / réduction du menu latéral + retour accueil actualisé
    if (ui->pushBtnMenu) {
        connect(ui->pushBtnMenu, &QPushButton::clicked, this, [this]() {
            m_menuEtendu = !m_menuEtendu;
            mettreAJourMenuLateral();
            afficherPagePrincipale(PageAccueil);
            if (m_accueilWidget) {
                m_accueilWidget->updateGeometry();
            }
        });
    }

    // Navigation vers Comptes (index 1)
    if (ui->pushBtnCompte) {
        connect(ui->pushBtnCompte, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(PageComptes);
            m_compteWidget->rafraichirComptes();
        });
    }

    // Navigation vers Transactions (index 2)
    if (ui->pushBtnTransaction) {
        connect(ui->pushBtnTransaction, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(PageTransactions);
            m_transactionWidget->rafraichirTransactions();
            QTimer::singleShot(0, this, [this]() {
                configurerTableauTransactions();
            });
        });
    }

    // Navigation vers Catégorie (index 3)
    if (ui->pushBtnCategorie) {
        connect(ui->pushBtnCategorie, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(PageCategories);
            m_categorieWidget->rafraichirCategories();
        });
    }

    // Navigation vers Budget (index 4)
    if (ui->pushBtnBudget) {
        connect(ui->pushBtnBudget, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(PageBudgets);
            m_budgetWidget->rafraichirBudgets();
        });
    }

    if (m_categorieWidget) {
        connect(m_categorieWidget, &CategorieWidget::categoriesModifiees,
                this, &MainWindow::initialiserPageAccueil);
    }
    if (m_budgetWidget) {
        connect(m_budgetWidget, &BudgetWidget::budgetsModifies,
                this, &MainWindow::initialiserPageAccueil);
    }

    if (ui->pushBtnTheme) {
        connect(ui->pushBtnTheme, &QPushButton::clicked, this, [this]() {
            appliquerTheme(!m_themeSombre);
            mettreAJourMenuLateral();
            initialiserPageAccueil();
        });
    }

    if (ui->pushBtnSeeting) {
        ui->pushBtnSeeting->setEnabled(true);
        connect(ui->pushBtnSeeting, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(PageParametres);
        });
    }

    if (ui->pushBtnZoom) {
        connect(ui->pushBtnZoom, &QPushButton::clicked, this, &MainWindow::basculerZoom);
    }

    afficherPagePrincipale(PageAccueil);
}
/************************************************************
 ============= AFFICHER LA PAGE PRINCIPALE ==========
************************************************************/

void MainWindow::afficherPagePrincipale(int indexPage)
{
    if (m_stackPages && indexPage >= 0 && indexPage < m_stackPages->count()) {
        m_stackPages->setCurrentIndex(indexPage);
    }
}

/************************************************************
 ============= METTRE A JOUR LE MENU LATTERAL ==========
************************************************************/

void MainWindow::mettreAJourMenuLateral()
{
    struct ConfigBouton {
        QPushButton *bouton;
        QString emoji;
        QString libelle;
        QString infobulle;
    };

    int largeurMenu = 52;
    if (m_menuEtendu) {
        // Base de 135 px à 10 pt, élargie automatiquement si m_taillePolicePt augmente (ex. 12 pt ou 14 pt)
        const int bonusZoom = qMax(0, (m_taillePolicePt - 10) * 14);
        largeurMenu = 135 + bonusZoom;
    }

    if (ui->frameMenu) {
        ui->frameMenu->setMinimumWidth(largeurMenu);
        ui->frameMenu->setMaximumWidth(largeurMenu);
    }

    const QList<ConfigBouton> boutons = {
        { ui->pushBtnMenu,        "☰",  "Menu",         "Déplier / réduire le menu" },
        { ui->pushBtnCompte,      "👥", "Comptes",      "Comptes" },
        { ui->pushBtnTransaction, "📈", "Transactions", "Transactions" },
        { ui->pushBtnCategorie,   "🧱", "Catégories",   "Catégories" },
        { ui->pushBtnBudget,      "💰", "Budgets",      "Budgets" },
        { ui->pushBtnTheme,       "🔅", "Thème",        "Thème clair / sombre" },
        { ui->pushBtnSeeting,     "⚙️", "Paramètres",   "Paramètres" },
        { ui->pushBtnZoom,        "🔍", "Zoom",         "Ajuster la taille du texte (100% / 120% / 140%)" }
    };

    const QString couleurTexte  = m_themeSombre ? "#f8fafc" : "#111827";
    const QString fondBouton    = m_themeSombre ? "#1e293b" : "#ffffff";
    const QString bordureBouton = m_themeSombre ? "#475569" : "#cbd5e1";
    const QString accentHex     = m_couleurAccent.isEmpty() ? "#2563eb" : m_couleurAccent;

    for (const auto &item : boutons) {
        if (!item.bouton) {
            continue;
        }

        item.bouton->setMinimumWidth(0);
        item.bouton->setMaximumWidth(QWIDGETSIZE_MAX);
        item.bouton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        const QString texteAffiche = m_menuEtendu
            ? QString("%1 %2").arg(item.emoji, item.libelle)
            : item.emoji;

        item.bouton->setText(texteAffiche);
        item.bouton->setToolTip(item.infobulle);
        item.bouton->setStyleSheet(
            QString("QPushButton { font-family: 'Times New Roman'; font-size: %1pt; text-align: %2; padding: 6px %3px; color: %4; background-color: %5; border: 1px solid %6; border-radius: 6px; }"
                    "QPushButton:hover { border-color: %7; }")
                .arg(m_taillePolicePt)
                .arg(m_menuEtendu ? "left" : "center")
                .arg(m_menuEtendu ? 8 : 4)
                .arg(couleurTexte)
                .arg(fondBouton)
                .arg(bordureBouton)
                .arg(accentHex)
        );
    }
}

/************************************************************
 =============INITIALISER L'ECRAN DE DEMARRAGE ==========
************************************************************/

void MainWindow::initialiserEcranDemarrage()
{
    m_progression = 0;
    if (ui->progressBar) {
        ui->progressBar->setRange(0, 100);
        ui->progressBar->setValue(0);
    }

    if (ui->interfaceStart && !m_iconeDemarrage) {
            m_iconeDemarrage = new IconeRotativeWidget(":/icons/faviconCashflood.svg", 110, ui->interfaceStart);

            if (auto *layoutStart = qobject_cast<QVBoxLayout *>(ui->interfaceStart->layout())) {
                const int indexInsertion = qMin(2, layoutStart->count());
                layoutStart->insertWidget(indexInsertion, m_iconeDemarrage, 0, Qt::AlignHCenter);
                layoutStart->setAlignment(m_iconeDemarrage, Qt::AlignHCenter);
            }
        }

    if (ui->stackedWidget && ui->interfaceStart) {
        ui->stackedWidget->setCurrentWidget(ui->interfaceStart);
    }

    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this, timer]() {
        m_progression += 15;
        if (ui->progressBar) {
            ui->progressBar->setValue(qMin(m_progression, 100));
        }

        if (m_progression >= 100) {
            timer->stop();
            timer->deleteLater();

            QTimer::singleShot(600, this, [this]() {
                if (ui->stackedWidget && ui->interfaceHome) {
                    ui->stackedWidget->setCurrentWidget(ui->interfaceHome);
                    afficherPagePrincipale(0);
                }
            });
        }
    });

    timer->start(500);
}

/************************************************************
 ============= APPLIQUER THEME SOMBRE / CLAIR ==========
************************************************************/

void MainWindow::appliquerTheme(bool sombre)
{
    m_themeSombre = sombre;

    const QColor accentColor(m_couleurAccent);
    const QString accentHex = accentColor.name();
    const QString accentHoverHex = accentColor.darker(115).name();
    const QString accentClairBg = sombre
        ? accentColor.darker(320).name()
        : accentColor.lighter(185).name();
    const QString accentTexte = sombre
        ? accentColor.lighter(165).name()
        : accentColor.darker(135).name();

    const int ptBase = m_taillePolicePt;
    const int ptTitre = ptBase + 8;
    const int ptSousTitre = ptBase + 2;
    const int ptPetit = qMax(8, ptBase - 1);

    const QString qssApp = sombre
        ? QString(
            "QMainWindow, QWidget, QDialog, QMessageBox { font-family: 'Times New Roman'; font-size: %1pt; background-color: #0f172a; color: #f1f5f9; }"
            "QFrame#frameMenu { background-color: #111827; border-right: 1px solid #1e293b; }"
            "QFrame#frameContent, QFrame#frameCenter { background-color: #0f172a; }"
            "QGroupBox { background-color: #121212; color: #f8fafc; border: 1px solid #334155; border-radius: 8px; margin-top: 8px; padding-top: 8px; }"
            "QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox, QTextEdit { background-color: #0f172a; color: #f8fafc; border: 1px solid #475569; border-radius: 5px; padding: 4px 6px; }"
            "QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus, QTextEdit:focus { border: 1px solid %2; }"
            "QComboBox QAbstractItemView { background-color: #1e293b; color: #f8fafc; selection-background-color: %2; }"
            "QPushButton { background-color: #1e293b; color: #f8fafc; border: 1.5px solid #475569; border-radius: 7.5px; padding: 5px 8px; }"
            "QPushButton:hover { background-color: #334155; border-color: 2.5%; }"
            "QTableWidget { background-color: #1e293b; color: #f1f5f9; gridline-color: #334155; border: 2px solid #334155; }"
            "QTableWidget::item:selected { background-color: %2; color: #ffffff; }"
            "QHeaderView::section { background-color: #0f172a; color: #e2e8f0; border: 1px solid #334155; padding: 4px; }"
            "QScrollBar:horizontal { height: 14px; background: #0f172a; border-radius: 7px; }"
            "QScrollBar::handle:horizontal { background: #475569; min-width: 40px; border-radius: 6px; }"
            "QScrollBar::handle:horizontal:hover { background: %3; }"
            "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
          ).arg(ptBase).arg(accentHex).arg(accentHoverHex)
        : QString(
            "QMainWindow, QWidget, QDialog, QMessageBox { font-family: 'Times New Roman'; font-size: %1pt; background-color: #f4f6f9; color: #111827; }"
            "QFrame#frameMenu { background-color: #ffffff; border-right: 1px solid #e2e8f0; }"
            "QFrame#frameContent, QFrame#frameCenter { background-color: #f4f6f9; }"
            "QGroupBox { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 8px; margin-top: 8px; padding-top: 8px; }"
            "QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox, QTextEdit { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 5px; padding: 4px 6px; }"
            "QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus, QTextEdit:focus { border: 1px solid %2; }"
            "QComboBox QAbstractItemView { background-color: #ffffff; color: #111827; selection-background-color: %4; selection-color: %5; }"
            "QPushButton { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 6px; padding: 5px 8px; }"
            "QPushButton:hover { background-color: #e2e8f0; border-color: %2; }"
            "QTableWidget { background-color: #ffffff; color: #111827; gridline-color: #e2e8f0; border: 1px solid #cbd5e1; }"
            "QTableWidget::item:selected { background-color: %4; color: %5; }"
            "QHeaderView::section { background-color: #f8fafc; color: #1e293b; border: 1px solid #cbd5e1; padding: 4px; }"
            "QScrollBar:horizontal { height: 14px; background: #f1f5f9; border-radius: 6px; }"
            "QScrollBar::handle:horizontal { background: #64748b; min-width: 40px; border-radius: 6px; }"
            "QScrollBar::handle:horizontal:hover { background: %3; }"
            "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
          ).arg(ptBase).arg(accentHex).arg(accentHoverHex).arg(accentClairBg).arg(accentTexte);

    const int tailleTitrePage = m_taillePolicePt + 6; // ex: 16pt si base = 10pt

    const QString styleTitres = QString(
        "QLabel#titrePage { font-size: %1pt; font-weight: bold; }"
        "QGroupBox::title { font-size: %2pt; font-weight: bold; }"
    ).arg(tailleTitrePage).arg(m_taillePolicePt + 2);

    if (qApp) {
        qApp->setStyleSheet(qssApp + styleTitres);
    }

    if (m_accueilWidget) {
        if (auto *carte = m_accueilWidget->findChild<QFrame *>("carteBienvenue")) {
            carte->setStyleSheet(
                sombre
                    ? "QFrame#carteBienvenue { background-color: #1e293b; border: 1px solid #334155; border-radius: 14px; padding: 22px; }"
                    : "QFrame#carteBienvenue { background-color: #ffffff; border: 1px solid #d8dee6; border-radius: 14px; padding: 22px; }"
            );
        }

        if (auto *titre = m_accueilWidget->findChild<QLabel *>("accueilTitre")) {
            titre->setStyleSheet(
                sombre
                    ? QString("font-family: 'Times New Roman'; font-size: %1pt; font-weight: bold; color: #f8fafc; border: none; background: transparent;").arg(ptTitre)
                    : QString("font-family: 'Times New Roman'; font-size: %1pt; font-weight: bold; color: #111827; border: none; background: transparent;").arg(ptTitre)
            );
        }

        if (auto *msg = m_accueilWidget->findChild<QLabel *>("accueilMessage")) {
            msg->setStyleSheet(
                sombre
                    ? QString("font-family: 'Times New Roman'; font-size: %1pt; color: #cbd5e1; border: none; background: transparent;").arg(ptSousTitre)
                    : QString("font-family: 'Times New Roman'; font-size: %1pt; color: #4b5563; border: none; background: transparent;").arg(ptSousTitre)
            );
        }

        for (QFrame *tuile : m_accueilWidget->findChildren<QFrame *>("accueilTuile")) {
            const QString propAccent = tuile->property("accentColor").toString();
            const QString bordureHaut = propAccent.isEmpty() ? accentHex : propAccent;
            tuile->setStyleSheet(
                sombre
                    ? QString("QFrame#accueilTuile { background-color: #0f172a; border: 1px solid #334155; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(bordureHaut)
                    : QString("QFrame#accueilTuile { background-color: #f8fafc; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(bordureHaut)
            );
        }

        for (QLabel *lblTit : m_accueilWidget->findChildren<QLabel *>("accueilTuileTitre")) {
            lblTit->setStyleSheet(
                sombre
                    ? QString("font-family: 'Times New Roman'; font-size: %1pt; color: #94a3b8; border: none; background: transparent;").arg(ptPetit)
                    : QString("font-family: 'Times New Roman'; font-size: %1pt; color: #64748b; border: none; background: transparent;").arg(ptPetit)
            );
        }

        if (auto *astuce = m_accueilWidget->findChild<QLabel *>("accueilAstuce")) {
            astuce->setStyleSheet(
                QString("font-family: 'Times New Roman'; font-size: %1pt; font-weight: 600; color: %2; background-color: %3; padding: 9px 14px; border-radius: 8px; border: none;")
                    .arg(ptPetit)
                    .arg(accentTexte)
                    .arg(accentClairBg)
            );
        }
    }

    if (m_parametreWidget) {
        m_parametreWidget->appliquerTheme(sombre);
    }

    if (ui->pushBtnTheme) {
        ui->pushBtnTheme->setToolTip(sombre ? "Passer au thème clair" : "Passer au thème sombre");
    }
}

/************************************************************
 ======== CHARGER LES PREFERENCES DE L'APPARENCE ======
************************************************************/

void MainWindow::chargerPreferencesApparence()
{
    QSettings settings("Ca$hfl00d", "Cashfl00dApp");
    m_themeSombre   = settings.value("ui/themeSombre", false).toBool();
    m_couleurAccent = settings.value("ui/couleurAccent", "#2563eb").toString();
    m_taillePolicePt = qBound(10, settings.value("ui/taillePolicePt", 12).toInt(), 18);

    if (!QColor::isValidColor(m_couleurAccent)) {
        m_couleurAccent = "#2563eb";
    }
}

/************************************************************
 ======= SAUVEGARDER LES PREFERENCES DE L'APPARENCE ======
************************************************************/

void MainWindow::sauvegarderPreferencesApparence() const
{
    QSettings settings("Ca$hfl00d", "Cashfl00dApp");
    settings.setValue("ui/themeSombre", m_themeSombre);
    settings.setValue("ui/couleurAccent", m_couleurAccent);
    settings.setValue("ui/taillePolicePt", m_taillePolicePt);
}

/************************************************************
 ============= APPLIQUER UNE APPARENCE ==========
************************************************************/

void MainWindow::appliquerApparence()
{
    // 1. Police Times New Roman + taille choisie sur l'application
    QFont policeApp("Times New Roman", m_taillePolicePt);
    if (qApp) {
        qApp->setFont(policeApp);
    }
    this->setFont(policeApp);

    // 2. Thème clair/sombre + couleur d'accent + taille des titres
    appliquerTheme(m_themeSombre);

    // 3. Grand titre en haut de fenêtre (bien contrasté en clair et en sombre)
    if (ui->label) {
        const int tailleTitreHaut = m_taillePolicePt + 10;
        const QString couleurTitreHaut = m_themeSombre ? "#f8fafc" : "#111827";
        ui->label->setStyleSheet(
                QString("QLabel { font-family: 'Times New Roman'; font-size: %1pt; font-weight: bold; font-style: italic; color: %2; background: transparent; }")
                    .arg(tailleTitreHaut)
                    .arg(couleurTitreHaut)
         );
    }

    // 4. Menu latéral (garde ton alignement gauche/centre et tes couleurs)
    mettreAJourMenuLateral();

    // 5. Sauvegarde persistante
    sauvegarderPreferencesApparence();
}

/************************************************************
 ============= INITIALISER LA PAGE D'ACCUEILL ==========
************************************************************/

void MainWindow::initialiserPageAccueil()
{
    const auto comptes = m_compteDao.lister();
    CompteService compteService;
    double soldeGlobal = 0.0;
    for (const auto &c : comptes) {
        soldeGlobal += compteService.calculerSoldeActuel(c);
    }
    const auto operations = m_operationDao.lister();

    const QString couleurNeutre = m_themeSombre ? "#f8fafc" : "#0f172a";
    const QString couleurSolde = (soldeGlobal > 0.0) ? "#16a34a"
                               : (soldeGlobal < 0.0) ? "#dc2626"
                                                     : couleurNeutre;

    if (m_accueilWidget) {
        if (auto *lblComptes = m_accueilWidget->findChild<QLabel *>("statComptesVal")) {
            lblComptes->setText(QString::number(comptes.size()));
            lblComptes->setStyleSheet(
                QString("font-size: 18px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurNeutre)
            );
        }
        if (auto *lblSolde = m_accueilWidget->findChild<QLabel *>("statSoldeVal")) {
            lblSolde->setText(QString::number(soldeGlobal, 'f', 2));
            lblSolde->setStyleSheet(
                QString("font-size: 18px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurSolde)
            );
        }
        if (auto *lblTrans = m_accueilWidget->findChild<QLabel *>("statTransactionsVal")) {
            lblTrans->setText(QString::number(operations.size()));
            lblTrans->setStyleSheet(
                QString("font-size: 18px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurNeutre)
            );
        }
        actualiserStatsCategoriesEtBudgets(m_accueilWidget, couleurNeutre, "#dc2626");
        if (m_frameGrapheAccueil) {
            m_frameGrapheAccueil->setStyleSheet(
                m_themeSombre
                    ? "QFrame#frameGrapheAccueil { background-color: #1e293b; border: 1px solid #334155; border-radius: 14px; padding: 14px; }"
                    : "QFrame#frameGrapheAccueil { background-color: #ffffff; border: 1px solid #d8dee6; border-radius: 14px; padding: 14px; }"
            );
        }
        if (m_grapheDepenses) {
            m_grapheDepenses->setThemeSombre(m_themeSombre);
            m_grapheDepenses->rafraichirDonnees();
        }
        return;
    }

    m_accueilWidget = new QWidget(this);
    m_accueilWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *layoutPrincipal = new QVBoxLayout(m_accueilWidget);
    layoutPrincipal->setContentsMargins(24, 18, 24, 18);
    layoutPrincipal->setSpacing(14);
    layoutPrincipal->addStretch(1);

    auto *carteBienvenue = new QFrame(m_accueilWidget);
    carteBienvenue->setObjectName("carteBienvenue");
    carteBienvenue->setMaximumWidth(540);
    carteBienvenue->setStyleSheet(
        m_themeSombre
            ? "QFrame#carteBienvenue { background-color: #1e293b; border: 1px solid #334155; border-radius: 14px; padding: 22px; }"
            : "QFrame#carteBienvenue { background-color: #ffffff; border: 1px solid #d8dee6; border-radius: 14px; padding: 22px; }"
    );

    auto *layoutCarte = new QVBoxLayout(carteBienvenue);
    layoutCarte->setSpacing(14);

    auto *labelTitre = new QLabel("👋 Bienvenue sur Ca$hfl00d", carteBienvenue);
    labelTitre->setObjectName("accueilTitre");
    labelTitre->setAlignment(Qt::AlignCenter);
    labelTitre->setStyleSheet(
        m_themeSombre
            ? "font-size: 24px; font-weight: bold; color: #f8fafc; border: none; background: transparent;"
            : "font-size: 24px; font-weight: bold; color: #111827; border: none; background: transparent;"
    );

    auto *labelMessage = new QLabel(
        "Votre espace personnel de suivi financier est prêt. Utilisez le menu latéral "
        "pour basculer entre vos comptes, vos transactions et vos prochains modules.",
        carteBienvenue
    );
    labelMessage->setObjectName("accueilMessage");
    labelMessage->setAlignment(Qt::AlignCenter);
    labelMessage->setWordWrap(true);
    labelMessage->setStyleSheet(
        m_themeSombre
            ? "font-size: 15px; color: #cbd5e1; border: none; background: transparent;"
            : "font-size: 15px; color: #4b5563; border: none; background: transparent;"
    );

    auto *layoutStats = new QHBoxLayout();
    layoutStats->setSpacing(12);

    auto creerTuileStat = [carteBienvenue, this](const QString &objectNameVal,
                                               const QString &titre,
                                               const QString &valeur,
                                               const QString &accent,
                                               const QString &couleurValeur) {
        auto *tuile = new QFrame(carteBienvenue);
        tuile->setObjectName("accueilTuile");
        tuile->setProperty("accentColor", accent);
        tuile->setStyleSheet(
            m_themeSombre
                ? QString("QFrame#accueilTuile { background-color: #0f172a; border: 1px solid #334155; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(accent)
                : QString("QFrame#accueilTuile { background-color: #f8fafc; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(accent)
        );
        auto *lay = new QVBoxLayout(tuile);
        lay->setSpacing(4);
        auto *lblVal = new QLabel(valeur, tuile);
        lblVal->setObjectName(objectNameVal);
        lblVal->setAlignment(Qt::AlignCenter);
        lblVal->setStyleSheet(
            QString("font-size: 18px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurValeur)
        );
        auto *lblTit = new QLabel(titre, tuile);
        lblTit->setObjectName("accueilTuileTitre");
        lblTit->setAlignment(Qt::AlignCenter);
        lblTit->setStyleSheet(
            m_themeSombre
                ? "font-size: 13px; color: #94a3b8; border: none; background: transparent;"
                : "font-size: 13px; color: #64748b; border: none; background: transparent;"
        );
        lay->addWidget(lblVal);
        lay->addWidget(lblTit);
        return tuile;
    };

    layoutStats->addWidget(creerTuileStat("statComptesVal", "Comptes actifs", QString::number(comptes.size()), "#2563eb", couleurNeutre));
    layoutStats->addWidget(creerTuileStat("statSoldeVal", "Solde cumulé", QString::number(soldeGlobal, 'f', 2), "#16a34a", couleurSolde));
    layoutStats->addWidget(creerTuileStat("statTransactionsVal", "Transactions", QString::number(operations.size()), "#d97706", couleurNeutre));

    auto *labelAnimationStatut = new QLabel(
        "✨ Astuce : cliquez sur ☰ pour déployer ou réduire le menu latéral",
        carteBienvenue
    );
    labelAnimationStatut->setObjectName("accueilAstuce");
    labelAnimationStatut->setAlignment(Qt::AlignCenter);
    labelAnimationStatut->setWordWrap(true);
    labelAnimationStatut->setStyleSheet(
        m_themeSombre
            ? "font-size: 14px; font-weight: 600; color: #93c5fd; background-color: #172554; padding: 9px 14px; border-radius: 8px; border: none;"
            : "font-size: 14px; font-weight: 600; color: #1e3a8a; background-color: #eff6ff; padding: 9px 14px; border-radius: 8px; border: none;"
    );

    auto *btnToggleGraphe = new QPushButton("📈 Afficher / masquer le graphe des dépenses", carteBienvenue);
    btnToggleGraphe->setObjectName("btnGrapheAccueil");

    layoutCarte->addWidget(labelTitre);
    layoutCarte->addWidget(labelMessage);
    layoutCarte->addLayout(layoutStats);
    actualiserStatsCategoriesEtBudgets(m_accueilWidget, couleurNeutre, "#dc2626");
    layoutCarte->addWidget(labelAnimationStatut);
    layoutCarte->addWidget(btnToggleGraphe);

    m_frameGrapheAccueil = new QFrame(m_accueilWidget);
    m_frameGrapheAccueil->setObjectName("frameGrapheAccueil");
    m_frameGrapheAccueil->setMinimumWidth(340);
    m_frameGrapheAccueil->setMaximumWidth(440);
    m_frameGrapheAccueil->setVisible(false);
    m_frameGrapheAccueil->setStyleSheet(
        m_themeSombre
            ? "QFrame#frameGrapheAccueil { background-color: #1e293b; border: 1px solid #334155; border-radius: 14px; padding: 14px; }"
            : "QFrame#frameGrapheAccueil { background-color: #ffffff; border: 1px solid #d8dee6; border-radius: 14px; padding: 14px; }"
    );

    auto *layoutGraphe = new QVBoxLayout(m_frameGrapheAccueil);
    layoutGraphe->setContentsMargins(4, 4, 4, 4);
    m_grapheDepenses = new GrapheDepensesWidget(m_frameGrapheAccueil);
    m_grapheDepenses->setDaos(&m_operationDao, &m_categorieDao);
    m_grapheDepenses->setThemeSombre(m_themeSombre);
    layoutGraphe->addWidget(m_grapheDepenses);

    connect(btnToggleGraphe, &QPushButton::clicked, this, [this]() {
        if (!m_frameGrapheAccueil) {
            return;
        }
        if (m_frameGrapheAccueil->isVisible()) {
            m_frameGrapheAccueil->setVisible(false);
            return;
        }
        const auto rep = QMessageBox::question(
            this,
            "Graphique des dépenses",
            "Voulez-vous afficher le graphique de vos dépenses par catégorie ?",
            QMessageBox::Yes | QMessageBox::No
        );
        if (rep == QMessageBox::Yes) {
            if (m_grapheDepenses) {
                m_grapheDepenses->rafraichirDonnees();
            }
            m_frameGrapheAccueil->setVisible(true);
        }
    });

    auto *layoutLignePrincipale = new QHBoxLayout();
    layoutLignePrincipale->setObjectName("layoutLignePrincipale");
    layoutLignePrincipale->setSpacing(18);
    layoutLignePrincipale->setAlignment(Qt::AlignCenter);
    layoutLignePrincipale->addStretch(1);
    layoutLignePrincipale->addWidget(carteBienvenue, 0, Qt::AlignVCenter);
    layoutLignePrincipale->addWidget(m_frameGrapheAccueil, 0, Qt::AlignVCenter);
    layoutLignePrincipale->addStretch(1);

    layoutPrincipal->addLayout(layoutLignePrincipale);
    layoutPrincipal->addStretch(1);

    auto *opacite = new QGraphicsOpacityEffect(carteBienvenue);
    opacite->setOpacity(0.0);
    carteBienvenue->setGraphicsEffect(opacite);

    auto *animFondu = new QPropertyAnimation(opacite, "opacity", m_accueilWidget);
    animFondu->setDuration(750);
    animFondu->setStartValue(0.0);
    animFondu->setEndValue(1.0);
    animFondu->start(QAbstractAnimation::DeleteWhenStopped);

    auto *timerMessage = new QTimer(carteBienvenue);
    connect(timerMessage, &QTimer::timeout, carteBienvenue, [labelAnimationStatut]() {
        static int idx = 0;
        static const QStringList messages = {
            "✨ Astuce : cliquez sur ☰ pour déployer ou réduire le menu latéral",
            "📊 Toute modification de transaction met à jour le solde de vos comptes",
            "🔍 Utilisez les filtres dans Transactions pour retrouver rapidement une opération"
        };
        idx = (idx + 1) % messages.size();
        labelAnimationStatut->setText(messages[idx]);
    });
    timerMessage->start(3500);
}

/************************************************************
 ===== ACTUALISER LE DEMARRAGE DE CATEGORIE ET BUDGET =====
************************************************************/

void MainWindow::actualiserStatsCategoriesEtBudgets(QWidget *conteneurAccueil,
                                                    const QString &couleurNeutre,
                                                    const QString &couleurAlerte)
{
    if (!conteneurAccueil) {
        return;
    }

    const auto categories = m_categorieDao.lister();
    const auto budgets = m_budgetDao.lister();

    BudgetService budgetService;
    double plafondTotal = 0.0;
    double depenseTotale = 0.0;
    int budgetsDepasses = 0;

    for (const auto &b : budgets) {
        const SuiviBudget suivi = budgetService.calculerSuivi(b);
        plafondTotal += b.plafond();
        depenseTotale += suivi.depense;
        if (suivi.depasse) {
            ++budgetsDepasses;
        }
    }

    const QString texteCategories = QString::number(categories.size());
    const QString texteBudgets = QString::number(budgets.size());
    const QString texteSuiviBudgets = QString("%1 / %2")
                                          .arg(depenseTotale, 0, 'f', 0)
                                          .arg(plafondTotal, 0, 'f', 0);
    const QString couleurSuivi = (budgetsDepasses > 0) ? couleurAlerte : couleurNeutre;

    auto *lblCat = conteneurAccueil->findChild<QLabel *>("statCategoriesVal");
    auto *lblBud = conteneurAccueil->findChild<QLabel *>("statBudgetsVal");
    auto *lblSuivi = conteneurAccueil->findChild<QLabel *>("statSuiviBudgetsVal");

    if (lblCat && lblBud && lblSuivi) {
        lblCat->setText(texteCategories);
        lblCat->setStyleSheet(
            QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;")
                .arg(couleurNeutre)
        );

        lblBud->setText(texteBudgets);
        lblBud->setStyleSheet(
            QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;")
                .arg(couleurNeutre)
        );

        lblSuivi->setText(texteSuiviBudgets);
        lblSuivi->setToolTip(
            budgetsDepasses > 0
                ? QString("%1 budget(s) dépassé(s)").arg(budgetsDepasses)
                : QString("Aucun budget dépassé")
        );
        lblSuivi->setStyleSheet(
            QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;")
                .arg(couleurSuivi)
        );
        return;
    }

    auto *carte = conteneurAccueil->findChild<QFrame *>("carteBienvenue");
    if (!carte) {
        return;
    }

    auto *layoutCarte = qobject_cast<QVBoxLayout *>(carte->layout());
    if (!layoutCarte) {
        return;
    }

    auto *layoutStatsBudgets = new QHBoxLayout();
    layoutStatsBudgets->setObjectName("layoutStatsBudgets");
    layoutStatsBudgets->setSpacing(12);

    auto creerCarteSecondaire = [carte, this](const QString &objectNameVal,
                                              const QString &titre,
                                              const QString &valeur,
                                              const QString &accent,
                                              const QString &couleurValeur) {
        auto *tuile = new QFrame(carte);
        tuile->setObjectName("accueilTuile");
        tuile->setProperty("accentColor", accent);
        tuile->setStyleSheet(
            m_themeSombre
                ? QString("QFrame#accueilTuile { background-color: #0f172a; border: 1px solid #334155; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(accent)
                : QString("QFrame#accueilTuile { background-color: #f8fafc; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(accent)
        );
        auto *lay = new QVBoxLayout(tuile);
        lay->setSpacing(4);

        auto *lblVal = new QLabel(valeur, tuile);
        lblVal->setObjectName(objectNameVal);
        lblVal->setAlignment(Qt::AlignCenter);
        lblVal->setStyleSheet(
            QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;")
                .arg(couleurValeur)
        );

        auto *lblTit = new QLabel(titre, tuile);
        lblTit->setObjectName("accueilTuileTitre");
        lblTit->setAlignment(Qt::AlignCenter);
        lblTit->setStyleSheet(
            m_themeSombre
                ? "font-size: 13px; color: #94a3b8; border: none; background: transparent;"
                : "font-size: 13px; color: #64748b; border: none; background: transparent;"
        );

        lay->addWidget(lblVal);
        lay->addWidget(lblTit);
        return tuile;
    };

    layoutStatsBudgets->addWidget(
        creerCarteSecondaire("statCategoriesVal", "Catégories", texteCategories, "#8b5cf6", couleurNeutre)
    );
    layoutStatsBudgets->addWidget(
        creerCarteSecondaire("statBudgetsVal", "Budgets", texteBudgets, "#06b6d4", couleurNeutre)
    );
    layoutStatsBudgets->addWidget(
        creerCarteSecondaire("statSuiviBudgetsVal", "Dépensé / Plafond", texteSuiviBudgets, "#ef4444", couleurSuivi)
    );

    // Insère la ligne juste après layoutStats (qui est à l'index 2 dans layoutCarte)
    const int indexInsertion = qMin(3, layoutCarte->count());
    layoutCarte->insertLayout(indexInsertion, layoutStatsBudgets);
}

/************************************************************
 ============= RAFRAICHIR TOUTES LES PAGES ==========
************************************************************/

void MainWindow::rafraichirToutesLesPages()
{
    if (m_compteWidget)      m_compteWidget->rafraichirComptes();
    if (m_transactionWidget) m_transactionWidget->rechargerTout();
    if (m_categorieWidget)   m_categorieWidget->rafraichirCategories();
    if (m_budgetWidget)      m_budgetWidget->rafraichirBudgets();
    initialiserPageAccueil();
    afficherPagePrincipale(PageAccueil);
}

/************************************************************
 ============= BASCULER LE ZOOM ==========
************************************************************/

void MainWindow::basculerZoom()
{
    if (m_taillePolicePt < 12) {
        m_taillePolicePt = 12;
    } else if (m_taillePolicePt < 14) {
        m_taillePolicePt = 14;
    } else {
        m_taillePolicePt = 10;
    }

    appliquerApparence();

    if (statusBar()) {
        const int pourcentage = (m_taillePolicePt * 100) / 10;
        statusBar()->showMessage(
            QString("Zoom : %1% (%2 pt)").arg(pourcentage).arg(m_taillePolicePt),
            2500
        );
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}
