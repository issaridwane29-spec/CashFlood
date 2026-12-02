#ifndef SERVICEIMPORTEXPORT_H
#define SERVICEIMPORTEXPORT_H

#include <QString>
#include "comptedao.h"
#include "operationdao.h"
#include "categoriedao.h"
#include "budgetdao.h"

class serviceImportExport
{
public:
    serviceImportExport() = default;
    bool exporterTransactionsCsv(const QString &cheminFichier, OperationDao &operationDao, CompteDao &compteDao, CategorieDao &categorieDao, QString *erreur = nullptr) const;

    int importerTransactionsCsv(const QString &cheminFichier, OperationDao &operationDao, CompteDao &compteDao, CategorieDao &categorieDao, QString *erreur = nullptr) const;

    bool exporterSauvegardeJson(const QString &cheminFichier, CompteDao &compteDao, CategorieDao &categorieDao, OperationDao &operationDao, BudgetDao *budgetDao = nullptr, QString *erreur = nullptr) const;
    int importerSauvegardeJson(const QString &cheminFichier, QString *erreur = nullptr) const;
};

#endif // SERVICEIMPORTEXPORT_H
