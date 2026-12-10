// virementservice.h
#ifndef VIREMENTSERVICE_H
#define VIREMENTSERVICE_H

#include <QDate>
#include <QString>

class VirementService
{
public:
    explicit VirementService(const QString &connectionName = QString());

    bool effectuerVirement(int idCompteSource,
                           int idCompteDestination,
                           double montant,
                           const QDate &date,
                           const QString &motif = QString(),
                           int idCategorie = -1);

    QString derniereErreur() const;

private:
    QString m_connectionName;
    mutable QString m_derniereErreur;
};

#endif // VIREMENTSERVICE_H
