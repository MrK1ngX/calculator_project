#pragma once

#include "operation.hpp"

namespace calc {

class FormulaOperation final : public Operation {
public:
    FormulaOperation(const Calculator& calculator, int arity, std::string formula);
    bool dependsOn(const std::string& name) const override;

private:
    double execute(const Calculator& calculator, const std::vector<double>& args, int depth) const override;

    std::vector<std::string> dependencies_;
};

}
