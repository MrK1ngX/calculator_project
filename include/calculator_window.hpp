#pragma once

#include <QWidget>
#include "calculator.hpp"

class QLabel;
class QLineEdit;
class QListWidget;
class QComboBox;
class QVBoxLayout;

namespace gui {

class CalculatorWindow : public QWidget {
public:
    explicit CalculatorWindow(std::filesystem::path file);

private:
    void makeCalculator(QVBoxLayout* layout);
    void makeOperations(QVBoxLayout* layout);
    void calculate();
    void addFormula();
    void removeFormula();
    void insertOperation();
    void refreshOperations(const QString& selected = {});

    calc::Calculator calculator_;
    QLineEdit* expression_;
    QLineEdit* result_;
    QListWidget* history_;
    QLabel* error_;
    QComboBox* operations_;
    QLineEdit* name_;
    QComboBox* arity_;
    QLineEdit* formula_;
};

}
