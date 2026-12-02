#include "aboutdialog.h"
#include <QDialogButtonBox>
#include <QLabel>
#include <QTextBrowser>
#include <QVBoxLayout>

AboutDialog::AboutDialog(bool sombre, QWidget *parent) : QDialog(parent) {
    setWindowTitle("À propos de Ca$hfl00d");
       resize(580, 640);

       const QString fond   = sombre ? "#0f172a" : "#ffffff";
       const QString texte  = sombre ? "#e2e8f0" : "#1f2937";
       const QString accent = sombre ? "#93c5fd" : "#1e3a8a";
       const QString doux   = sombre ? "#94a3b8" : "#64748b";

       setStyleSheet(QString("QDialog { background-color: %1; }").arg(fond));

       auto *layout = new QVBoxLayout(this);
       layout->setContentsMargins(20, 18, 20, 14);
       layout->setSpacing(10);

       auto *titre = new QLabel("💸 Ca$hfl00d", this);
       titre->setAlignment(Qt::AlignCenter);
       titre->setStyleSheet(QString("font-size: 26px; font-weight: bold; color: %1;").arg(accent));
       layout->addWidget(titre);

       auto *sousTitre = new QLabel("Gestion financière personnelle · Version 1.0", this);
       sousTitre->setAlignment(Qt::AlignCenter);
       sousTitre->setStyleSheet(QString("font-size: 12px; color: %1;").arg(doux));
       layout->addWidget(sousTitre);

       auto *contenu = new QTextBrowser(this);
       contenu->setFrameShape(QFrame::NoFrame);
       contenu->setStyleSheet(QString("QTextBrowser { background: transparent; color: %1; font-size: 13px; }").arg(texte));
       contenu->setHtml(QString(
           "<p>Ca$hfl00d vous aide à savoir où passe votre argent : suivez vos comptes, "
           "enregistrez vos transactions et gardez vos dépenses sous contrôle grâce aux budgets.</p>"

           "<h3 style='color:%1;'>Fonctionnalités</h3>"
           "<ul>"
           "<li><b>Comptes</b> : création, modification, suppression et réorganisation "
           "(monter / descendre), avec solde initial, solde actuel et solde total.</li>"
           "<li><b>Transactions</b> : ajout, modification et suppression de revenus et de dépenses, "
           "avec catégorie et description.</li>"
           "<li><b>Recherche et filtres</b> : par mot-clé, type, compte, catégorie et période.</li>"
           "<li><b>Catégories</b> : personnalisables avec un code couleur.</li>"
           "<li><b>Budgets</b> : plafonds hebdomadaires, mensuels ou annuels sur une ou plusieurs "
           "catégories, avec barre de progression et alerte de dépassement.</li>"
           "<li><b>Tableau de bord</b> : indicateurs clés et graphique des dépenses sur la page d'accueil.</li>"
           "<li><b>Thème clair / sombre</b> et menu latéral repliable.</li>"
           "</ul>"

           "<h3 style='color:%1;'>Gestion des données</h3>"
           "<ul>"
           "<li>Import et export des transactions au format <b>CSV</b>.</li>"
           "<li>Sauvegarde complète et restauration au format <b>JSON</b>.</li>"
           "<li>Chargement de <b>données de démonstration</b>.</li>"
           "<li>Réinitialisation de l'application (retour à l'état initial).</li>"
           "</ul>"

           "<h3 style='color:%1;'>Technologies</h3>"
           "<p>C++17 · Qt 5.12 (Widgets) · SQLite — les données sont enregistrées localement "
           "et conservées d'une session à l'autre.</p>"

           "<h3 style='color:%1;'>Équipe</h3>"
           "<p>Groupe n° 11<br> ADJEHOUNOU BelleVilla Princesse<br> AHOUANSOU Mahutin Daniel D.<br> ISSA CHABI OLATOUNDJI Rilwane<br> SOHIZOUN Ben<br></p>"
       ).arg(accent));
       layout->addWidget(contenu, 1);

       auto *boutons = new QDialogButtonBox(QDialogButtonBox::Close, this);
       connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
       layout->addWidget(boutons);
}
