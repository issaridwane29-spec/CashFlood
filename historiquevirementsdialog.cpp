#include "historiquevirementsdialog.h"
#include "ui_historiquevirementsdialog.h"

#include <QHash>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QtMath>
#include <algorithm>

HistoriqueVirementsDialog::HistoriqueVirementsDialog(const QList<Operation> &operations,
                                                     const QList<Compte> &comptes,
                                                     QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::HistoriqueVirementsDialog)
{
    ui->setupUi(this);

    setWindowFlag(Qt::Window, true);
    setAttribute(Qt::WA_DeleteOnClose, true);
    setWindowTitle(tr("Historique des virements"));

    ui->lineEditSearch->setPlaceholderText(tr("Rechercher par compte, motif, date ou montant..."));
    ui->lineEditSearch->setClearButtonEnabled(true);

    // Colonnes : 0 Identifiant | 1 Date | 2 Compte Source | 3 Compte Destination | 4 Montant | 5 Description
    ui->tableWidgetHistory->setColumnCount(6);
    ui->tableWidgetHistory->setHorizontalHeaderLabels(
        {tr("Identifiant"), tr("Date"), tr("Compte Source"),
         tr("Compte Destination"), tr("Montant"), tr("Description")}
    );

    auto *header = ui->tableWidgetHistory->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(true);
    ui->tableWidgetHistory->setColumnWidth(0, 95);
    ui->tableWidgetHistory->setColumnWidth(1, 105);
    ui->tableWidgetHistory->setColumnWidth(2, 150);
    ui->tableWidgetHistory->setColumnWidth(3, 160);
    ui->tableWidgetHistory->setColumnWidth(4, 110);

    ui->tableWidgetHistory->verticalHeader()->setVisible(false);
    ui->tableWidgetHistory->verticalHeader()->setDefaultSectionSize(32);
    ui->tableWidgetHistory->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidgetHistory->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidgetHistory->setEditTriggers(QAbstractItemView::NoEditTriggers);

    actualiserDonnees(operations, comptes);

    connect(ui->lineEditSearch, &QLineEdit::textChanged,
            this, &HistoriqueVirementsDialog::filtrerVirements);
    connect(ui->pushBtnReset, &QPushButton::clicked,
            this, &HistoriqueVirementsDialog::reinitialiserRecherche);
}

HistoriqueVirementsDialog::~HistoriqueVirementsDialog()
{
    delete ui;
}

void HistoriqueVirementsDialog::actualiserDonnees(const QList<Operation> &operations,
                                                 const QList<Compte> &comptes)
{
    regrouperVirements(operations, comptes);
    filtrerVirements(ui->lineEditSearch->text());
}

