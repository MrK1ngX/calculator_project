#include "calculator.hpp"
#include "formula_operation.hpp"
#include "formula_storage.hpp"
#include "parser.hpp"

#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace calc {

double Calculator::evaluate(const std::string& expression) const {
    return Parser(*this, expression).run();
}

void Calculator::registerOperation(std::string name, std::shared_ptr<const Operation> operation) {
    if (operation && operation->isFormula()) {
        throw std::invalid_argument("Для регистрации формулы используйте addFormula");
    }
    registry_.add(std::move(name), std::move(operation));
}

void Calculator::addFormula(const std::string& name, int arity, const std::string& formula) {
    registry_.add(name, std::make_shared<FormulaOperation>(*this, arity, formula));
}

void Calculator::removeFormula(const std::string& name) {
    registry_.removeFormula(name);
}

void Calculator::save(const std::filesystem::path& path) const {
    FormulaStorage(path).save(registry_);
}

void Calculator::load(const std::filesystem::path& path) {
    FormulaStorage(path).load(*this);
}

std::string Calculator::format(double value) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(15) << (value == 0 ? 0 : value);
    return out.str();
}

}
