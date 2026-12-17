#pragma once

#include <QWidget>

class QLineEdit;
class QListWidget;

namespace gui {

class CalculatorPanel final : public QWidget {
    Q_OBJECT

public:
    explicit CalculatorPanel(QWidget* parent = nullptr);

    void showResult(const QString& expression, const QString& answer);
    void insertOperation(const QString& name, int arity);

signals:
    void calculationRequested(const QString& expression);
    void statusChanged(const QString& message);

private:
    void insertText(const QString& text);
    void requestCalculation();

    QLineEdit* expression_;
    QLineEdit* result_;
    QListWidget* history_;
};

}
