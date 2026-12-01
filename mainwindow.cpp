#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "compteservice.h"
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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Ca$hfl00d");

    initialiserNavigationPrincipale();
    mettreAJourMenuLateral();
    initialiserEcranDemarrage();
    initialiserPageAccueil();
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

void MainWindow::initialiserNavigationPrincipale()
{
    initialiserPageAccueil();

    m_compteWidget = new CompteWidget(this);
    m_transactionWidget = new TransactionWidget(this);

    m_compteWidget->setCompteDao(&m_compteDao);
    m_transactionWidget->setDaos(&m_operationDao, &m_compteDao, &m_categorieDao);

    m_compteWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_transactionWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    configurerTableauTransactions();

    // Met à jour l'affichage des comptes dès qu'une transaction est modifiée
    connect(m_transactionWidget, &TransactionWidget::transactionsModifiees,
            m_compteWidget, &CompteWidget::rafraichirComptes);

    // Pile des vues affichées à l'intérieur de frameCenter
    m_stackPages = new QStackedWidget(this);
    m_stackPages->addWidget(m_accueilWidget);     // index 0 : Accueil / Bienvenue
    m_stackPages->addWidget(m_compteWidget);      // index 1 : Comptes
    m_stackPages->addWidget(m_transactionWidget); // index 2 : Transactions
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
            afficherPagePrincipale(0);
            if (m_accueilWidget) {
                m_accueilWidget->updateGeometry();
            }
        });
    }

    // Navigation vers Comptes (index 1)
    if (ui->pushBtnCompte) {
        connect(ui->pushBtnCompte, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(1);
            m_compteWidget->rafraichirComptes();
        });
    }

    // Navigation vers Transactions (index 2)
    if (ui->pushBtnTransaction) {
        connect(ui->pushBtnTransaction, &QPushButton::clicked, this, [this]() {
            afficherPagePrincipale(2);
            m_transactionWidget->rafraichirTransactions();
            QTimer::singleShot(0, this, [this]() {
                configurerTableauTransactions();
            });
        });
    }

    // Placeholders pour les futurs écrans / bonus
    if (ui->pushBtnCategorie) {
        connect(ui->pushBtnCategorie, &QPushButton::clicked, this, [this]() {
            QMessageBox::information(this, "Catégories", "Vue Catégories à venir.");
        });
    }

    if (ui->pushBtnBudget) {
        connect(ui->pushBtnBudget, &QPushButton::clicked, this, [this]() {
            QMessageBox::information(this, "Budgets", "Vue Budgets à venir.");
        });
    }

    if (ui->pushBtnTheme) {
        connect(ui->pushBtnTheme, &QPushButton::clicked, this, [this]() {
            appliquerTheme(!m_themeSombre);
            mettreAJourMenuLateral();
            initialiserPageAccueil();
        });
    }

    if (ui->pushBtnSeeting) {
        connect(ui->pushBtnSeeting, &QPushButton::clicked, this, [this]() {
            QMessageBox::information(this, "Paramètres", "Paramètres de l'application.");
        });
    }

    afficherPagePrincipale(0);
}

void MainWindow::afficherPagePrincipale(int indexPage)
{
    if (m_stackPages && indexPage >= 0 && indexPage < m_stackPages->count()) {
        m_stackPages->setCurrentIndex(indexPage);
    }
}

void MainWindow::mettreAJourMenuLateral()
{
    const int largeurMenu = m_menuEtendu ? 135 : 52;
    if (ui->frameMenu) {
        ui->frameMenu->setMinimumWidth(largeurMenu);
        ui->frameMenu->setMaximumWidth(largeurMenu);
    }

    struct ConfigBouton {
        QPushButton *bouton;
        QString emoji;
        QString libelle;
        QString infobulle;
    };

    const QList<ConfigBouton> boutons = {
        { ui->pushBtnMenu,        "☰",  "Menu",         "Déplier / réduire le menu" },
        { ui->pushBtnCompte,      "👥", "Comptes",      "Comptes" },
        { ui->pushBtnTransaction, "📈", "Transactions", "Transactions" },
        { ui->pushBtnCategorie,   "🧱", "Catégories",   "Catégories" },
        { ui->pushBtnBudget,      "💰", "Budgets",      "Budgets" },
        { ui->pushBtnTheme,       "💡", "Thème",        "Thème clair / sombre" },
        { ui->pushBtnSeeting,     "⚙️", "Paramètres",   "Paramètres" }
    };

    const QString couleurTexte  = m_themeSombre ? "#f8fafc" : "#111827";
    const QString fondBouton    = m_themeSombre ? "#1e293b" : "#ffffff";
    const QString bordureBouton = m_themeSombre ? "#475569" : "#cbd5e1";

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
            QString("QPushButton { text-align: %1; padding: 6px %2px; font-size: 12px; color: %3; background-color: %4; border: 1px solid %5; border-radius: 6px; }")
                .arg(m_menuEtendu ? "left" : "center")
                .arg(m_menuEtendu ? 8 : 4)
                .arg(couleurTexte)
                .arg(fondBouton)
                .arg(bordureBouton)
        );
    }
}

