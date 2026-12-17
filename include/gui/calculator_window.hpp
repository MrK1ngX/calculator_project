#pragma once

#include "calculator_session.hpp"

#include <QWidget>

#include <filesystem>

class QLabel;

namespace gui {

class CalculatorPanel;
class OperationsPanel;

class CalculatorWindow final : public QWidget {
public:
    explicit CalculatorWindow(std::filesystem::path storage);

private:
    void calculate(const QString& expression);
    void addFormula(const QString& name, int arity, const QString& formula);
    void removeFormula(const QString& name);
    void showStatus(const QString& message);
    void showError(const QString& message);

    calc::CalculatorSession session_;
    CalculatorPanel* calculator_;
    OperationsPanel* operations_;
    QLabel* status_;
    QLabel* error_;
};

}
