#include "import.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>
#include <QVariant>
#include <QList>

struct ImportTableInfo {
    QString nom;
    QStringList colonnes;
};

static const QList<ImportTableInfo> importTables = {
    {"categorie", {"id", "nom", "couleur"}},
    {"compte", {"id", "nom", "type", "solde_initial", "position"}},
    {"budget", {"id", "nom", "plafond", "periode"}},
    {"operation", {"id", "compte_id", "categorie_id", "type",
                   "montant", "date", "description"}},
    {"budget_categorie", {"budget_id", "categorie_id"}}
};

static void definirErreurImport(QString *erreur, const QString &message)
{
    if (erreur != nullptr)
        *erreur = message;
}

static bool lireCSV(const QString &chemin,
                    QList<QStringList> &lignes,
                    QString *erreur)
{
    QFile fichier(chemin);

    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        definirErreurImport(erreur, fichier.errorString());
        return false;
    }

    QString texte = QString::fromUtf8(fichier.readAll());

    if (!texte.isEmpty() && texte.at(0) == QChar(0xFEFF))
        texte.remove(0, 1);

    QStringList ligne;
    QString champ;
    bool entreGuillemets = false;

    for (int i = 0; i < texte.size(); ++i) {
        QChar c = texte.at(i);

        if (entreGuillemets) {
            if (c == '"' && i + 1 < texte.size() && texte.at(i + 1) == '"') {
                champ += '"';
                ++i;
            }
            else if (c == '"') {
                entreGuillemets = false;
            }
            else {
                champ += c;
            }
        }
        else {
            if (c == '"' && champ.isEmpty()) {
                entreGuillemets = true;
            }
            else if (c == ',') {
                ligne << champ;
                champ.clear();
            }
            else if (c == '\n') {
                ligne << champ;
                champ.clear();

                if (!(ligne.size() == 1 && ligne.first().isEmpty()))
                    lignes << ligne;

                ligne.clear();
            }
            else if (c != '\r') {
                champ += c;
            }
        }
    }

    if (entreGuillemets) {
        definirErreurImport(erreur, "CSV invalide : guillemet non fermé.");
        return false;
    }

    if (!champ.isEmpty() || !ligne.isEmpty()) {
        ligne << champ;
        lignes << ligne;
    }

    return true;
}

static bool importerTable(const QSqlDatabase &db,
                          const ImportTableInfo &table,
                          const QString &dossier,
                          QString *erreur)
{
    const QString chemin = QDir(dossier).filePath(table.nom + ".csv");

    if (!QFileInfo::exists(chemin)) {
        definirErreurImport(erreur, "Fichier manquant : " + chemin);
        return false;
    }

    QList<QStringList> lignes;

    if (!lireCSV(chemin, lignes, erreur))
        return false;

    if (lignes.isEmpty() || lignes.first() != table.colonnes) {
        definirErreurImport(erreur, "Fichier vide ou en-têtes incorrects : " + chemin);
        return false;
    }

    QStringList points;

    for (int i = 0; i < table.colonnes.size(); ++i)
        points << "?";

    const QString sql = "INSERT OR IGNORE INTO " + table.nom +
        " (" + table.colonnes.join(", ") + ") VALUES (" +
        points.join(", ") + ")";

    for (int n = 1; n < lignes.size(); ++n) {
        const QStringList champs = lignes.at(n);

        if (champs.size() != table.colonnes.size()) {
            definirErreurImport(erreur, "Nombre de colonnes incorrect dans " + chemin);
            return false;
        }

        QSqlQuery ajout(db);

        if (!ajout.prepare(sql)) {
            definirErreurImport(erreur, ajout.lastError().text());
            return false;
        }

        for (int i = 0; i < champs.size(); ++i) {
            if (table.nom == "operation" &&
                table.colonnes.at(i) == "categorie_id" &&
                champs.at(i).isEmpty()) {
                ajout.addBindValue(QVariant());
            }
            else {
                ajout.addBindValue(champs.at(i));
            }
        }

        if (!ajout.exec()) {
            definirErreurImport(erreur, ajout.lastError().text());
            return false;
        }
    }

    return true;
}

namespace CashfloodImport
{
    bool importerTout(const QSqlDatabase &db,
                      const QString &dossier,
                      QString *erreur)
    {
        if (!db.isValid() || !db.isOpen()) {
            definirErreurImport(erreur, "La connexion SQLite n'est pas ouverte.");
            return false;
        }

        if (!db.transaction()) {
            definirErreurImport(erreur, db.lastError().text());
            return false;
        }

        for (const ImportTableInfo &table : importTables) {
            if (!importerTable(db, table, dossier, erreur)) {
                db.rollback();
                return false;
            }
        }

        if (!db.commit()) {
            definirErreurImport(erreur, db.lastError().text());
            db.rollback();
            return false;
        }

        return true;
    }
}
