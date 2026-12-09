QT       += core gui sql
QT += core gui widgets sql svg

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    aboutdialog.cpp \
    budget.cpp \
    budgetdao.cpp \
    budgetdialog.cpp \
    budgetservice.cpp \
    budgetwidget.cpp \
    categorie.cpp \
    categoriedao.cpp \
    categoriewidget.cpp \
    compte.cpp \
    comptedao.cpp \
    compteoperationservice.cpp \
    compteservice.cpp \
    databasemanager.cpp \
    graphedepenseswidget.cpp \
    historiquevirementsdialog.cpp \
    main.cpp \
    mainwindow.cpp \
    operation.cpp \
    operationdao.cpp \
    comptedialog.cpp \
    comptewidget.cpp \
    parametrewidget.cpp \
    servicedonneesdemo.cpp \
    serviceimportexport.cpp \
    transactiondialog.cpp \
    transactionwidget.cpp \
    validateur.cpp \
    virementdialog.cpp \
    virementservice.cpp

HEADERS += \
    aboutdialog.h \
    budget.h \
    budgetdao.h \
    budgetdialog.h \
    budgetservice.h \
    budgetwidget.h \
    categorie.h \
    categoriedao.h \
    categoriewidget.h \
    compte.h \
    comptedao.h \
    compteoperationservice.h \
    compteservice.h \
    databasemanager.h \
    graphedepenseswidget.h \
    historiquevirementsdialog.h \
    mainwindow.h \
    operation.h \
    operationdao.h \
    comptedialog.h \
    comptewidget.h \
    parametrewidget.h \
    servicedonneesdemo.h \
    serviceimportexport.h \
    transactiondialog.h \
    transactionwidget.h \
    validateur.h \
    virementdialog.h \
    virementservice.h

FORMS += \
    budgetdialog.ui \
    budgetwidget.ui \
    categoriewidget.ui \
    historiquevirementsdialog.ui \
    mainwindow.ui \
    comptewidget.ui \
    comptedialog.ui \
    transactiondialog.ui \
    transactionwidget.ui \
    virementdialog.ui
# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    schema.sql

RESOURCES += \
    Ressources.qrc
