#pragma once

#include "operation.hpp"

#include <functional>

namespace calc {

class BuiltinOperation final : public Operation {
public:
    using Action = std::function<double(const std::vector<double>&)>;

    BuiltinOperation(int arity, std::string description, Action action);

private:
    double execute(const Calculator&, const std::vector<double>& args, int depth) const override;

    const Action action_;
};

}
