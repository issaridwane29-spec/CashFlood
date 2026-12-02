#ifndef IMPORT_H
#define IMPORT_H

#include <QSqlDatabase>
#include <QString>

namespace CashfloodImport
{
    bool importerTout(const QSqlDatabase &db,
                      const QString &dossier,
                      QString *erreur = nullptr);
}

#endif
