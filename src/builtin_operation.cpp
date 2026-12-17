#include "builtin_operation.hpp"

#include <stdexcept>
#include <utility>

namespace calc {

BuiltinOperation::BuiltinOperation(int arity, std::string description, Action action)
    : Operation(arity, std::move(description)), action_(std::move(action)) {
    if (!action_) throw std::invalid_argument("Не задан обработчик операции");
}

double BuiltinOperation::execute(const Calculator&, const std::vector<double>& args, int) const {
    return action_(args);
}

}
