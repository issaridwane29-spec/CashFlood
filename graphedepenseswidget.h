#ifndef GRAPHEDEPENSESWIDGET_H
#define GRAPHEDEPENSESWIDGET_H

#include <QWidget>
#include <QString>
#include <QVector>
#include <QColor>
#include "operationdao.h"
#include "categoriedao.h"

class GrapheDepensesWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GrapheDepensesWidget(QWidget *parent = nullptr);

    void setDaos(OperationDao *operationDao, CategorieDao *categorieDao);
    void setThemeSombre(bool sombre);
    void rafraichirDonnees();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct EntreeGraphe {
        QString nom;
        double montant = 0.0;
        QColor couleur;
    };

    OperationDao *m_operationDao = nullptr;
    CategorieDao *m_categorieDao = nullptr;
    bool m_themeSombre = false;
    QVector<EntreeGraphe> m_entrees;
};

#endif // GRAPHEDEPENSESWIDGET_H
