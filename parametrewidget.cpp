#include "parametrewidget.h"
#include "comptedao.h"
#include "categoriedao.h"
#include "operationdao.h"
#include "budgetdao.h"
#include "serviceimportexport.h"
#include "databasemanager.h"
#include "aboutdialog.h"
#include "servicedonneesdemo.h"

#include <QCoreApplication>
#include <QDialog>
#include <QTemporaryFile>
#include <QDir>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStandardPaths>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QApplication>

namespace {

// Vrai test d'écriture : crée (puis supprime) un fichier temporaire.
bool dossierUtilisable(const QString &chemin)
{
    if (chemin.isEmpty() || !QFileInfo(chemin).isDir())
        return false;

    // On ignore tout dossier géré par OneDrive
    if (chemin.contains("OneDrive", Qt::CaseInsensitive))
        return false;

    QTemporaryFile test(QDir(chemin).filePath("cashflood_XXXXXX.tmp"));
    return test.open();   // supprimé automatiquement à la destruction
}

// Premier dossier local (hors OneDrive) réellement utilisable.
QString dossierParDefaut()
{
    const QString home = QDir::homePath();   // ex. C:/Users/Daniel

    QStringList candidats;
        candidats << QDir(home).filePath("Downloads")      // Téléchargements local
                  << QDir(home).filePath("Téléchargements")
                  << QDir(home).filePath("Documents")       // Documents local (hors OneDrive)
                  << QDir(home).filePath("Desktop")
                  << QDir(home).filePath("Bureau")
                  << QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)
                  << QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                  << home;

    for (const QString &c : candidats) {
        if (dossierUtilisable(c))
            return QDir::cleanPath(c);
    }
    return home;
}
// Boîte "Enregistrer sous" : dossier et nom de fichier passés séparément.
QString choisirFichierEnregistrement(QWidget *parent, const QString &titre,
                                     const QString &nomParDefaut,
                                     const QString &filtre,
                                     const QString &suffixe)
{
    QFileDialog dlg(parent, titre, dossierParDefaut(), filtre);
    dlg.setAcceptMode(QFileDialog::AcceptSave);
    dlg.setFileMode(QFileDialog::AnyFile);
    dlg.setDefaultSuffix(suffixe);
    dlg.selectFile(nomParDefaut);

    dlg.setOption(QFileDialog::DontUseNativeDialog, true);
    if (dlg.exec() != QDialog::Accepted)
        return QString();
    return dlg.selectedFiles().value(0);
}

// Attend un court instant en laissant l'interface (et le spinner) s'animer.
void attendre(int ms)
{
    QEventLoop boucle;
    QTimer::singleShot(ms, &boucle, &QEventLoop::quit);
    boucle.exec();
}

// Petit dialogue de chargement avec un spinner circulaire.
// (pas de Q_OBJECT : aucun signal/slot déclaré, donc pas de moc nécessaire)
class ChargementDialog : public QDialog
{
public:
    ChargementDialog(const QString &message, bool sombre, QWidget *parent)
        : QDialog(parent), m_message(message), m_sombre(sombre)
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::CustomizeWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);
        setWindowModality(Qt::WindowModal);
        setFixedSize(320, 200);

        m_timer.setInterval(80);
        QObject::connect(&m_timer, &QTimer::timeout, [this]() {
            m_angle = (m_angle + 30) % 360;
            update();
        });
    }

    void demarrer()
    {
        show();
        m_timer.start();
        QCoreApplication::processEvents();
    }

    void arreter()
    {
        m_timer.stop();
        close();
    }

protected:
    void showEvent(QShowEvent *e) override
    {
        QDialog::showEvent(e);
        if (QWidget *p = parentWidget()) {
            const QRect r = p->window()->geometry();
            move(r.center() - rect().center());
        }
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const QColor fond   = m_sombre ? QColor(30, 41, 59)   : QColor(255, 255, 255);
        const QColor bord   = m_sombre ? QColor(51, 65, 85)   : QColor(216, 222, 230);
        const QColor texte  = m_sombre ? QColor(248, 250, 252) : QColor(17, 24, 39);
        const QColor accent = QColor(37, 99, 235); // #2563eb

        // Carte arrondie
        p.setPen(QPen(bord, 1));
        p.setBrush(fond);
        p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 14, 14);

        // Spinner : 12 traits dont l'opacité décroît
        p.setPen(Qt::NoPen);
        p.save();
        p.translate(width() / 2, 80);
        for (int i = 0; i < 12; ++i) {
            QColor c = accent;
            c.setAlpha(40 + (215 * (i + 1)) / 12);
            p.setBrush(c);
            p.save();
            p.rotate(m_angle + i * 30);
            p.drawRoundedRect(QRectF(-3, -30, 6, 14), 3, 3);
            p.restore();
        }
        p.restore();

        // Message
        p.setPen(texte);
        QFont f = font();
        f.setPointSize(10);
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRect(16, 130, width() - 32, 56),
                   Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, m_message);
    }

