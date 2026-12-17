#include "calculator_session.hpp"

#include <stdexcept>
#include <utility>

namespace calc {

CalculatorSession::CalculatorSession(std::filesystem::path path) : path_(std::move(path)) {}

void CalculatorSession::load() {
    if (path_.empty()) throw std::runtime_error("Не найден каталог данных пользователя");
    Calculator candidate;
    candidate.load(path_);
    calculator_ = std::move(candidate);
}

void CalculatorSession::addFormula(const std::string& name, int arity, const std::string& formula) {
    auto candidate = calculator_;
    candidate.addFormula(name, arity, formula);
    if (candidate.formulaCount() > Calculator::maxSavedFormulas) {
        throw std::runtime_error("Допускается не более 256 пользовательских операций");
    }
    commit(std::move(candidate));
}

void CalculatorSession::removeFormula(const std::string& name) {
    auto candidate = calculator_;
    candidate.removeFormula(name);
    commit(std::move(candidate));
}

void CalculatorSession::commit(Calculator candidate) {
    if (path_.empty()) throw std::runtime_error("Не найден каталог данных пользователя");
    if (path_.has_parent_path()) std::filesystem::create_directories(path_.parent_path());
    candidate.save(path_);
    calculator_ = std::move(candidate);
}

}
