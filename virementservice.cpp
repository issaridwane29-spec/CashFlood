// virementservice.cpp
#include "virementservice.h"
#include "operation.h"
#include "operationdao.h"
#include "comptedao.h"
#include "compteservice.h"
#include "validateur.h"
#include <QSqlDatabase>
#include <QSqlError>

VirementService::VirementService(const QString &connectionName)
    : m_connectionName(connectionName)
{
}

bool VirementService::effectuerVirement(int idCompteSource,
                                        int idCompteDestination,
                                        double montant,
                                        const QDate &date,
                                        const QString &motif,
                                        int idCategorie)
{
    m_derniereErreur.clear();

    if (idCompteSource <= 0 || idCompteDestination <= 0) {
        m_derniereErreur = "Veuillez sélectionner un compte source et un compte destination.";
        return false;
    }

    if (idCompteSource == idCompteDestination) {
        m_derniereErreur = "Le compte source et le compte destination doivent être différents.";
        return false;
    }

    if (montant <= 0.0) {
        m_derniereErreur = "Le montant du virement doit être strictement supérieur à 0.";
        return false;
    }

    QSqlDatabase db = m_connectionName.isEmpty()
        ? QSqlDatabase::database()
        : QSqlDatabase::database(m_connectionName);

    if (!db.isOpen()) {
        m_derniereErreur = "La base de données n'est pas ouverte.";
        return false;
    }

    CompteDao compteDao;
    const QList<Compte> comptes = compteDao.lister();
    QString nomSource;
    QString nomDestination;
    Compte compteSourceObj;

    for (const Compte &cpt : comptes) {
        if (cpt.id() == idCompteSource) {
            nomSource = cpt.nom();
            compteSourceObj = cpt;
        }
        if (cpt.id() == idCompteDestination) {
            nomDestination = cpt.nom();
        }
    }

    if (nomSource.isEmpty() || nomDestination.isEmpty()) {
        m_derniereErreur = "L'un des comptes sélectionnés est introuvable.";
        return false;
    }

    CompteService compteService(m_connectionName);
    const double soldeSource = compteService.calculerSoldeActuel(compteSourceObj);
    if (montant > soldeSource) {
        m_derniereErreur = QString("Solde insuffisant sur '%1' (solde disponible : %2).")
                               .arg(nomSource)
                               .arg(soldeSource, 0, 'f', 2);
        return false;
    }

    const QDate dateEffective = date.isValid() ? date : QDate::currentDate();
    const QString detailMotif = motif.trimmed().isEmpty()
        ? QString()
        : QString(" (%1)").arg(motif.trimmed());

    Operation opSortie;
    opSortie.setIdCompte(idCompteSource);
    if (idCategorie > 0) {
        opSortie.setIdCategorie(idCategorie);
    }
    opSortie.setType("depense");
    opSortie.setMontant(montant);
    opSortie.setDate(dateEffective);
    opSortie.setDescription(QString("Virement vers %1%2").arg(nomDestination, detailMotif));

    Operation opEntree;
    opEntree.setIdCompte(idCompteDestination);
    if (idCategorie > 0) {
        opEntree.setIdCategorie(idCategorie);
    }
    opEntree.setType("revenu");
    opEntree.setMontant(montant);
    opEntree.setDate(dateEffective);
    opEntree.setDescription(QString("Virement depuis %1%2").arg(nomSource, detailMotif));

    const QString errSortie = Validateur::validerOperation(opSortie);
    const QString errEntree = Validateur::validerOperation(opEntree);
    if (!errSortie.isEmpty() || !errEntree.isEmpty()) {
        m_derniereErreur = !errSortie.isEmpty() ? errSortie : errEntree;
        return false;
    }

    if (!db.transaction()) {
        m_derniereErreur = db.lastError().text();
        return false;
    }

    OperationDao opDao;
    if (!opDao.inserer(opSortie)) {
        m_derniereErreur = opDao.derniereErreur().isEmpty()
            ? db.lastError().text()
            : opDao.derniereErreur();
        db.rollback();
        return false;
    }

    if (!opDao.inserer(opEntree)) {
        m_derniereErreur = opDao.derniereErreur().isEmpty()
            ? db.lastError().text()
            : opDao.derniereErreur();
        db.rollback();
        return false;
    }

    if (!db.commit()) {
        m_derniereErreur = db.lastError().text();
        db.rollback();
        return false;
    }

    return true;
}

QString VirementService::derniereErreur() const
{
    return m_derniereErreur;
}
