#include "operation.hpp"
#include "parser.hpp"

#include <stdexcept>

namespace calc {

BuiltinOperation::BuiltinOperation(OneArgument function)
    : Operation(1), one_(function) {}

BuiltinOperation::BuiltinOperation(TwoArguments function)
    : Operation(2), two_(function) {}

double BuiltinOperation::execute(const Calculator&, const std::vector<double>& args, int) const {
    if (arity == 1) return one_(args[0]);
    return two_(args[0], args[1]);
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
