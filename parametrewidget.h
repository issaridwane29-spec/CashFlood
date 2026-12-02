#ifndef PARAMETRESWIDGET_H
#define PARAMETRESWIDGET_H

#include <QWidget>

class QVBoxLayout;
class CompteDao;
class CategorieDao;
class OperationDao;
class BudgetDao;

class ParametreWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ParametreWidget(QWidget *parent = nullptr);

    void setDaos(CompteDao *compteDao, CategorieDao *categorieDao,
                 OperationDao *operationDao, BudgetDao *budgetDao);
    void appliquerTheme(bool sombre);

signals:
    // Émis après toute opération qui modifie les données
    void donneesModifiees();
    void quitterDemande();

private slots:
    void onExporterCsv();
    void onImporterCsv();
    void onExporterJson();
    void onRestaurerJson();
    void onChargerDemo();
    void onReinitialiser();
    void onAPropos();

private:
    void construireInterface();
    void ajouterAction(const QString &texte, const char *slot, bool danger = false);
    bool confirmerRemplacement(const QString &titre, const QString &detail);

    QWidget *m_carte = nullptr;
    QVBoxLayout *m_layoutCarte = nullptr;
    bool m_sombre = false;

    CompteDao *m_compteDao = nullptr;
    CategorieDao *m_categorieDao = nullptr;
    OperationDao *m_operationDao = nullptr;
    BudgetDao *m_budgetDao = nullptr;
};

#endif // PARAMETRESWIDGET_H
