#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H

#include <QDialog>

class AboutDialog : public QDialog
{
public:
    explicit AboutDialog(bool sombre, QWidget *parent = nullptr);
};

#endif // ABOUTDIALOG_H