void MainWindow::initialiserEcranDemarrage()
{
    m_progression = 0;
    if (ui->progressBar) {
        ui->progressBar->setRange(0, 100);
        ui->progressBar->setValue(0);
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
                    initialiserPageAccueil();
                    afficherPagePrincipale(0);
                }
            });
        }
    });

    timer->start(500);
}

void MainWindow::appliquerTheme(bool sombre)
{
    m_themeSombre = sombre;

    const QString qssApp = sombre
        ? QString(
            "QMainWindow, QWidget, QDialog, QMessageBox { background-color: #0f172a; color: #f1f5f9; }"
            "QFrame#frameMenu { background-color: #111827; border-right: 1px solid #1e293b; }"
            "QFrame#frameContent, QFrame#frameCenter { background-color: #0f172a; }"
            "QGroupBox { background-color: #1e293b; color: #f8fafc; border: 1px solid #334155; border-radius: 8px; margin-top: 8px; padding-top: 8px; }"
            "QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox, QTextEdit { background-color: #0f172a; color: #f8fafc; border: 1px solid #475569; border-radius: 5px; padding: 4px 6px; }"
            "QComboBox QAbstractItemView { background-color: #1e293b; color: #f8fafc; selection-background-color: #2563eb; }"
            "QPushButton { background-color: #1e293b; color: #f8fafc; border: 1px solid #475569; border-radius: 6px; padding: 5px 8px; }"
            "QPushButton:hover { background-color: #334155; }"
            "QTableWidget { background-color: #1e293b; color: #f1f5f9; gridline-color: #334155; border: 1px solid #334155; }"
            "QHeaderView::section { background-color: #0f172a; color: #e2e8f0; border: 1px solid #334155; padding: 4px; }"
            "QScrollBar:horizontal { height: 14px; background: #0f172a; border-radius: 6px; }"
            "QScrollBar::handle:horizontal { background: #475569; min-width: 40px; border-radius: 6px; }"
            "QScrollBar::handle:horizontal:hover { background: #64748b; }"
            "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
          )
        : QString(
            "QMainWindow, QWidget, QDialog, QMessageBox { background-color: #f4f6f9; color: #111827; }"
            "QFrame#frameMenu { background-color: #ffffff; border-right: 1px solid #e2e8f0; }"
            "QFrame#frameContent, QFrame#frameCenter { background-color: #f4f6f9; }"
            "QGroupBox { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 8px; margin-top: 8px; padding-top: 8px; }"
            "QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QSpinBox, QTextEdit { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 5px; padding: 4px 6px; }"
            "QComboBox QAbstractItemView { background-color: #ffffff; color: #111827; selection-background-color: #dbeafe; selection-color: #1e3a8a; }"
            "QPushButton { background-color: #ffffff; color: #111827; border: 1px solid #cbd5e1; border-radius: 6px; padding: 5px 8px; }"
            "QPushButton:hover { background-color: #e2e8f0; }"
            "QTableWidget { background-color: #ffffff; color: #111827; gridline-color: #e2e8f0; border: 1px solid #cbd5e1; }"
            "QHeaderView::section { background-color: #f8fafc; color: #1e293b; border: 1px solid #cbd5e1; padding: 4px; }"
            "QScrollBar:horizontal { height: 14px; background: #f1f5f9; border-radius: 6px; }"
            "QScrollBar::handle:horizontal { background: #64748b; min-width: 40px; border-radius: 6px; }"
            "QScrollBar::handle:horizontal:hover { background: #334155; }"
            "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
            "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }"
          );

    if (qApp) {
        qApp->setStyleSheet(qssApp);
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
                    ? "font-size: 22px; font-weight: bold; color: #f8fafc; border: none; background: transparent;"
                    : "font-size: 22px; font-weight: bold; color: #111827; border: none; background: transparent;"
            );
        }

        if (auto *msg = m_accueilWidget->findChild<QLabel *>("accueilMessage")) {
            msg->setStyleSheet(
                sombre
                    ? "font-size: 13px; color: #cbd5e1; border: none; background: transparent;"
                    : "font-size: 13px; color: #4b5563; border: none; background: transparent;"
            );
        }

        for (QFrame *tuile : m_accueilWidget->findChildren<QFrame *>("accueilTuile")) {
            const QString accent = tuile->property("accentColor").toString();
            const QString bordureHaut = accent.isEmpty() ? "#2563eb" : accent;
            tuile->setStyleSheet(
                sombre
                    ? QString("QFrame#accueilTuile { background-color: #0f172a; border: 1px solid #334155; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(bordureHaut)
                    : QString("QFrame#accueilTuile { background-color: #f8fafc; border: 1px solid #e2e8f0; border-top: 3px solid %1; border-radius: 10px; padding: 10px; }").arg(bordureHaut)
            );
        }

        for (QLabel *lblTit : m_accueilWidget->findChildren<QLabel *>("accueilTuileTitre")) {
            lblTit->setStyleSheet(
                sombre
                    ? "font-size: 11px; color: #94a3b8; border: none; background: transparent;"
                    : "font-size: 11px; color: #64748b; border: none; background: transparent;"
            );
        }

        if (auto *astuce = m_accueilWidget->findChild<QLabel *>("accueilAstuce")) {
            astuce->setStyleSheet(
                sombre
                    ? "font-size: 12px; font-weight: 600; color: #93c5fd; background-color: #172554; padding: 9px 14px; border-radius: 8px; border: none;"
                    : "font-size: 12px; font-weight: 600; color: #1e3a8a; background-color: #eff6ff; padding: 9px 14px; border-radius: 8px; border: none;"
            );
        }
    }

    if (ui->pushBtnTheme) {
        ui->pushBtnTheme->setToolTip(sombre ? "Passer au thème clair" : "Passer au thème sombre");
    }
}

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
                QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurNeutre)
            );
        }
        if (auto *lblSolde = m_accueilWidget->findChild<QLabel *>("statSoldeVal")) {
            lblSolde->setText(QString::number(soldeGlobal, 'f', 2));
            lblSolde->setStyleSheet(
                QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurSolde)
            );
        }
        if (auto *lblTrans = m_accueilWidget->findChild<QLabel *>("statTransactionsVal")) {
            lblTrans->setText(QString::number(operations.size()));
            lblTrans->setStyleSheet(
                QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurNeutre)
            );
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
    carteBienvenue->setMaximumWidth(680);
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
            ? "font-size: 22px; font-weight: bold; color: #f8fafc; border: none; background: transparent;"
            : "font-size: 22px; font-weight: bold; color: #111827; border: none; background: transparent;"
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
            ? "font-size: 13px; color: #cbd5e1; border: none; background: transparent;"
            : "font-size: 13px; color: #4b5563; border: none; background: transparent;"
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
            QString("font-size: 16px; font-weight: bold; color: %1; border: none; background: transparent;").arg(couleurValeur)
        );
        auto *lblTit = new QLabel(titre, tuile);
        lblTit->setObjectName("accueilTuileTitre");
        lblTit->setAlignment(Qt::AlignCenter);
        lblTit->setStyleSheet(
            m_themeSombre
                ? "font-size: 11px; color: #94a3b8; border: none; background: transparent;"
                : "font-size: 11px; color: #64748b; border: none; background: transparent;"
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
            ? "font-size: 12px; font-weight: 600; color: #93c5fd; background-color: #172554; padding: 9px 14px; border-radius: 8px; border: none;"
            : "font-size: 12px; font-weight: 600; color: #1e3a8a; background-color: #eff6ff; padding: 9px 14px; border-radius: 8px; border: none;"
    );

    layoutCarte->addWidget(labelTitre);
    layoutCarte->addWidget(labelMessage);
    layoutCarte->addLayout(layoutStats);
    layoutCarte->addWidget(labelAnimationStatut);

    auto *layoutCentrage = new QHBoxLayout();
    layoutCentrage->addStretch(1);
    layoutCentrage->addWidget(carteBienvenue);
    layoutCentrage->addStretch(1);

    layoutPrincipal->addLayout(layoutCentrage);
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

MainWindow::~MainWindow()
{
    delete ui;
}
