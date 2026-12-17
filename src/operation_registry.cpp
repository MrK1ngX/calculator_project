#include "operation_registry.hpp"
#include "builtin_operation.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace calc {
namespace {

bool validName(const std::string& name) {
    if (name.empty() || name.size() > 32 || name.front() < 'a' || name.front() > 'z') {
        return false;
    }
    if (name == "x" || name == "y" || name == "pi" || name == "e") {
        return false;
    }
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    });
}

}

OperationRegistry::OperationRegistry() {
    auto unary = [this](std::string name, std::string description, auto fn) {
        add(std::move(name), std::make_shared<BuiltinOperation>(1, std::move(description),
            [fn](const std::vector<double>& a) { return fn(a[0]); }));
    };
    auto binary = [this](std::string name, std::string description, auto fn) {
        add(std::move(name), std::make_shared<BuiltinOperation>(2, std::move(description),
            [fn](const std::vector<double>& a) { return fn(a[0], a[1]); }));
    };
    unary("sqrt", "Квадратный корень", [](double x) { return std::sqrt(x); });
    unary("abs", "Модуль числа", [](double x) { return std::abs(x); });
    unary("sin", "Синус в радианах", [](double x) { return std::sin(x); });
    unary("cos", "Косинус в радианах", [](double x) { return std::cos(x); });
    unary("ln", "Натуральный логарифм", [](double x) { return std::log(x); });
    unary("log", "Десятичный логарифм", [](double x) { return std::log10(x); });
    unary("exp", "Экспонента", [](double x) { return std::exp(x); });
    unary("floor", "Округление вниз", [](double x) { return std::floor(x); });
    unary("ceil", "Округление вверх", [](double x) { return std::ceil(x); });
    binary("pow", "Возведение в степень", [](double x, double y) { return std::pow(x, y); });
    binary("min", "Минимум двух чисел", [](double x, double y) { return std::min(x, y); });
    binary("max", "Максимум двух чисел", [](double x, double y) { return std::max(x, y); });
}

const Operation* OperationRegistry::find(const std::string& name) const {
    const auto entry = operations_.find(name);
    return entry == operations_.end() ? nullptr : entry->second.get();
}

void OperationRegistry::add(std::string name, std::shared_ptr<const Operation> operation) {
    if (!validName(name)) {
        throw std::runtime_error("Имя: до 32 латинских букв, цифр и _, первая буква строчная; x, y, pi, e зарезервированы");
    }
    if (!operation) throw std::invalid_argument("Операция не задана");
    auto [entry, inserted] = operations_.emplace(std::move(name), std::move(operation));
    if (!inserted) throw std::runtime_error("Операция с таким именем уже существует");

    if (entry->second->isFormula()) {
        try {
            formulaNames_.push_back(entry->first);
        } catch (...) {
            operations_.erase(entry);
            throw;
        }
    }
}

void OperationRegistry::removeFormula(const std::string& name) {
    const auto entry = operations_.find(name);
    if (entry == operations_.end() || !entry->second->isFormula()) {
        throw std::runtime_error("Выберите пользовательскую операцию");
    }
    for (const auto& other : formulaNames_) {
        if (operations_.at(other)->dependsOn(name)) {
            throw std::runtime_error("Операция используется другой пользовательской формулой");
        }
    }
    std::erase(formulaNames_, name);
    operations_.erase(entry);
}

}
