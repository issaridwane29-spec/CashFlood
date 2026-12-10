#include "virementdialog.h"
#include "ui_virementdialog.h"
#include "comptedao.h"
#include <QMessageBox>
#include <QPushButton>

VirementDialog::VirementDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::VirementDialog)
{
    ui->setupUi(this);
    setWindowTitle("Virement entre comptes");

    ui->spinMontant->setRange(0.01, 999999999.99);
    ui->spinMontant->setDecimals(2);
    ui->dateEditVirement->setDate(QDate::currentDate());
    ui->dateEditVirement->setCalendarPopup(true);

    chargerComptes();

    // Déconnecte accept() automatique pour valider d'abord via VirementService
    disconnect(ui->buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &VirementDialog::onValiderVirement);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

VirementDialog::~VirementDialog()
{
    delete ui;
}

void VirementDialog::chargerComptes(int idCompteSourceParDefaut)
{
    CompteDao compteDao;
    const QList<Compte> comptes = compteDao.lister();

    ui->comboCompteSource->clear();
    ui->comboCompteDestination->clear();

    for (const Compte &cpt : comptes) {
        ui->comboCompteSource->addItem(cpt.nom(), cpt.id());
        ui->comboCompteDestination->addItem(cpt.nom(), cpt.id());
    }

    if (idCompteSourceParDefaut > 0) {
        const int idxSource = ui->comboCompteSource->findData(idCompteSourceParDefaut);
        if (idxSource >= 0) {
            ui->comboCompteSource->setCurrentIndex(idxSource);
        }
    }

    // Sélectionne par défaut un compte destination différent du compte source si possible
    if (ui->comboCompteDestination->count() > 1) {
        int idxDest = 0;
        if (ui->comboCompteDestination->itemData(0).toInt() == ui->comboCompteSource->currentData().toInt()) {
            idxDest = 1;
        }
        ui->comboCompteDestination->setCurrentIndex(idxDest);
    }
}

void VirementDialog::onValiderVirement()
{
    const int idSource = ui->comboCompteSource->currentData().toInt();
    const int idDestination = ui->comboCompteDestination->currentData().toInt();
    const double montant = ui->spinMontant->value();
    const QDate dateOp = ui->dateEditVirement->date();
    const QString motif = ui->lineEditMotif->text().trimmed();

    if (!m_virementService.effectuerVirement(idSource, idDestination, montant, dateOp, motif)) {
        QMessageBox::warning(this, "Virement impossible", m_virementService.derniereErreur());
        return;
    }

    QMessageBox::information(this, "Virement effectué", "Le virement a été enregistré avec succès.");
    accept();
}
