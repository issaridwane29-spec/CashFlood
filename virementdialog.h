#ifndef VIREMENTDIALOG_H
#define VIREMENTDIALOG_H

#include <QDialog>
#include "virementservice.h"

namespace Ui {
class VirementDialog;
}

class VirementDialog : public QDialog
{
    Q_OBJECT

public:
    explicit VirementDialog(QWidget *parent = nullptr);
    ~VirementDialog();

    void chargerComptes(int idCompteSourceParDefaut = -1);

private slots:
    void onValiderVirement();

private:
    Ui::VirementDialog *ui;
    VirementService m_virementService;
};

#endif // VIREMENTDIALOG_H