void HistoriqueVirementsDialog::regrouperVirements(const QList<Operation> &operations,
                                                   const QList<Compte> &comptes)
{
    m_virements.clear();

    QHash<int, QString> nomsComptes;
    for (const Compte &c : comptes) {
        nomsComptes.insert(c.id(), c.nom());
    }

    struct DemiVirement {
        Operation op;
        QString autreCompte;
        QString motif;
        bool utilise = false;
    };

    QList<DemiVirement> sorties; // "Virement vers <Dest> (<Motif>)"
    QList<DemiVirement> entrees; // "Virement depuis <Source> (<Motif>)"

    auto extraireCompteEtMotif = [](const QString &reste, QString &compteOut, QString &motifOut) {
        const int idxParen = reste.indexOf(" (");
        if (idxParen >= 0 && reste.endsWith(')')) {
            compteOut = reste.left(idxParen).trimmed();
            motifOut = reste.mid(idxParen + 2, reste.size() - idxParen - 3).trimmed();
        } else if (idxParen >= 0) {
            compteOut = reste.left(idxParen).trimmed();
            motifOut = reste.mid(idxParen + 2).trimmed();
        } else {
            compteOut = reste.trimmed();
            motifOut.clear();
        }
    };

    const QString prefixeVers = QStringLiteral("Virement vers ");
    const QString prefixeDepuis = QStringLiteral("Virement depuis ");

    for (const Operation &op : operations) {
        const QString desc = op.description().trimmed();
        if (desc.startsWith(prefixeVers, Qt::CaseInsensitive)) {
            DemiVirement d;
            d.op = op;
            extraireCompteEtMotif(desc.mid(prefixeVers.size()), d.autreCompte, d.motif);
            sorties.append(d);
        } else if (desc.startsWith(prefixeDepuis, Qt::CaseInsensitive)) {
            DemiVirement d;
            d.op = op;
            extraireCompteEtMotif(desc.mid(prefixeDepuis.size()), d.autreCompte, d.motif);
            entrees.append(d);
        }
    }

    for (DemiVirement &s : sorties) {
        const QString nomSource = nomsComptes.value(s.op.idCompte(),
                                                    tr("Compte #%1").arg(s.op.idCompte()));
        int indexJumeau = -1;

        for (int j = 0; j < entrees.size(); ++j) {
            if (entrees[j].utilise) {
                continue;
            }
            const QString nomDestCandidate = nomsComptes.value(entrees[j].op.idCompte(),
                                                               tr("Compte #%1").arg(entrees[j].op.idCompte()));

            const bool memeDate = (s.op.date() == entrees[j].op.date());
            const bool memeMontant = (qFabs(s.op.montant() - entrees[j].op.montant()) < 0.005);
            const bool memeMotif = (s.motif.compare(entrees[j].motif, Qt::CaseInsensitive) == 0);
            const bool comptesCroises =
                (s.autreCompte.compare(nomDestCandidate, Qt::CaseInsensitive) == 0) &&
                (entrees[j].autreCompte.compare(nomSource, Qt::CaseInsensitive) == 0);

            if (memeDate && memeMontant && memeMotif && comptesCroises) {
                indexJumeau = j;
                break;
            }
        }

        VirementRegroupe v;
        v.date = s.op.date();
        v.compteSource = nomSource;
        v.montant = s.op.montant();
        v.description = s.motif.isEmpty() ? tr("Virement entre comptes") : s.motif;

        if (indexJumeau >= 0) {
            entrees[indexJumeau].utilise = true;
            v.compteDestination = nomsComptes.value(entrees[indexJumeau].op.idCompte(), s.autreCompte);
        } else {
            v.compteDestination = s.autreCompte;
        }

        m_virements.append(v);
    }

    for (const DemiVirement &e : entrees) {
        if (e.utilise) {
            continue;
        }
        VirementRegroupe v;
        v.date = e.op.date();
        v.compteSource = e.autreCompte;
        v.compteDestination = nomsComptes.value(e.op.idCompte(),
                                                  tr("Compte #%1").arg(e.op.idCompte()));
        v.montant = e.op.montant();
        v.description = e.motif.isEmpty() ? tr("Virement entre comptes") : e.motif;
        m_virements.append(v);
    }

    std::sort(m_virements.begin(), m_virements.end(),
              [](const VirementRegroupe &a, const VirementRegroupe &b) {
                  return a.date > b.date;
              });

    for (int i = 0; i < m_virements.size(); ++i) {
        m_virements[i].identifiant = i + 1;
    }
}

void HistoriqueVirementsDialog::afficherVirements(const QList<VirementRegroupe> &liste)
{
    ui->tableWidgetHistory->setRowCount(liste.size());

    for (int row = 0; row < liste.size(); ++row) {
        const VirementRegroupe &v = liste.at(row);

        auto *itemId = new QTableWidgetItem(QString::number(v.identifiant));
        auto *itemDate = new QTableWidgetItem(v.date.toString("dd/MM/yyyy"));
        auto *itemSource = new QTableWidgetItem(v.compteSource);
        auto *itemDest = new QTableWidgetItem(v.compteDestination);
        auto *itemMontant = new QTableWidgetItem(QString::number(v.montant, 'f', 2));
        auto *itemDesc = new QTableWidgetItem(v.description);

        itemId->setTextAlignment(Qt::AlignCenter);
        itemDate->setTextAlignment(Qt::AlignCenter);
        itemMontant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        ui->tableWidgetHistory->setItem(row, 0, itemId);
        ui->tableWidgetHistory->setItem(row, 1, itemDate);
        ui->tableWidgetHistory->setItem(row, 2, itemSource);
        ui->tableWidgetHistory->setItem(row, 3, itemDest);
        ui->tableWidgetHistory->setItem(row, 4, itemMontant);
        ui->tableWidgetHistory->setItem(row, 5, itemDesc);
    }
}

void HistoriqueVirementsDialog::filtrerVirements(const QString &texte)
{
    const QString recherche = texte.trimmed();
    if (recherche.isEmpty()) {
        afficherVirements(m_virements);
        return;
    }

    QList<VirementRegroupe> filtres;
    for (const VirementRegroupe &v : m_virements) {
        const bool match =
            QString::number(v.identifiant).contains(recherche, Qt::CaseInsensitive) ||
            v.date.toString("dd/MM/yyyy").contains(recherche, Qt::CaseInsensitive) ||
            v.compteSource.contains(recherche, Qt::CaseInsensitive) ||
            v.compteDestination.contains(recherche, Qt::CaseInsensitive) ||
            QString::number(v.montant, 'f', 2).contains(recherche, Qt::CaseInsensitive) ||
            v.description.contains(recherche, Qt::CaseInsensitive);

        if (match) {
            filtres.append(v);
        }
    }

    afficherVirements(filtres);
}

void HistoriqueVirementsDialog::reinitialiserRecherche()
{
    ui->lineEditSearch->clear();
    afficherVirements(m_virements);
}
