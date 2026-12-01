#include "operationservice.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

OperationService& OperationService::instance()
{
    static OperationService _instance;   // unique, thread‑safe depuis C++11
    return _instance;
}

/* --------------------------------------------------------------
   Implémentation du calcul du total des dépenses d’un budget
   -------------------------------------------------------------- */
double OperationService::totalAmountForBudget(int budgetId) const
{
    // Connexion à la base (défaut) – même logique que vous aviez dans le DAO
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        qWarning("Database not open – totalAmountForBudget");
        return 0.0;
    }

    QSqlQuery query(db);
    query.prepare(
        "SELECT COALESCE(SUM(montant),0.0) "
        "FROM operation "
        "WHERE typeope = 'depense' AND idbud = :budgetId"
    );
    query.bindValue(":budgetId", budgetId);

    if (!query.exec()) {
        qWarning() << "SQL error in totalAmountForBudget:"
                   << query.lastError().text();
        return 0.0;
    }

    if (query.next())
        return query.value(0).toDouble();

    return 0.0;   // aucune dépense trouvée
}
