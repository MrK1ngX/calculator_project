#include "calculator.hpp"
#include <iostream>
int main(int argc, char** argv) {
    calc::Calculator calculator;
    try {
        if (argc == 2) { std::cout << calc::Calculator::format(calculator.evaluate(argv[1])) << '\n'; return 0; }
        std::string line;
        while (std::getline(std::cin, line)) {
            try { std::cout << calc::Calculator::format(calculator.evaluate(line)) << '\n'; }
            catch (const std::exception& e) { std::cerr << e.what() << '\n'; }
        }
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
