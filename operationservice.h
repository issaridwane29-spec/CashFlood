#ifndef OPERATIONSERVICE_H
#define OPERATIONSERVICE_H

class OperationService
{
public:
    /** Retourne l'instance unique du service (singleton). */
    static OperationService& instance();

    double totalAmountForBudget(int budgetId) const;

private:
    // Constructeur privé – on ne crée l'instance que via `instance()`
    OperationService() = default;
    OperationService(const OperationService&) = delete;
    OperationService& operator=(const OperationService&) = delete;
};

#endif // OPERATIONSERVICE_H
