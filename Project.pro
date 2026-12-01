QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
INCLUDEPATH += $$PWD/dao
SOURCES += \
    budget.cpp \
    budgetdao.cpp \
    budgetservice.cpp\
    budgetwidget.cpp\
    budgetdialog.cpp \
    categoriewidget.cpp \
    categorie.cpp \
    categoriedao.cpp \
    compte.cpp \
    comptedao.cpp \
    compteoperationservice.cpp \
    compteservice.cpp \
    databasemanager.cpp \
    main.cpp \
    mainwindow.cpp \
    operation.cpp \
    operationdao.cpp \
    comptedialog.cpp \
    comptewidget.cpp \
    operationservice.cpp \
    transactiondialog.cpp \
    transactionwidget.cpp \
    validateur.cpp

HEADERS += \
    budget.h \
    budgetdao.h \
    budgetservice.h\
    budgetwidget.h\
    budgetdialog.h \
    categorie.h \
    categoriedao.h \
    categoriewidget.h \
    compte.h \
    comptedao.h \
    compteoperationservice.h \
    compteservice.h \
    databasemanager.h \
    mainwindow.h \
    operation.h \
    operationdao.h \
    comptedialog.h \
    comptewidget.h \
    operationservice.h \
    transactiondialog.h \
    transactionwidget.h \
    validateur.h

FORMS += \
    mainwindow.ui \
    comptewidget.ui \
    comptedialog.ui \
    budgetdialog.ui\
    categoriewidget.ui\
    transactiondialog.ui \
    budgetwidget.ui\
    transactionwidget.ui
    # Default rules for deployment.
    qnx: target.path = /tmp/$${TARGET}/bin
    else: unix:!android: target.path = /opt/$${TARGET}/bin
    !isEmpty(target.path): INSTALLS += target

    DISTFILES += \
    schema.sql

    Ressources.qrc

RESOURCES += \
    Ressources.qrc
