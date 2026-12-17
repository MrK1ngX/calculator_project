#include "builtin_operation.hpp"
#include "calculator.hpp"
#include "calculator_session.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    calc::Calculator c;
    int checks=0;
    auto expect=[&](const std::string& expression,double value) {
        double actual=c.evaluate(expression);
        if(std::abs(actual-value)>1e-10*std::max(1.0,std::abs(value))) throw std::runtime_error("Wrong result: "+expression);
        ++checks;
    };
    auto fails=[&](auto action) {
        bool failed=false; try { action(); } catch(const std::exception&) { failed=true; }
        if(!failed) throw std::runtime_error("Expected rejection");
        ++checks;
    };
    try {
        expect("2+3*4",14); expect("(2+3)*4",20); expect("2^3^2",512);
        expect("-2^2",-4); expect("2^-3",0.125); expect("(-2)^2",4);
        expect("10%3",1); expect("1.25e2 + .5",125.5); expect("sin(pi/2)",1);
        expect("cos(0)",1); expect("ln(e)",1); expect("log(100)",2);
        expect("exp(0)",1); expect("floor(2.9)+ceil(2.1)",5);
        expect("max(2,min(7,3))+sqrt(16)+abs(-2)",9); expect("pow(2,5)",32);
        for(const auto& text:{"1/0","1%0","sqrt(-1)","ln(0)","2+","(2+3","2 3","max(1)","sin(1,2)","foo(1)","1,5","1e999",".","1e+","pow(10,999)","x+1"})
            fails([&]{c.evaluate(text);});
        c.addFormula("square",1,"x^2"); expect("square(5)",25);
        c.addFormula("avg",2,"(x+y)/2"); expect("avg(3,7)",5);
        c.addFormula("norm",2,"sqrt(square(x)+square(y))"); expect("norm(3,4)",5);
        c.addFormula("negative_root",1,"sqrt(-x)"); expect("negative_root(-9)",3);
        fails([&]{c.addFormula("square",1,"x+1");}); fails([&]{c.addFormula("pi",1,"x");});
        fails([&]{c.addFormula("bad",1,"y+1");}); fails([&]{c.addFormula("recursive",1,"recursive(x)");});
        fails([&]{c.addFormula("bad",3,"x");}); fails([&]{c.removeFormula("square");});
        expect("square(6)",36); fails([&]{c.removeFormula("sin");});
        auto file=std::filesystem::temp_directory_path()/"calculator_engine_test_operations.tsv";
        struct Cleanup { std::filesystem::path path; ~Cleanup(){std::error_code ec; std::filesystem::remove(path,ec);} } cleanup{file};
        c.save(file); calc::Calculator restored; restored.load(file);
        if(restored.evaluate("norm(3,4)")!=5) throw std::runtime_error("Persistence failed");
        ++checks;
        c.save(file); ++checks;
        {std::ofstream out(file); out<<"valid\t1\tx+1\ninvalid\t2\tmissing(x)\n";}
        fails([&]{restored.load(file);});
        if(restored.operations().contains("valid")) throw std::runtime_error("Load was not transactional");
        ++checks;
        fails([&]{c.evaluate(std::string(200,'(')+"1"+std::string(200,')'));});
        fails([&]{c.evaluate(std::string(5000,'1'));});
        c.removeFormula("norm"); c.removeFormula("square"); ++checks;

        const auto cube = std::make_shared<calc::BuiltinOperation>(
            1, "Куб числа", [](const std::vector<double>& args) {
                return args[0] * args[0] * args[0];
            });
        c.registerOperation("cube", cube);
        expect("cube(3)", 27);
        fails([&] { c.registerOperation("cube", cube); });
        fails([&] { c.registerOperation("empty", nullptr); });
        fails([&] { cube->invoke(c, {}); });
        fails([&] { c.removeFormula("cube"); });
        c.addFormula("shift", 1, "cube(x) + 1");
        c.addFormula("shifted", 1, "shift (x) * 2");
        fails([&] { c.removeFormula("shift"); });
        expect("shifted(2)", 18);
        c.removeFormula("shifted");
        c.removeFormula("shift");
        expect("cube(2)", 8);

        calc::CalculatorSession session(file);
        session.addFormula("twice", 1, "2*x");
        calc::CalculatorSession reopened(file);
        reopened.load();
        if (reopened.calculator().evaluate("twice(7)") != 14) {
            throw std::runtime_error("Saved operation was not restored");
        }
        ++checks;
        calc::CalculatorSession blocked(file / "operations.tsv");
        fails([&] { blocked.addFormula("unsaved", 1, "x+1"); });
        if (blocked.calculator().formulaCount() != 0) {
            throw std::runtime_error("Failed save changed the session");
        }
        ++checks;
        std::cout<<"PASS: "<<checks<<" checks\n";
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n'; return 1;}
}
