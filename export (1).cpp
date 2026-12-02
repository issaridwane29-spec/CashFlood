#include "export.h"

#include <QDir>
#include <QFile>
#include <QSqlQuery>
#include <QSqlError>
#include <QTextStream>
#include <QStringList>
#include <QVariant>
#include <QList>

struct ExportTableInfo {
    QString nom;
    QStringList colonnes;
};

static const QList<ExportTableInfo> exportTables = {
    {"categorie", {"id", "nom", "couleur"}},
    {"compte", {"id", "nom", "type", "solde_initial", "position"}},
    {"budget", {"id", "nom", "plafond", "periode"}},
    {"operation", {"id", "compte_id", "categorie_id", "type",
                   "montant", "date", "description"}},
    {"budget_categorie", {"budget_id", "categorie_id"}}
};

static void definirErreurExport(QString *erreur, const QString &message)
{
    if (erreur != nullptr)
        *erreur = message;
}

static QString echapperCSV(const QString &valeur)
{
    QString v = valeur;
    v.replace("\"", "\"\"");

    if (v.contains(',') || v.contains('"') ||
        v.contains('\n') || v.contains('\r'))
        return "\"" + v + "\"";

    return v;
}

static bool exporterTable(const QSqlDatabase &db,
                          const ExportTableInfo &table,
                          const QString &dossier,
                          QString *erreur)
{
    QSqlQuery query(db);
    const QString sql = "SELECT " + table.colonnes.join(", ") +
                        " FROM " + table.nom;

    if (!query.exec(sql)) {
        definirErreurExport(erreur, query.lastError().text());
        return false;
    }

    QFile fichier(QDir(dossier).filePath(table.nom + ".csv"));

    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
        definirErreurExport(erreur, fichier.errorString());
        return false;
    }

    QTextStream sortie(&fichier);

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    sortie.setCodec("UTF-8");
#endif

    sortie << table.colonnes.join(",") << '\n';

    while (query.next()) {
        QStringList valeurs;

        for (int i = 0; i < table.colonnes.size(); ++i) {
            if (query.value(i).isNull())
                valeurs << "";
            else
                valeurs << echapperCSV(query.value(i).toString());
        }

        sortie << valeurs.join(",") << '\n';
    }

    fichier.close();
    return true;
}

namespace CashfloodExport
{
    bool exporterTout(const QSqlDatabase &db,
                      const QString &dossier,
                      QString *erreur)
    {
        if (!db.isValid() || !db.isOpen()) {
            definirErreurExport(erreur, "La connexion SQLite n'est pas ouverte.");
            return false;
        }

        QDir dir(dossier);

        if (!dir.exists() && !dir.mkpath(".")) {
            definirErreurExport(erreur, "Impossible de créer le dossier.");
            return false;
        }

        for (const ExportTableInfo &table : exportTables) {
            if (!exporterTable(db, table, dossier, erreur))
                return false;
        }

        return true;
    }
}
