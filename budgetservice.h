#ifndef BUDGETSERVICE_H
#define BUDGETSERVICE_H

#include <QString>
#include <QList>
#include "budget.h"
#include "budgetdao.h"
#include "operationdao.h"

/*--------------------------------------------------------------
  Structures retournées par le service
  --------------------------------------------------------------*/
struct SuiviBudget {
    double depense;
    double reste;
    bool   depasse;
    double pourcentage;
};

struct DepenseCategorie {
    int    idCategorie;
    QString nomCategorie;
    QString couleur;
    double totalDepense;
};

/*--------------------------------------------------------------
  Classe principale
  --------------------------------------------------------------*/
class BudgetService
{
public:
    explicit BudgetService(const QString &connectionName = QString());

    /*--- API existante ---------------------------------------------------*/
    QString conditionPeriodeSql(const QString &periode) const;
    double  calculerDepenseActuelle(const Budget &budget) const;
    SuiviBudget calculerSuivi(const Budget &budget) const;
    double  calculerPourcentage(const Budget &budget) const;
    double  calculerResteDisponible(const Budget &budget) const;
    bool    estDepasse(const Budget &budget) const;
    QList<DepenseCategorie> depensesParCategorie(const QString &periode) const;
    QString derniereErreur() const;

    /*--- API ajoutée (utilisée par l’UI) -----------------------------------*/
    /// Renvoie le plafond du budget identifié par *budgetId*.
    double plafondBudget(int budgetId) const;

    /// Retourne true si les dépenses dépassent le plafond.
    /// Si *excess* n’est pas nullptr, la différence (total‑plafond) y est stockée.
    bool isOverLimit(int budgetId, double *excess = nullptr) const;

private:
    /*--- méthodes d’aide (non exposées) ----------------------------------*/
    bool fetchBudget(int id, Budget &outBudget) const;   // uniquement interne

    /*--- membres ----------------------------------------------------------*/
    QString m_connectionName;          // nom de la connexion SQLite (ou vide)
    mutable QString m_derniereErreur; // texte d’erreur mis à jour dans les const
};

#endif // BUDGETSERVICE_H
