#include "theme.h"

bool Theme::sombre = false;

void Theme::appliquerClair(QApplication &application)
{
    application.setStyleSheet(R"(
        QWidget {
            background-color: #F5F6FA;
            color: #202432;
            font-family: Arial;
            font-size: 10pt;
        }

        QMainWindow, QDialog {
            background-color: #F5F6FA;
        }

        QPushButton {
            background-color: #FFFFFF;
            color: #202432;
            border: 1px solid #D5D9E2;
            border-radius: 6px;
            padding: 8px 14px;
        }

        QPushButton:hover {
            background-color: #E8ECF5;
        }

        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox,
        QSpinBox, QDoubleSpinBox, QDateEdit {
            background-color: #FFFFFF;
            color: #202432;
            border: 1px solid #D5D9E2;
            border-radius: 5px;
            padding: 6px;
        }

        QTableWidget, QTableView, QTreeWidget, QListWidget {
            background-color: #FFFFFF;
            alternate-background-color: #F0F2F7;
            color: #202432;
            gridline-color: #D5D9E2;
            selection-background-color: #DCE7FF;
            selection-color: #172B55;
            border: 1px solid #D5D9E2;
        }

        QHeaderView::section {
            background-color: #E9EDF5;
            color: #202432;
            padding: 7px;
            border: 1px solid #D5D9E2;
        }

        QMenuBar, QMenu {
            background-color: #FFFFFF;
            color: #202432;
        }

        QMenu::item:selected {
            background-color: #DCE7FF;
        }

        QToolTip {
            background-color: #202432;
            color: #FFFFFF;
            border: 1px solid #202432;
            padding: 4px;
        }
    )");

    sombre = false;
}

void Theme::appliquerSombre(QApplication &application)
{
    application.setStyleSheet(R"(
        QWidget {
            background-color: #20232B;
            color: #F1F3F8;
            font-family: Arial;
            font-size: 10pt;
        }

        QMainWindow, QDialog {
            background-color: #20232B;
        }

        QPushButton {
            background-color: #303541;
            color: #F1F3F8;
            border: 1px solid #454C5B;
            border-radius: 6px;
            padding: 8px 14px;
        }

        QPushButton:hover {
            background-color: #41495A;
        }

        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox,
        QSpinBox, QDoubleSpinBox, QDateEdit {
            background-color: #2B303B;
            color: #F1F3F8;
            border: 1px solid #454C5B;
            border-radius: 5px;
            padding: 6px;
        }

        QTableWidget, QTableView, QTreeWidget, QListWidget {
            background-color: #292E38;
            alternate-background-color: #303642;
            color: #F1F3F8;
            gridline-color: #454C5B;
            selection-background-color: #465B82;
            selection-color: #FFFFFF;
            border: 1px solid #454C5B;
        }

        QHeaderView::section {
            background-color: #343B49;
            color: #F1F3F8;
            padding: 7px;
            border: 1px solid #454C5B;
        }

        QMenuBar, QMenu {
            background-color: #292E38;
            color: #F1F3F8;
        }

        QMenu::item:selected {
            background-color: #465B82;
        }

        QToolTip {
            background-color: #F1F3F8;
            color: #20232B;
            border: 1px solid #F1F3F8;
            padding: 4px;
        }
    )");

    sombre = true;
}

void Theme::basculer(QApplication &application)
{
    if (sombre) {
        appliquerClair(application);
    } else {
        appliquerSombre(application);
    }
}

bool Theme::estSombre()
{
    return sombre;
}
