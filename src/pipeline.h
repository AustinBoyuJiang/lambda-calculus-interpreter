#pragma once

#include <string>

#include "tokenizer.h"
#include "parser.h"
#include "debruijn.h"
#include "interpreter.h"
#include "pretty.h"


// input  -> tokenize -> parse -> debruijn -> eval -> string
inline std::string run_pipeline(
    const std::string& input,
    lc::Strategy strategy = lc::Strategy::NormalOrder
) {
    // 1. tokenize
    auto tokens = tokenize(input);

    // 2. parse (named AST)
    Parser parser(tokens);
    auto ast = parser.parse();

    // 3. convert to de Bruijn
    auto db = to_debruijn(*ast);

    // 4. evaluate
    std::unique_ptr<DBExpr> result;
    if (strategy == lc::Strategy::NormalOrder) {
        result = lc::eval_normal_order(*db);
    } else {
        result = lc::eval_applicative_order(*db);
    }

    // 5. stringify result
    return pretty::to_named(*result);
}
