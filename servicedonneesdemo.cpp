#include "servicedonneesdemo.h"
#include <QDate>
#include <QList>

bool ServiceDonneesDemo::charger(CompteDao &compteDao, CategorieDao &categorieDao,
                                 OperationDao &operationDao, BudgetDao &budgetDao,
                                 QString *erreur) const
{
    auto echec = [erreur](const QString &message) {
        if (erreur) *erreur = message;
        return false;
    };

    // ---- Comptes ----
    QList<Compte> comptes = {
        Compte(0, "Mobile Money",  "Mobile money", 25000.0,  1),
        Compte(0, "Épargne",       "Épargne",      150000.0, 2),
        Compte(0, "Portefeuille",  "Espèces",      10000.0,  3)
    };
    for (Compte &c : comptes) {
        if (!compteDao.inserer(c)) return echec(compteDao.derniereErreur());
    }

    // ---- Catégories (0 Alimentation, 1 Transport, 2 Salaire, 3 Loisirs, 4 Santé, 5 Logement) ----
    QList<Categorie> categories = {
        Categorie(0, "Alimentation", "#e67e22"),
        Categorie(0, "Transport",    "#3498db"),
        Categorie(0, "Salaire",      "#2ecc71"),
        Categorie(0, "Loisirs",      "#9b59b6"),
        Categorie(0, "Santé",        "#e74c3c"),
        Categorie(0, "Logement",     "#16a085")
    };
    for (Categorie &c : categories) {
        if (!categorieDao.inserer(c)) return echec(categorieDao.derniereErreur());
    }

    // ---- Budgets : un vert, un orange, un dépassé, pour montrer les trois états ----
    QList<Budget> budgets = {
        Budget(0, "Courses & repas", 60000.0,  "mensuel",      { categories[0].id() }),
        Budget(0, "Déplacements",    30000.0,  "mensuel",      { categories[1].id() }),
        Budget(0, "Sorties",         6000.0,   "hebdomadaire", { categories[3].id() }),
        Budget(0, "Santé",           100000.0, "annuel",       { categories[4].id() })
    };
    for (Budget &b : budgets) {
        if (!budgetDao.inserer(b)) return echec(budgetDao.derniereErreur());
    }

    // ---- Transactions ----
    struct OpDemo {
        QString type;
        int compte;        // index dans la liste des comptes
        int categorie;     // index dans la liste des catégories
        QString description;
        double montant;
        int joursAvant;
    };
    const QList<OpDemo> operations = {
        {"revenu",  0, 2, "Salaire du mois",          250000.0, 30},
        {"revenu",  2, 2, "Mission freelance",         60000.0, 20},
        {"depense", 0, 5, "Facture d'électricité",     15000.0, 18},
        {"depense", 2, 0, "Marché",                    18500.0, 14},
        {"depense", 0, 0, "Supermarché",               22400.0, 9},
        {"depense", 2, 0, "Restaurant",                 7500.0, 5},
        {"depense", 0, 1, "Carburant",                 12000.0, 12},
        {"depense", 2, 1, "Taxi-moto",                  3500.0, 2},
        {"depense", 2, 3, "Cinéma",                     4000.0, 3},
        {"depense", 0, 3, "Abonnement streaming",       3000.0, 1},
        {"depense", 0, 4, "Pharmacie",                  8500.0, 7}
    };

    // Les dates sont ramenées dans le mois courant (et la semaine courante pour les
    // opérations récentes) afin que les budgets affichent toujours des dépenses.
    const QDate aujourdhui = QDate::currentDate();
    const int maxMois = aujourdhui.day() - 1;
    const int maxSemaine = qMin(maxMois, aujourdhui.dayOfWeek() - 1);

    for (const OpDemo &d : operations) {
        const int recul = (d.joursAvant < 7) ? qMin(d.joursAvant, maxSemaine)
                                             : qMin(d.joursAvant, maxMois);
        Operation op(0, d.type, d.montant, aujourdhui.addDays(-recul), d.description,
                     comptes[d.compte].id(), categories[d.categorie].id());
        if (!operationDao.inserer(op)) return echec(operationDao.derniereErreur());
    }
    return true;
}
