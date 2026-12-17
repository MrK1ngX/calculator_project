#include "operation.hpp"

#include <stdexcept>
#include <utility>

namespace calc {

Operation::Operation(int arity, std::string description, std::string formula)
    : arity_(arity), description_(std::move(description)), formula_(std::move(formula)) {
    if (arity != 1 && arity != 2) {
        throw std::runtime_error("Операция должна иметь один или два аргумента");
    }
}

double Operation::invoke(const Calculator& calculator, const std::vector<double>& args, int depth) const {
    if (args.size() != static_cast<std::size_t>(arity_)) {
        throw std::invalid_argument("Неверное число аргументов операции");
    }
    return execute(calculator, args, depth);
}

}
