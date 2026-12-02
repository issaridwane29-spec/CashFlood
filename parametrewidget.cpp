#include "parametrewidget.h"
#include "comptedao.h"
#include "categoriedao.h"
#include "operationdao.h"
#include "budgetdao.h"
#include "serviceimportexport.h"
#include "databasemanager.h"
#include "aboutdialog.h"
#include "servicedonneesdemo.h"
#include "aboutdialog.h"

#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QProgressDialog>
#include <QCoreApplication>
#include <QTimer>

ParametreWidget::ParametreWidget(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    construireInterface();
}

void ParametreWidget::setDaos(CompteDao *c, CategorieDao *cat,
                               OperationDao *o, BudgetDao *b)
{
    m_compteDao = c; m_categorieDao = cat; m_operationDao = o; m_budgetDao = b;
}

void ParametreWidget::construireInterface()
{
    auto *layoutPrincipal = new QVBoxLayout(this);
    layoutPrincipal->setContentsMargins(24, 18, 24, 18);
    layoutPrincipal->addStretch(1);

    auto *carte = new QFrame(this);
    carte->setObjectName("carteParametres");
    carte->setMinimumWidth(420);
    carte->setMaximumWidth(560);
    m_carte = carte;

    m_layoutCarte = new QVBoxLayout(carte);
    m_layoutCarte->setSpacing(10);

    auto *titre = new QLabel("⚙️ Paramètres & Gestion des données", carte);
    titre->setObjectName("titreParametres");
    titre->setAlignment(Qt::AlignCenter);
    m_layoutCarte->addWidget(titre);

    ajouterAction("📤 Exporter les transactions (CSV)", SLOT(onExporterCsv()));
    ajouterAction("📥 Importer des transactions (CSV)", SLOT(onImporterCsv()));
    ajouterAction("💾 Exporter une sauvegarde complète (JSON)", SLOT(onExporterJson()));
    ajouterAction("📂 Restaurer une sauvegarde (JSON)", SLOT(onRestaurerJson()));
    ajouterAction("🧪 Charger des données de démonstration", SLOT(onChargerDemo()));
    ajouterAction("🗑️ Réinitialiser l'application", SLOT(onReinitialiser()), true);
    ajouterAction("ℹ️ À propos de Ca$hfl00d", SLOT(onAPropos()));

    auto *quitter = new QPushButton("🚪 Quitter l'application", carte);
    quitter->setObjectName("btnParametreItem");
    quitter->setCursor(Qt::PointingHandCursor);
    connect(quitter, &QPushButton::clicked, this, &ParametreWidget::quitterDemande);
    m_layoutCarte->addWidget(quitter);

    auto *centrage = new QHBoxLayout();
    centrage->addStretch(1);
    centrage->addWidget(carte);
    centrage->addStretch(1);
    layoutPrincipal->addLayout(centrage);
    layoutPrincipal->addStretch(1);

    appliquerTheme(m_sombre);
}

void ParametreWidget::ajouterAction(const QString &texte, const char *slot, bool danger)
{
    auto *btn = new QPushButton(texte, m_carte);
    btn->setObjectName(danger ? "btnParametreDanger" : "btnParametreItem");
    btn->setCursor(Qt::PointingHandCursor);
    connect(btn, SIGNAL(clicked()), this, slot);
    m_layoutCarte->addWidget(btn);
}

void ParametreWidget::appliquerTheme(bool sombre)
{
    m_sombre = sombre;
    const QString fond   = sombre ? "#1e293b" : "#ffffff";
    const QString bord   = sombre ? "#334155" : "#d8dee6";
    const QString texte  = sombre ? "#f8fafc" : "#111827";
    const QString btnBg  = sombre ? "#0f172a" : "#f8fafc";
    const QString btnHov = sombre ? "#334155" : "#e2e8f0";
    const QString btnBd  = sombre ? "#334155" : "#cbd5e1";

    setStyleSheet(QString(
        "QFrame#carteParametres { background-color: %1; border: 1px solid %2;"
        "  border-radius: 14px; padding: 22px; }"
        "QLabel#titreParametres { font-size: 20px; font-weight: bold; color: %3;"
        "  border: none; background: transparent; margin-bottom: 6px; }"
        "QPushButton#btnParametreItem { background-color: %4; color: %3;"
        "  border: 1px solid %5; border-radius: 8px; padding: 11px 14px;"
        "  text-align: left; font-weight: 600; font-size: 13px; }"
        "QPushButton#btnParametreItem:hover { background-color: %6; }"
        "QPushButton#btnParametreDanger { background-color: #fee2e2; color: #991b1b;"
        "  border: 1px solid #fca5a5; border-radius: 8px; padding: 11px 14px;"
        "  text-align: left; font-weight: 600; font-size: 13px; }"
        "QPushButton#btnParametreDanger:hover { background-color: #fecaca; }"
    ).arg(fond, bord, texte, btnBg, btnBd, btnHov));
}

void ParametreWidget::onReinitialiser()
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle("Réinitialiser l'application");
    box.setText("Toutes les données seront supprimées définitivement.");
    box.setInformativeText("Comptes, transactions, catégories et budgets seront effacés. "
                           "Exportez d'abord une sauvegarde JSON si vous voulez les conserver.\n\n"
                           "Continuer ?");
    QPushButton *oui = box.addButton("Tout supprimer", QMessageBox::DestructiveRole);
    QPushButton *non = box.addButton("Annuler", QMessageBox::RejectRole);
    box.setDefaultButton(non);
    box.exec();
    if (box.clickedButton() != oui) {
        return;
    }

    DatabaseManager gestionnaire;
    if (!gestionnaire.reinitialiser()) {
        QMessageBox::critical(this, "Erreur de réinitialisation",
                              gestionnaire.derniereErreur());
        return;
    }

    emit donneesModifiees();
    QMessageBox::information(this, "Réinitialisation",
                             "L'application a été remise à l'état initial.");
}

