#include "serviceimportexport.h"

#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDate>
#include <QHash>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace {
void configurerFluxUtf8(QTextStream &flux)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    flux.setEncoding(QStringConverter::Utf8);
#else
    flux.setCodec("UTF-8");
#endif
}

QString echapperCsv(const QString &champ)
{
    QString copie = champ;
    copie.replace('"', "\"\"");
    if (copie.contains(';') || copie.contains(',') || copie.contains('"') || copie.contains('\n')) {
        return '"' + copie + '"';
    }
    return copie;
}

QStringList decouperLigneCsv(const QString &ligne)
{
    QStringList champs;
    QString courant;
    bool entreGuillemets = false;

    for (int i = 0; i < ligne.size(); ++i) {
        const QChar c = ligne.at(i);
        if (c == '"') {
            if (entreGuillemets && i + 1 < ligne.size() && ligne.at(i + 1) == '"') {
                courant.append('"');
                ++i;
            } else {
                entreGuillemets = !entreGuillemets;
            }
        } else if (c == ';' && !entreGuillemets) {
            champs.append(courant);
            courant.clear();
        } else {
            courant.append(c);
        }
    }
    champs.append(courant);
    return champs;
}
} // namespace

bool serviceImportExport::exporterTransactionsCsv(const QString &cheminFichier,
                                                  OperationDao &operationDao,
                                                  CompteDao &compteDao,
                                                  CategorieDao &categorieDao,
                                                  QString *erreur) const
{
    QFile fichier(cheminFichier);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (erreur) {
            *erreur = "Impossible d'ouvrir le fichier en écriture : " + fichier.errorString();
        }
        return false;
    }

    QTextStream flux(&fichier);
    configurerFluxUtf8(flux);

    QHash<int, QString> mapComptes;
    for (const Compte &c : compteDao.lister()) {
        mapComptes.insert(c.id(), c.nom());
    }

    QHash<int, QString> mapCategories;
    for (const Categorie &cat : categorieDao.lister()) {
        mapCategories.insert(cat.id(), cat.nom());
    }

    const QList<Operation> operations = operationDao.lister();

    flux << "Id;Type;Compte;Categorie;Description;Montant;Date\n";
    for (const Operation &op : operations) {
        const QString nomCompte = mapComptes.value(op.idCompte(), QString::number(op.idCompte()));
        const QString nomCat = (op.idCategorie() > 0)
            ? mapCategories.value(op.idCategorie(), "Sans catégorie")
            : "Sans catégorie";

        flux << op.id() << ";"
             << echapperCsv(op.type()) << ";"
             << echapperCsv(nomCompte) << ";"
             << echapperCsv(nomCat) << ";"
             << echapperCsv(op.description()) << ";"
             << QString::number(op.montant(), 'f', 2) << ";"
             << echapperCsv(op.date().toString(Qt::ISODate)) << "\n";
    }

    fichier.close();
    return true;
}

