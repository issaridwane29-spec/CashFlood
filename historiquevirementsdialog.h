#ifndef HISTORIQUEVIREMENTSDIALOG_H
#define HISTORIQUEVIREMENTSDIALOG_H

#include <QWidget>
#include <QList>
#include <QDate>
#include "operation.h"
#include "compte.h"

namespace Ui {
class HistoriqueVirementsDialog;
}

struct VirementRegroupe {
    int identifiant = 0;
    QDate date;
    QString compteSource;
    QString compteDestination;
    double montant = 0.0;
    QString description;
};

class HistoriqueVirementsDialog : public QWidget
{
    Q_OBJECT

public:
    explicit HistoriqueVirementsDialog(const QList<Operation> &operations,
                                       const QList<Compte> &comptes,
                                       QWidget *parent = nullptr);
    ~HistoriqueVirementsDialog();

    void actualiserDonnees(const QList<Operation> &operations,
                          const QList<Compte> &comptes);

private slots:
    void filtrerVirements(const QString &texte);
    void reinitialiserRecherche();

private:
    Ui::HistoriqueVirementsDialog *ui;
    QList<VirementRegroupe> m_virements;

    void regrouperVirements(const QList<Operation> &operations,
                            const QList<Compte> &comptes);
    void afficherVirements(const QList<VirementRegroupe> &liste);
};

#endif // HISTORIQUEVIREMENTSDIALOG_H
