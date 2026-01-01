#include <iostream>
#include <string>
#include <vector>

#include "src/tokenizer.h"
#include "src/parser.h"
#include "src/debruijn.h"
#include "src/interpreter.h"

// λ-interpreter by Austin Jiang
// supports normal order and applicative order

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage:\n";
        std::cerr << "  lambda_interpreter \"<expr>\" [--normal|--app]\n";
        return 1;
    }

    std::string input = argv[1];

    lc::Strategy strategy = lc::Strategy::NormalOrder;
    if (argc >= 3) {
        std::string opt = argv[2];
        if (opt == "--app" || opt == "--applicative") {
            strategy = lc::Strategy::ApplicativeOrder;
        } else if (opt == "--normal") {
            strategy = lc::Strategy::NormalOrder;
        } else {
            std::cerr << "unknown option: " << opt << "\n";
            return 1;
        }
    }

    try {
        // 1. tokenize
        auto tokens = tokenize(input);

        // 2. parse to named AST
        Parser parser(tokens);
        auto ast = parser.parse();

        // 3. convert to de Bruijn AST
        auto db = to_debruijn(*ast);

        // 4. evaluate
        std::unique_ptr<DBExpr> result;
        if (strategy == lc::Strategy::NormalOrder) {
            result = lc::eval_normal_order(*db);
        } else {
            result = lc::eval_applicative_order(*db);
        }

        // 5. print result
        std::cout << lc::to_string_db(*result) << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
