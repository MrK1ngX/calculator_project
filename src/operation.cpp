#include "operation.hpp"
#include "parser.hpp"

#include <algorithm>
#include <stdexcept>

double Operation::run(const Calculator& calculator, const std::vector<double>& args, int depth) const {
    if (args.size() != static_cast<std::size_t>(arity_)) {
        throw std::invalid_argument("Неверное число аргументов");
    }
    return execute(calculator, args, depth);
}

BuiltinOperation::BuiltinOperation(OneArgument function)
    : Operation(1), one_(function) {}

BuiltinOperation::BuiltinOperation(TwoArguments function)
    : Operation(2), two_(function) {}

double BuiltinOperation::execute(const Calculator&, const std::vector<double>& args, int) const {
    if (arity() == 1) return one_(args[0]);
    return two_(args[0], args[1]);
}

FormulaOperation::FormulaOperation(const Calculator& calculator, int arity, const std::string& text)
    : Operation(arity), formula_(text) {
    if (text.empty() || text.find_first_of("\t\r\n") != std::string::npos) {
        throw std::runtime_error("Введите формулу в одной строке");
    }
    dependencies_ = Parser::validate(calculator, formula_, arity);
}

bool FormulaOperation::dependsOn(const std::string& name) const {
    return std::find(dependencies_.begin(), dependencies_.end(), name) != dependencies_.end();
}

double FormulaOperation::execute(const Calculator& calculator,
                                 const std::vector<double>& args, int depth) const {
    return Parser(calculator, formula_, args, depth + 1).run();
}
