#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QTimer>
#include <QWidget>
#include <QFrame>
#include <QWidget>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include "graphedepenseswidget.h"
#include "comptedao.h"
#include "operationdao.h"
#include "categoriedao.h"
#include "comptewidget.h"
#include "transactionwidget.h"
#include "budgetdao.h"
#include "budgetwidget.h"
#include "categoriewidget.h"
#include "serviceimportexport.h"
#include "parametrewidget.h"
#include <QPushButton>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class IconeRotativeWidget : public QWidget
{
public:
    explicit IconeRotativeWidget(const QString &cheminIcone = ":/icons/faviconCashflood.svg",
                                 int taille = 110,
                                 QWidget *parent = nullptr)
        : QWidget(parent)
        , m_taille(taille)
    {
        setFixedSize(m_taille + 16, m_taille + 16);
        m_pixmapSource = QIcon(cheminIcone).pixmap(m_taille, m_taille);

        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() {
            m_angle = (m_angle + 6) % 360;
            update();
        });
        timer->start(25);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_pixmapSource.isNull()) {
            return;
        }

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        painter.translate(width() / 2.0, height() / 2.0);
        painter.rotate(m_angle);
        painter.drawPixmap(qRound(-m_pixmapSource.width() / 2.0),
                           qRound(-m_pixmapSource.height() / 2.0),
                           m_pixmapSource);
    }

private:
    QPixmap m_pixmapSource;
    int m_taille = 110;
    int m_angle = 0;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void initialiserEcranDemarrage();
    void initialiserPageAccueil();
    void initialiserNavigationPrincipale();
    void configurerTableauTransactions();
    void mettreAJourMenuLateral();
    void afficherPagePrincipale(int indexPage);
    void actualiserStatsCategoriesEtBudgets(QWidget *conteneurAccueil, const QString &couleurNeutre, const QString &couleurAlerte);
    void rafraichirToutesLesPages();
    void appliquerTheme(bool sombre);
    void appliquerApparence();
    void chargerPreferencesApparence();
    void sauvegarderPreferencesApparence() const;
    void basculerZoom();

    enum Page {
            PageAccueil,       // 0
            PageComptes,       // 1
            PageTransactions,  // 2
            PageCategories,    // 3
            PageBudgets,       // 4
            PageParametres     // 5
        };

    Ui::MainWindow *ui;
    QStackedWidget *m_stackPages = nullptr;
    QPushButton *m_btnZoom = nullptr;
    QWidget *m_accueilWidget = nullptr;
    CompteDao m_compteDao;
    OperationDao m_operationDao;
    CategorieDao m_categorieDao;
    BudgetDao m_budgetDao;
    BudgetWidget *m_budgetWidget = nullptr;
    CategorieWidget *m_categorieWidget = nullptr;
    IconeRotativeWidget *m_iconeDemarrage = nullptr;

    CompteWidget *m_compteWidget = nullptr;
    TransactionWidget *m_transactionWidget = nullptr;
    ParametreWidget *m_parametreWidget = nullptr;

    bool m_menuEtendu = false;
    int m_progression = 0;
    bool m_themeSombre = false;
    QString m_couleurAccent = "#2563eb"; // bleu par défaut
    int m_taillePolicePt = 10;

    QFrame *m_frameGrapheAccueil = nullptr;
    GrapheDepensesWidget *m_grapheDepenses = nullptr;
};

#endif // MAINWINDOW_H
