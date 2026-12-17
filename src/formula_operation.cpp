#include "formula_operation.hpp"
#include "parser.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace calc {

FormulaOperation::FormulaOperation(const Calculator& calculator, int arity, std::string expression)
    : Operation(arity, "Пользовательская формула", std::move(expression)) {
    if (formula().empty() || formula().find_first_of("\t\r\n") != std::string::npos) {
        throw std::runtime_error("Формула должна быть непустой строкой без табуляции");
    }
    dependencies_ = Parser::validate(calculator, formula(), arity);
}

bool FormulaOperation::dependsOn(const std::string& name) const {
    return std::find(dependencies_.begin(), dependencies_.end(), name) != dependencies_.end();
}

double FormulaOperation::execute(const Calculator& calculator, const std::vector<double>& args, int depth) const {
    return Parser(calculator, formula(), args, depth + 1).run();
}

}