int serviceImportExport::importerTransactionsCsv(const QString &cheminFichier,
                                               OperationDao &operationDao,
                                               CompteDao &compteDao,
                                               CategorieDao &categorieDao,
                                               QString *erreur) const
{
    QFile fichier(cheminFichier);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (erreur) {
            *erreur = "Impossible d'ouvrir le fichier en lecture : " + fichier.errorString();
        }
        return -1;
    }

    QTextStream flux(&fichier);
    configurerFluxUtf8(flux);

    QHash<QString, int> compteParNom;
    for (const Compte &c : compteDao.lister()) {
        compteParNom.insert(c.nom().trimmed().toLower(), c.id());
    }

    QHash<QString, int> categorieParNom;
    for (const Categorie &cat : categorieDao.lister()) {
        categorieParNom.insert(cat.nom().trimmed().toLower(), cat.id());
    }

    int importees = 0;
    bool premiereLigne = true;

    while (!flux.atEnd()) {
        const QString ligne = flux.readLine();
        if (ligne.trimmed().isEmpty()) {
            continue;
        }
        if (premiereLigne) {
            premiereLigne = false;
            if (ligne.contains("Type;", Qt::CaseInsensitive) && ligne.contains("Montant", Qt::CaseInsensitive)) {
                continue;
            }
        }

        const QStringList cols = decouperLigneCsv(ligne);
        if (cols.size() < 7) {
            continue;
        }

        const QString typeBrut = cols.at(1).trimmed().toLower();
        const QString nomCompte = cols.at(2).trimmed().toLower();
        const QString nomCategorie = cols.at(3).trimmed().toLower();
        const QString description = cols.at(4).trimmed();
        bool okMontant = false;
        const double montant = cols.at(5).trimmed().replace(',', '.').toDouble(&okMontant);
        const QDate dateOp = QDate::fromString(cols.at(6).trimmed(), Qt::ISODate);

        if (!okMontant || montant <= 0.0 || !dateOp.isValid()) {
            continue;
        }

        const int idCompte = compteParNom.value(nomCompte, -1);
        if (idCompte <= 0) {
            continue;
        }

        const int idCategorie = (nomCategorie.isEmpty() || nomCategorie == "sans catégorie" || nomCategorie == "aucune")
            ? 0
            : categorieParNom.value(nomCategorie, 0);

        Operation op;
        op.setType((typeBrut == "revenu") ? "revenu" : "depense");
        op.setIdCompte(idCompte);
        op.setIdCategorie(idCategorie);
        op.setDescription(description);
        op.setMontant(montant);
        op.setDate(dateOp);

        if (operationDao.inserer(op)) {
            ++importees;
        }
    }

    fichier.close();
    return importees;
}

bool serviceImportExport::exporterSauvegardeJson(const QString &cheminFichier,
                                                 CompteDao &compteDao,
                                                 CategorieDao &categorieDao,
                                                 OperationDao &operationDao,
                                                 BudgetDao *budgetDao,
                                                 QString *erreur) const
{
    QJsonArray arrComptes;
    for (const Compte &c : compteDao.lister()) {
        QJsonObject obj;
        obj["id"] = c.id();
        obj["nom"] = c.nom();
        obj["type"] = c.type();
        obj["soldeInitial"] = c.soldeInitial();
        obj["ordre"] = c.ordre();
        arrComptes.append(obj);
    }

    QJsonArray arrCategories;
    for (const Categorie &cat : categorieDao.lister()) {
        QJsonObject obj;
        obj["id"] = cat.id();
        obj["nom"] = cat.nom();
        obj["couleur"] = cat.couleur();
        arrCategories.append(obj);
    }

    QJsonArray arrBudgets;
    if (budgetDao) {
        for (const Budget &b : budgetDao->lister()) {
            QJsonObject obj;
            obj["id"] = b.id();
            obj["nom"] = b.nom();
            obj["plafond"] = b.plafond();
            obj["periode"] = b.periode();
            QJsonArray arrCats;
            for (int idCat : b.categories()) {
                arrCats.append(idCat);
            }
            obj["categories"] = arrCats;
            arrBudgets.append(obj);
        }
    }

    QJsonArray arrOperations;
    for (const Operation &op : operationDao.lister()) {
        QJsonObject obj;
        obj["id"] = op.id();
        obj["type"] = op.type();
        obj["idCompte"] = op.idCompte();
        obj["idCategorie"] = op.idCategorie();
        obj["description"] = op.description();
        obj["montant"] = op.montant();
        obj["date"] = op.date().toString(Qt::ISODate);
        arrOperations.append(obj);
    }

    QJsonObject racine;
    racine["application"] = "Ca$hfl00d";
    racine["comptes"] = arrComptes;
    racine["categories"] = arrCategories;
    racine["budgets"] = arrBudgets;
    racine["operations"] = arrOperations;

    QFile fichier(cheminFichier);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (erreur) {
            *erreur = "Impossible d'écrire la sauvegarde JSON : " + fichier.errorString();
        }
        return false;
    }

    fichier.write(QJsonDocument(racine).toJson(QJsonDocument::Indented));
    fichier.close();
    return true;
}
