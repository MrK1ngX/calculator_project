#include "operation.hpp"
#include "parser.hpp"

#include <stdexcept>
#include <utility>

namespace calc {

BuiltinOperation::BuiltinOperation(int arity, std::function<double(const std::vector<double>&)> function)
    : Operation(arity), function_(std::move(function)) {}

double BuiltinOperation::execute(const Calculator&, const std::vector<double>& args, int) const {
    return function_(args);
}

FormulaOperation::FormulaOperation(const Calculator& calculator, int arity, const std::string& text)
    : Operation(arity) {
    if (text.empty() || text.find_first_of("\t\r\n") != std::string::npos) {
        throw std::runtime_error("Введите формулу в одной строке");
    }
    formula = text;
    dependencies = Parser::validate(calculator, formula, arity);
}

double FormulaOperation::execute(const Calculator& calculator,
                                 const std::vector<double>& args, int depth) const {
    return Parser(calculator, formula, args, depth + 1).run();
}

}