// ---- Les autres options : reprends ici ton code existant ----
void ParametreWidget::onExporterCsv()
{
    const QString chemin = QFileDialog::getSaveFileName(
        this, "Exporter les transactions (CSV)", "transactions_cashflood.csv", "Fichiers CSV (*.csv)");
    if (chemin.isEmpty()) return;

    serviceImportExport service;
    QString erreur;
    if (service.exporterTransactionsCsv(chemin, *m_operationDao, *m_compteDao, *m_categorieDao, &erreur))
        QMessageBox::information(this, "Export CSV", "Transactions exportées avec succès.");
    else
        QMessageBox::critical(this, "Erreur export CSV", erreur);
}

void ParametreWidget::onImporterCsv()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, "Importer des transactions (CSV)", QString(), "Fichiers CSV (*.csv)");
    if (chemin.isEmpty()) return;

    serviceImportExport service;
    QString erreur;
    const int nb = service.importerTransactionsCsv(chemin, *m_operationDao, *m_compteDao, *m_categorieDao, &erreur);
    if (nb < 0) {
        QMessageBox::critical(this, "Erreur import CSV", erreur);
        return;
    }
    emit donneesModifiees();
    QMessageBox::information(this, "Import CSV", QString("%1 transaction(s) importée(s).").arg(nb));
}

void ParametreWidget::onExporterJson()
{
    const QString chemin = QFileDialog::getSaveFileName(
        this, "Sauvegarde JSON", "sauvegarde_cashflood.json", "Fichiers JSON (*.json)");
    if (chemin.isEmpty()) return;

    serviceImportExport service;
    QString erreur;
    if (service.exporterSauvegardeJson(chemin, *m_compteDao, *m_categorieDao, *m_operationDao, m_budgetDao, &erreur))
        QMessageBox::information(this, "Sauvegarde JSON", "Sauvegarde JSON enregistrée avec succès.");
    else
        QMessageBox::critical(this, "Erreur JSON", erreur);
}

bool ParametreWidget::confirmerRemplacement(const QString &titre, const QString &detail)
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(titre);
    box.setText("Vos données actuelles seront remplacées.");
    box.setInformativeText(detail);
    QPushButton *oui = box.addButton("Remplacer", QMessageBox::DestructiveRole);
    QPushButton *non = box.addButton("Annuler", QMessageBox::RejectRole);
    box.setDefaultButton(non);
    box.exec();
    return box.clickedButton() == oui;
}

void ParametreWidget::onRestaurerJson()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, "Restaurer une sauvegarde (JSON)", QString(), "Fichiers JSON (*.json)");
    if (chemin.isEmpty()) return;

    if (!confirmerRemplacement("Restaurer une sauvegarde",
            "Comptes, transactions, catégories et budgets seront remplacés par ceux du fichier.")) {
        return;
    }

    serviceImportExport service;
    QString erreur;
    const int nb = service.importerSauvegardeJson(chemin, &erreur);
    if (nb < 0) {
        QMessageBox::critical(this, "Erreur de restauration",
                              erreur + "\n\nVos données actuelles n'ont pas été modifiées.");
        return;
    }

    emit donneesModifiees();
    QMessageBox::information(this, "Restauration JSON",
        QString("Sauvegarde restaurée (%1 transaction(s)).").arg(nb));
}

#include <QProgressDialog>
#include <QCoreApplication>
#include <QMessageBox>

void ParametreWidget::onChargerDemo()
{
    const bool donneesPresentes = !m_compteDao->lister().isEmpty()
                               || !m_categorieDao->lister().isEmpty()
                               || !m_operationDao->lister().isEmpty()
                               || !m_budgetDao->lister().isEmpty();

    if (donneesPresentes && !confirmerRemplacement("Données de démonstration",
            "Un jeu de données d'exemple (comptes, catégories, budgets et transactions) sera chargé.")) {
        return;
    }

    QProgressDialog progress("Chargement des données de démonstration en cours...",
                             QString(),
                             0, 0,
                             this);
    progress.setWindowTitle("Ca$hfl00d");
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setCancelButton(nullptr);
    progress.show();
    QCoreApplication::processEvents();

    DatabaseManager gestionnaire;
    if (!gestionnaire.reinitialiser()) {
        progress.close();
        QMessageBox::critical(this, "Erreur", gestionnaire.derniereErreur());
        return;
    }

    ServiceDonneesDemo demo;
    QString erreur;
    const bool ok = demo.charger(*m_compteDao, *m_categorieDao, *m_operationDao, *m_budgetDao, &erreur);

    if (!ok) {
        gestionnaire.reinitialiser();
        progress.close();
        emit donneesModifiees();
        QMessageBox::critical(this, "Erreur", "Chargement impossible :\n" + erreur);
        return;
    }

    emit donneesModifiees();
    QCoreApplication::processEvents();
    progress.close();

    QMessageBox::information(this,
                             "Données de démonstration",
                             "Les données de démonstration ont été chargées avec succès.");
}
void ParametreWidget::onAPropos()
{
    AboutDialog dlg(m_sombre, this);
        dlg.exec();
}
