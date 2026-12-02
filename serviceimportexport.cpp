#include "serviceimportexport.h"

#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDate>
#include <QHash>
#include <QtGlobal>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonParseError>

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

/************************************************************
 ============= ECHAPPER EN CSV ==========
************************************************************/

QString echapperCsv(const QString &champ)
{
    QString copie = champ;
    copie.replace('"', "\"\"");
    if (copie.contains(';') || copie.contains(',') || copie.contains('"') || copie.contains('\n')) {
        return '"' + copie + '"';
    }
    return copie;
}

/************************************************************
 ============= DECOUPER LES LIGNES EN CSV ==========
************************************************************/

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

/************************************************************
 ============= EXPORTER LES TRANSACI£TIONS EN CSV ==========
************************************************************/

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

/************************************************************
 ============= IMPORTER LES TRANSACTIONS EN CSV ==========
************************************************************/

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
/************************************************************
 ============= EXPORTER UNE SAUVEGARDE EN JSON ==========
************************************************************/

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

/************************************************************
 ============= IMPORTER UNE SAUVEGARDE EN JSON ==========
************************************************************/

int serviceImportExport::importerSauvegardeJson(const QString &cheminFichier, QString *erreur) const
{
    auto echec = [erreur](const QString &message) -> int {
        if (erreur) *erreur = message;
        return -1;
    };

    // ---------- 1. Lecture et validation (la base n'est pas touchée) ----------
    QFile fichier(cheminFichier);
    if (!fichier.open(QIODevice::ReadOnly)) {
        return echec("Impossible d'ouvrir le fichier : " + fichier.errorString());
    }
    QJsonParseError parse;
    const QJsonDocument doc = QJsonDocument::fromJson(fichier.readAll(), &parse);
    fichier.close();
    if (parse.error != QJsonParseError::NoError || !doc.isObject()) {
        return echec("Fichier JSON invalide : " + parse.errorString());
    }

    const QJsonObject racine = doc.object();
    if (racine.value("application").toString() != "Ca$hfl00d"
        || !racine.value("comptes").isArray()
        || !racine.value("categories").isArray()
        || !racine.value("operations").isArray()) {
        return echec("Ce fichier n'est pas une sauvegarde Ca$hfl00d.");
    }

    const QJsonArray arrComptes     = racine.value("comptes").toArray();
    const QJsonArray arrCategories  = racine.value("categories").toArray();
    const QJsonArray arrBudgets     = racine.value("budgets").toArray();
    const QJsonArray arrOperations  = racine.value("operations").toArray();

    QSet<int> idsComptes, idsCategories, idsBudgets;

    for (const QJsonValue &v : arrComptes) {
        const QJsonObject o = v.toObject();
        const int id = o.value("id").toInt();
        if (id <= 0 || idsComptes.contains(id)
            || o.value("nom").toString().trimmed().isEmpty()
            || o.value("type").toString().trimmed().isEmpty()) {
            return echec("Sauvegarde invalide : un compte est incorrect.");
        }
        idsComptes.insert(id);
    }
    for (const QJsonValue &v : arrCategories) {
        const QJsonObject o = v.toObject();
        const int id = o.value("id").toInt();
        if (id <= 0 || idsCategories.contains(id)
            || o.value("nom").toString().trimmed().isEmpty()) {
            return echec("Sauvegarde invalide : une catégorie est incorrecte.");
        }
        idsCategories.insert(id);
    }
    for (const QJsonValue &v : arrBudgets) {
        const QJsonObject o = v.toObject();
        const int id = o.value("id").toInt();
        const QString periode = o.value("periode").toString();
        if (id <= 0 || idsBudgets.contains(id)
            || o.value("nom").toString().trimmed().isEmpty()
            || o.value("plafond").toDouble() <= 0.0
            || (periode != "hebdomadaire" && periode != "mensuel" && periode != "annuel")) {
            return echec("Sauvegarde invalide : un budget est incorrect.");
        }
        idsBudgets.insert(id);
    }
    for (const QJsonValue &v : arrOperations) {
        const QJsonObject o = v.toObject();
        const QString type = o.value("type").toString();
        if ((type != "revenu" && type != "depense")
            || o.value("montant").toDouble() <= 0.0
            || !QDate::fromString(o.value("date").toString(), Qt::ISODate).isValid()
            || !idsComptes.contains(o.value("idCompte").toInt())) {
            return echec("Sauvegarde invalide : une transaction est incorrecte.");
        }
    }

    // ---------- 2. Remplacement des données dans UNE transaction ----------
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen()) {
        return echec("La base de données n'est pas ouverte.");
    }
    if (!db.transaction()) {
        return echec(db.lastError().text());
    }
    auto annuler = [&](const QString &message) -> int {
        db.rollback();
        return echec(message);
    };

    const QStringList tables = {"budget_categorie", "budget", "operation", "categorie", "compte"};
    for (const QString &table : tables) {
        QSqlQuery vider(db);
        if (!vider.exec("DELETE FROM " + table)) {
            return annuler(vider.lastError().text());
        }
    }
    QSqlQuery sequences(db);
    sequences.exec("DELETE FROM sqlite_sequence");   // les identifiants repartent proprement

    QSqlQuery q(db);

    q.prepare("INSERT INTO compte (idcmpt, nomcmpt, typecmpt, soldeinitial, ordreaffichage) "
              "VALUES (:id, :nom, :type, :solde, :ordre)");
    for (const QJsonValue &v : arrComptes) {
        const QJsonObject o = v.toObject();
        q.bindValue(":id", o.value("id").toInt());
        q.bindValue(":nom", o.value("nom").toString().trimmed());
        q.bindValue(":type", o.value("type").toString().trimmed());
        q.bindValue(":solde", o.value("soldeInitial").toDouble());
        q.bindValue(":ordre", o.value("ordre").toInt());
        if (!q.exec()) return annuler("Compte : " + q.lastError().text());
    }

    q.prepare("INSERT INTO categorie (idcat, nomcat, couleur) VALUES (:id, :nom, :couleur)");
    for (const QJsonValue &v : arrCategories) {
        const QJsonObject o = v.toObject();
        QString couleur = o.value("couleur").toString();
        if (couleur.isEmpty()) couleur = "#888888";
        q.bindValue(":id", o.value("id").toInt());
        q.bindValue(":nom", o.value("nom").toString().trimmed());
        q.bindValue(":couleur", couleur);
        if (!q.exec()) return annuler("Catégorie : " + q.lastError().text());
    }

    for (const QJsonValue &v : arrBudgets) {
        const QJsonObject o = v.toObject();
        const int idBudget = o.value("id").toInt();

        q.prepare("INSERT INTO budget (idbud, nombud, plafond, periode) "
                  "VALUES (:id, :nom, :plafond, :periode)");
        q.bindValue(":id", idBudget);
        q.bindValue(":nom", o.value("nom").toString().trimmed());
        q.bindValue(":plafond", o.value("plafond").toDouble());
        q.bindValue(":periode", o.value("periode").toString());
        if (!q.exec()) return annuler("Budget : " + q.lastError().text());

        QSet<int> dejaLiees;
        for (const QJsonValue &c : o.value("categories").toArray()) {
            const int idCat = c.toInt();
            if (!idsCategories.contains(idCat) || dejaLiees.contains(idCat)) continue;
            dejaLiees.insert(idCat);

            q.prepare("INSERT INTO budget_categorie (idbud, idcat) VALUES (:bud, :cat)");
            q.bindValue(":bud", idBudget);
            q.bindValue(":cat", idCat);
            if (!q.exec()) return annuler("Budget/catégorie : " + q.lastError().text());
        }
    }

    q.prepare("INSERT INTO operation (idope, idcmpt, idcat, typeope, montant, dateope, description) "
              "VALUES (:id, :cmpt, :cat, :type, :montant, :date, :desc)");
    for (const QJsonValue &v : arrOperations) {
        const QJsonObject o = v.toObject();
        const int idCat = o.value("idCategorie").toInt();
        const QDate date = QDate::fromString(o.value("date").toString(), Qt::ISODate);

        q.bindValue(":id", o.value("id").toInt());
        q.bindValue(":cmpt", o.value("idCompte").toInt());
        q.bindValue(":cat", idsCategories.contains(idCat) ? QVariant(idCat) : QVariant());
        q.bindValue(":type", o.value("type").toString());
        q.bindValue(":montant", o.value("montant").toDouble());
        q.bindValue(":date", date.toString(Qt::ISODate));
        q.bindValue(":desc", o.value("description").toString());
        if (!q.exec()) return annuler("Transaction : " + q.lastError().text());
    }

    if (!db.commit()) {
        return annuler(db.lastError().text());
    }
    return arrOperations.size();
}
