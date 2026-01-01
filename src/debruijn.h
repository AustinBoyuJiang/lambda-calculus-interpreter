//
// Created by Austin Jiang on 2025-12-31.
//

#pragma once

#pragma once

#include "parser.h"
#include <memory>
#include <string>
#include <vector>
#include <stdexcept>
#include <utility>

/*
De Bruijn

Normal AST:
  Var(name)
  Abs(param, body)
  App(func, arg)

De Bruijn AST:
  BoundVar(index)   0-index
  FreeVar(name)
  Abs(body)
  App(func, arg)

Examples:
  \x. x            ->  Abs(BoundVar(0))
  \x. \y. x        ->  Abs(Abs(BoundVar(1)))
  (\x. x) y        ->  App(Abs(BoundVar(0)), FreeVar("y"))
*/

struct DBExpr {
    virtual ~DBExpr() = default;
};

struct DBBoundVar : DBExpr {
    size_t index = 0;
    explicit DBBoundVar(size_t i) : index(i) {}
};

struct DBFreeVar : DBExpr {
    std::string name;
    explicit DBFreeVar(std::string n) : name(std::move(n)) {}
};

struct DBAbs : DBExpr {
    std::unique_ptr<DBExpr> body;
    explicit DBAbs(std::unique_ptr<DBExpr> b) : body(std::move(b)) {}
};

struct DBApp : DBExpr {
    std::unique_ptr<DBExpr> func;
    std::unique_ptr<DBExpr> arg;
    DBApp(std::unique_ptr<DBExpr> f, std::unique_ptr<DBExpr> a)
        : func(std::move(f)), arg(std::move(a)) {}
};

class DeBruijnConverter {
    std::vector<std::string> env;

public:
    DeBruijnConverter() = default;

    std::unique_ptr<DBExpr> convert(const Expr& e) {
        return convert_impl(e);
    }

private:
    std::unique_ptr<DBExpr> convert_impl(const Expr& e) {
        if (auto v = dynamic_cast<const Var*>(&e)) {
            return convert_var(*v);
        }
        if (auto a = dynamic_cast<const Abs*>(&e)) {
            return convert_abs(*a);
        }
        if (auto ap = dynamic_cast<const App*>(&e)) {
            return convert_app(*ap);
        }
        throw std::runtime_error("debruijn conversion: unknown Expr node type");
    }

    std::unique_ptr<DBExpr> convert_var(const Var& v) {
        const size_t n = env.size();
        for (size_t k = 0; k < n; ++k) {
            const size_t i = n - 1 - k; // 从最近的 binder 开始找
            if (env[i] == v.name) {
                return std::make_unique<DBBoundVar>(k);
            }
        }
        return std::make_unique<DBFreeVar>(v.name);
    }

    std::unique_ptr<DBExpr> convert_abs(const Abs& a) {
        env.push_back(a.param);
        auto body = convert_impl(*a.body);
        env.pop_back();
        return std::make_unique<DBAbs>(std::move(body));
    }

    std::unique_ptr<DBExpr> convert_app(const App& ap) {
        auto f = convert_impl(*ap.func);
        auto x = convert_impl(*ap.arg);
        return std::make_unique<DBApp>(std::move(f), std::move(x));
    }
};

inline std::unique_ptr<DBExpr> to_debruijn(const Expr& e) {
    DeBruijnConverter c;
    return c.convert(e);
}

inline bool db_well_formed(const DBExpr& e, size_t depth = 0) {
    if (auto v = dynamic_cast<const DBBoundVar*>(&e)) {
        return v->index < depth;
    }
    if (dynamic_cast<const DBFreeVar*>(&e)) {
        return true;
    }
    if (auto a = dynamic_cast<const DBAbs*>(&e)) {
        return db_well_formed(*a->body, depth + 1);
    }
    if (auto ap = dynamic_cast<const DBApp*>(&e)) {
        return db_well_formed(*ap->func, depth) && db_well_formed(*ap->arg, depth);
    }
    return false;
}

