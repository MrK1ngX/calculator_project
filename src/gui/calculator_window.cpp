#include "gui/calculator_window.hpp"
#include "gui/calculator_panel.hpp"
#include "gui/operations_panel.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <exception>
#include <utility>

namespace gui {
namespace {

constexpr auto calculatorStyle = R"(
    QWidget#calculator { background: #0f172a; }
    QWidget { color: #ecf2fb; font: 14px "Segoe UI"; }
    QFrame#operationsPanel { background: #182336; border-radius: 12px; }
    QLabel#title { font-size: 30px; font-weight: 600; }
    QLabel#sectionTitle { color: #9aadc4; font-weight: 600; }
    QLabel#error { color: #ffaaaa; }
    QLineEdit, QComboBox, QListWidget {
        background: #222f43; border: 1px solid #394b63;
        border-radius: 6px; padding: 6px 9px;
        selection-background-color: #426183; selection-color: #ffffff;
    }
    QLineEdit#result {
        color: #46d3b2; font-size: 29px; font-weight: 600;
        background: transparent; padding-left: 0; border: 1px solid transparent;
    }
    QLineEdit:focus, QComboBox:focus, QListWidget:focus { border-color: #46d3b2; }
    QLineEdit#result:focus { border-color: #394b63; }
    QComboBox QAbstractItemView {
        background: #222f43; color: #ecf2fb;
        selection-background-color: #426183; selection-color: #ffffff;
    }
    QPushButton {
        background: #222f43; border: 1px solid transparent;
        border-radius: 6px; padding: 6px 9px;
    }
    QPushButton:hover { background: #30425a; }
    QPushButton:pressed { background: #3a526e; }
    QPushButton:focus { border-color: #9aadc4; }
    QPushButton[primary="true"] { background: #46d3b2; color: #0f172a; font-weight: 600; }
    QPushButton[primary="true"]:hover { background: #6de0c6; }
    QPushButton[primary="true"]:pressed { background: #2fad92; }
    QPushButton[primary="true"]:focus { border-color: #ecf2fb; }
    QPushButton:disabled { color: #9aadc4; background: #222f43; }
)";

}

CalculatorWindow::CalculatorWindow(std::filesystem::path storage) : session_(std::move(storage)) {
    setObjectName("calculator");
    setWindowTitle(QStringLiteral("Калькулятор — расширяемые операции"));
    setStyleSheet(QLatin1String(calculatorStyle));
    resize(960, 660);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 19, 26, 16);
    root->setSpacing(13);

    auto* title = new QLabel(QStringLiteral("Калькулятор"));
    title->setObjectName("title");
    root->addWidget(title);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(24);
    calculator_ = new CalculatorPanel;
    operations_ = new OperationsPanel;
    columns->addWidget(calculator_, 1);
    columns->addWidget(operations_, 0, Qt::AlignTop);
    root->addLayout(columns, 1);

    status_ = new QLabel;
    error_ = new QLabel;
    error_->setObjectName("error");
    for (auto* message : {status_, error_}) {
        message->setTextFormat(Qt::PlainText);
        message->setWordWrap(true);
        message->hide();
        root->addWidget(message);
    }

    connect(calculator_, &CalculatorPanel::calculationRequested, this, &CalculatorWindow::calculate);
    connect(calculator_, &CalculatorPanel::statusChanged, this, &CalculatorWindow::showStatus);
    connect(operations_, &OperationsPanel::insertRequested, calculator_, &CalculatorPanel::insertOperation);
    connect(operations_, &OperationsPanel::addRequested, this, &CalculatorWindow::addFormula);
    connect(operations_, &OperationsPanel::removeRequested, this, &CalculatorWindow::removeFormula);

    try {
        session_.load();
    } catch (const std::exception& exception) {
        showError(QStringLiteral("Файл операций не загружен: ") + QString::fromUtf8(exception.what()));
    }
    operations_->refresh(session_.calculator().operations());
    calculator_->setFocus();
}

void CalculatorWindow::showStatus(const QString& message) {
    error_->hide();
    status_->setText(message);
    status_->setVisible(!message.isEmpty());
}

void CalculatorWindow::showError(const QString& message) {
    status_->hide();
    error_->setText(message);
    error_->show();
}

void CalculatorWindow::calculate(const QString& expression) {
    try {
        const double value = session_.calculator().evaluate(expression.toStdString());
        calculator_->showResult(expression, QString::fromStdString(calc::Calculator::format(value)));
        showStatus({});
    } catch (const std::exception& exception) {
        showError(QString::fromUtf8(exception.what()));
    }
}

void CalculatorWindow::addFormula(const QString& name, int arity, const QString& formula) {
    try {
        session_.addFormula(name.toStdString(), arity, formula.toStdString());
        operations_->refresh(session_.calculator().operations(), name);
        showStatus(QStringLiteral("Операция добавлена и сохранена. Используйте её имя в выражении."));
    } catch (const std::exception& exception) {
        showError(QString::fromUtf8(exception.what()));
    }
}

void CalculatorWindow::removeFormula(const QString& name) {
    try {
        session_.removeFormula(name.toStdString());
        operations_->refresh(session_.calculator().operations());
        showStatus(QStringLiteral("Операция удалена."));
    } catch (const std::exception& exception) {
        showError(QString::fromUtf8(exception.what()));
    }
}

}
