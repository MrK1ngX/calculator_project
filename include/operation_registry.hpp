#pragma once

#include "operation.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace calc {

class OperationRegistry {
public:
    using Entries = std::map<std::string, std::shared_ptr<const Operation>>;

    OperationRegistry();

    void add(std::string name, std::shared_ptr<const Operation> operation);
    void removeFormula(const std::string& name);
    const Operation* find(const std::string& name) const;

    const Entries& entries() const { return operations_; }
    const std::vector<std::string>& formulaNames() const { return formulaNames_; }

private:
    Entries operations_;
    std::vector<std::string> formulaNames_;
};

}
