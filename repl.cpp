#include <iostream>
#include <string>

#include "src/pipeline.h"

// λ-interpreter REPL

int main() {
    std::string line;

    std::cout << "Lambda Calculus REPL\n";
    std::cout << "Type :q or :quit to exit\n";

    while (true) {
        std::cout << "> " << std::flush;

        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }

        if (line == ":q" || line == ":quit") {
            break;
        }

        try {
            std::string result = run_pipeline(line, lc::Strategy::NormalOrder);
            std::cout << result << "\n";
        }
        catch (const std::exception& e) {
            std::cerr << "error: " << e.what() << "\n";
            std::cout << std::flush;
        }
    }

    return 0;
}