private:
    QString m_message;
    bool m_sombre = false;
    int m_angle = 0;
    QTimer m_timer;
};

} // namespace

/*---------------------------------------------------------------------------
    ======================= Parametre Widget ========================
 ---------------------------------------------------------------------------*/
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

    const int tailleBase = (QApplication::font().pointSize() > 0)
        ? QApplication::font().pointSize()
        : 10;

    const QString styleParametres = QString(
        "QWidget#carteParametres QPushButton { font-size: %1pt; min-height: %2px; padding: 8px 14px; }"
        "QWidget#carteParametres QLabel { font-size: %1pt; }"
        "QWidget#carteParametres QLabel#titreParametres { font-size: %3pt; font-weight: bold; }"
    ).arg(tailleBase)
     .arg(tailleBase * 3 + 6)
     .arg(tailleBase + 6);

    carte->setStyleSheet(styleParametres);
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

    ChargementDialog chargement("Réinitialisation de l'application en cours...",
                                m_sombre, this);
    chargement.demarrer();

    DatabaseManager gestionnaire;
    const bool ok = gestionnaire.reinitialiser();

    // Laisse le spinner visible un instant (la réinitialisation est très rapide)
    attendre(700);

    if (!ok) {
        chargement.arreter();
        QMessageBox::critical(this, "Erreur de réinitialisation",
                              gestionnaire.derniereErreur());
        return;
    }

    emit donneesModifiees();
    chargement.arreter();

    QMessageBox::information(this, "Réinitialisation",
                             "L'application a été remise à l'état initial.");
}

void ParametreWidget::onExporterCsv()
{
    const QString chemin = choisirFichierEnregistrement(
        this, "Exporter les transactions (CSV)",
        "transactions_cashflood.csv", "Fichiers CSV (*.csv)", "csv");
    if (chemin.isEmpty()) return;

    serviceImportExport service;
    QString erreur;
    if (service.exporterTransactionsCsv(chemin, *m_operationDao, *m_compteDao, *m_categorieDao, &erreur))
        QMessageBox::information(this, "Export CSV",
            "Transactions exportées avec succès :\n" + QDir::toNativeSeparators(chemin));
    else
        QMessageBox::critical(this, "Erreur export CSV", erreur);
}

void ParametreWidget::onImporterCsv()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, "Importer des transactions (CSV)", dossierParDefaut(), "Fichiers CSV (*.csv)",
        nullptr, QFileDialog::DontUseNativeDialog);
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
    const QString chemin = QFileDialog::getOpenFileName(
        this, "Restaurer une sauvegarde (JSON)", dossierParDefaut(), "Fichiers JSON (*.json)",
        nullptr, QFileDialog::DontUseNativeDialog);
    if (chemin.isEmpty()) return;

    serviceImportExport service;
    QString erreur;
    if (service.exporterSauvegardeJson(chemin, *m_compteDao, *m_categorieDao, *m_operationDao, m_budgetDao, &erreur))
        QMessageBox::information(this, "Sauvegarde JSON",
            "Sauvegarde JSON enregistrée avec succès :\n" + QDir::toNativeSeparators(chemin));
    else
        QMessageBox::critical(this, "Erreur JSON", erreur);
}

void ParametreWidget::onRestaurerJson()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, "Restaurer une sauvegarde (JSON)", dossierParDefaut(), "Fichiers JSON (*.json)");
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

    ChargementDialog chargement("Chargement des données de démonstration en cours...",
                                m_sombre, this);
    chargement.demarrer();

    DatabaseManager gestionnaire;
    if (!gestionnaire.reinitialiser()) {
        chargement.arreter();
        QMessageBox::critical(this, "Erreur", gestionnaire.derniereErreur());
        return;
    }

    ServiceDonneesDemo demo;
    QString erreur;
    const bool ok = demo.charger(*m_compteDao, *m_categorieDao, *m_operationDao, *m_budgetDao, &erreur);

    if (!ok) {
        gestionnaire.reinitialiser();
        chargement.arreter();
        emit donneesModifiees();
        QMessageBox::critical(this, "Erreur", "Chargement impossible :\n" + erreur);
        return;
    }

    emit donneesModifiees();
    QCoreApplication::processEvents();
    chargement.arreter();

    QMessageBox::information(this,
                             "Données de démonstration",
                             "Les données de démonstration ont été chargées avec succès.");
}

void ParametreWidget::onAPropos()
{
    AboutDialog dlg(m_sombre, this);
    dlg.exec();
}
