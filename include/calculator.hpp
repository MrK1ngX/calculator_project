#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "operation.hpp"

namespace calc {

class Calculator {
public:
    using Operations = std::map<std::string, std::shared_ptr<const Operation>>;

    explicit Calculator(std::filesystem::path file = {});
    double evaluate(const std::string& text) const;
    void addFormula(const std::string& name, int arity, const std::string& text);
    void removeFormula(const std::string& name);
    void load();
    const Operation* findOperation(const std::string& name) const;
    const Operations& operations() const { return operations_; }

private:
    void registerFormula(const std::string& name, int arity, const std::string& text);
    void save() const;

    std::filesystem::path file_;
    Operations operations_;
    std::vector<std::string> formulaNames_;
};

}
