#include "graphedepenseswidget.h"
#include <QPainter>
#include <QMap>
#include <algorithm>

GrapheDepensesWidget::GrapheDepensesWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(180);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void GrapheDepensesWidget::setDaos(OperationDao *operationDao, CategorieDao *categorieDao)
{
    m_operationDao = operationDao;
    m_categorieDao = categorieDao;
    rafraichirDonnees();
}

void GrapheDepensesWidget::setThemeSombre(bool sombre)
{
    m_themeSombre = sombre;
    update();
}

void GrapheDepensesWidget::rafraichirDonnees()
{
    m_entrees.clear();

    if (!m_operationDao || !m_categorieDao) {
        update();
        return;
    }

    QMap<int, QString> nomsCategories;
    QMap<int, QColor> couleursCategories;
    for (const Categorie &cat : m_categorieDao->lister()) {
        nomsCategories.insert(cat.id(), cat.nom());
        QColor c(cat.couleur());
        couleursCategories.insert(cat.id(), c.isValid() ? c : QColor("#3498db"));
    }

    QMap<int, double> totauxParCat;
    for (const Operation &op : m_operationDao->lister()) {
        if (op.type().trimmed().toLower() == "depense" && op.montant() > 0.0) {
            totauxParCat[op.idCategorie()] += op.montant();
        }
    }

    for (auto it = totauxParCat.constBegin(); it != totauxParCat.constEnd(); ++it) {
        const int idCat = it.key();
        const double total = it.value();
        if (total <= 0.0) {
            continue;
        }

        EntreeGraphe entree;
        if (idCat > 0 && nomsCategories.contains(idCat)) {
            entree.nom = nomsCategories.value(idCat);
            entree.couleur = couleursCategories.value(idCat);
        } else {
            entree.nom = "Sans catégorie";
            entree.couleur = QColor("#64748b");
        }
        entree.montant = total;
        m_entrees.append(entree);
    }

    std::sort(m_entrees.begin(), m_entrees.end(), [](const EntreeGraphe &a, const EntreeGraphe &b) {
        return a.montant > b.montant;
    });

    update();
}

void GrapheDepensesWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QColor couleurTexte = m_themeSombre ? QColor("#f1f5f9") : QColor("#111827");
    const QColor couleurMut = m_themeSombre ? QColor("#94a3b8") : QColor("#64748b");
    const QColor couleurBarreFond = m_themeSombre ? QColor("#1e293b") : QColor("#e2e8f0");

    painter.setPen(couleurTexte);
    QFont fontTitre = painter.font();
    fontTitre.setBold(true);
    fontTitre.setPointSize(10);
    painter.setFont(fontTitre);
    painter.drawText(QRect(12, 8, width() - 20, 26), Qt::AlignLeft | Qt::AlignVCenter,
                     "Répartition des dépenses par catégorie");

    if (m_entrees.isEmpty()) {
        painter.setPen(couleurMut);
        QFont fontVide = painter.font();
        fontVide.setBold(false);
        fontVide.setPointSize(9);
        painter.setFont(fontVide);
        painter.drawText(rect().adjusted(12, 32, -12, -12), Qt::AlignCenter,
                         "Aucune dépense enregistrée pour afficher le graphique.");
        return;
    }

    double maxMontant = 0.0;
    for (const auto &e : m_entrees) {
        if (e.montant > maxMontant) {
            maxMontant = e.montant;
        }
    }

    const int maxAffichages = qMin(5, m_entrees.size());
    const int topY = 30;
    const int hauteurLigne = 26;
    const int largeurLabel = 110;
    const int largeurValeur = 75;
    const int largeurBarreMax = qMax(40, width() - largeurLabel - largeurValeur - 28);

    QFont fontLigne = painter.font();
    fontLigne.setBold(false);
    fontLigne.setPointSize(9);
    painter.setFont(fontLigne);

    for (int i = 0; i < maxAffichages; ++i) {
        const auto &e = m_entrees.at(i);
        const int y = topY + i * hauteurLigne;

        painter.setPen(couleurTexte);
        const QString labelTronque = painter.fontMetrics().elidedText(e.nom, Qt::ElideRight, largeurLabel - 6);
        painter.drawText(QRect(8, y, largeurLabel, hauteurLigne - 4),
                         Qt::AlignLeft | Qt::AlignVCenter, labelTronque);

        const int barreX = 12 + largeurLabel;
        const QRect rectFond(barreX, y + 3, largeurBarreMax, hauteurLigne - 10);
        painter.setPen(Qt::NoPen);
        painter.setBrush(couleurBarreFond);
        painter.drawRoundedRect(rectFond, 4, 4);

        const int largeurRemplie = (maxMontant > 0.0)
            ? qRound((e.montant / maxMontant) * largeurBarreMax)
            : 0;
        if (largeurRemplie > 0) {
            QRect rectVal(barreX, y + 3, largeurRemplie, hauteurLigne - 10);
            painter.setBrush(e.couleur);
            painter.drawRoundedRect(rectVal, 4, 4);
        }

        painter.setPen(couleurMut);
        painter.drawText(QRect(barreX + largeurBarreMax + 6, y, largeurValeur, hauteurLigne - 4),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(e.montant, 'f', 0));
    }
}
