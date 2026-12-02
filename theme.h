#ifndef THEME_H
#define THEME_H

#include <QApplication>

class Theme
{
public:
    static void appliquerClair(QApplication &application);
    static void appliquerSombre(QApplication &application);
    static void basculer(QApplication &application);
    static bool estSombre();

private:
    static bool sombre;
};

#endif
