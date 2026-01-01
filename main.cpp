// λ-interpreter by Austin Jiang

#include <iostream>
#include <string>

#include "src/pipeline.h"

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
        std::string result = run_pipeline(input, strategy);
        std::cout << result << "\n";
    }
    catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
