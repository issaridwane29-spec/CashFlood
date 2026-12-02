#ifndef SERVICEDONNEESDEMO_H
#define SERVICEDONNEESDEMO_H

#include <QString>
#include "comptedao.h"
#include "categoriedao.h"
#include "operationdao.h"
#include "budgetdao.h"

class ServiceDonneesDemo
{
public:
    ServiceDonneesDemo() = default;
    bool charger(CompteDao &compteDao, CategorieDao &categorieDao,
                 OperationDao &operationDao, BudgetDao &budgetDao,
                 QString *erreur = nullptr) const;
};

#endif // SERVICEDONNEESDEMO_H
