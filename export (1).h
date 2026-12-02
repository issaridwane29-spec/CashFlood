#ifndef EXPORT_H
#define EXPORT_H

#include <QSqlDatabase>
#include <QString>

namespace CashfloodExport
{
    bool exporterTout(const QSqlDatabase &db,
                      const QString &dossier,
                      QString *erreur = nullptr);
}

#endif
