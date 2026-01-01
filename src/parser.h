//
// Created by Austin Jiang on 2025-12-31.
//

#pragma once
#include "tokenizer.h"
#include <stack>

struct Expr {
    virtual ~Expr() = default;
};

struct Var : Expr {
    std::string name;
    Var(std::string n) : name(std::move(n)) {}
};

struct Abs : Expr {
    std::string param;
    std::unique_ptr<Expr> body;
    Abs(std::string p, std::unique_ptr<Expr> b)
        : param(std::move(p)), body(std::move(b)) {}
};

struct App : Expr {
    std::unique_ptr<Expr> func;
    std::unique_ptr<Expr> arg;
    App(std::unique_ptr<Expr> f, std::unique_ptr<Expr> a)
        : func(std::move(f)), arg(std::move(a)) {}
};

class Parser {
    const std::vector<Token>& tokens;
    size_t pos = 0;

public:
    explicit Parser(const std::vector<Token>& t)
        : tokens(t) {}

    std::unique_ptr<Expr> parse() {
        auto expr = parse_expr();
        expect(Tok::End);
        return expr;
    }

private:
    /* ---- grammar ----
       expr  := app
       app   := atom { atom }
       atom  := IDENT
             | '(' expr ')'
             | '\' IDENT '.' expr
    */

    std::unique_ptr<Expr> parse_expr() {
        return parse_app();
    }

    std::unique_ptr<Expr> parse_app() {
        auto lhs = parse_atom();

        while (is_atom_start(peek().type)) {
            auto rhs = parse_atom();
            lhs = std::make_unique<App>(
                std::move(lhs),
                std::move(rhs)
            );
        }

        return lhs;
    }

    std::unique_ptr<Expr> parse_atom() {
        const Token& t = peek();

        if (t.type == Tok::Ident) {
            advance();
            return std::make_unique<Var>(t.lexeme);
        }

        if (t.type == Tok::LParen) {
            advance();
            auto e = parse_expr();
            expect(Tok::RParen);
            return e;
        }

        if (t.type == Tok::Lambda) {
            advance();
            std::string param = expect(Tok::Ident).lexeme;
            expect(Tok::Dot);
            auto body = parse_expr();
            return std::make_unique<Abs>(
                std::move(param),
                std::move(body)
            );
        }

        error("unexpected token in atom");
    }

    /* =========================
       helpers
       ========================= */

    const Token& peek() const {
        return tokens[pos];
    }

    const Token& advance() {
        return tokens[pos++];
    }

    const Token& expect(Tok t) {
        if (peek().type != t) {
            error("unexpected token");
        }
        return advance();
    }

    bool is_atom_start(Tok t) const {
        return t == Tok::Ident
            || t == Tok::LParen
            || t == Tok::Lambda;
    }

    [[noreturn]] void error(const std::string& msg) const {
        throw std::runtime_error(
            "parse error at token " + std::to_string(pos) + ": " + msg
        );
    }
};