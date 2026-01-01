//
// Created by Austin Jiang on 2025-12-31.
//
#pragma once
#include <regex>
#include <vector>
#include <string>

enum class Tok {
    Lambda,     // '\' or 'λ'
    Dot,        // '.'
    LParen,     // '('
    RParen,     // ')'
    Ident,      // x, foo, bar123
    End
};

struct Token {
    Tok type;
    std::string lexeme;
};

struct Rule {
    Tok kind;
    std::regex pattern;
};

static const std::vector<Rule> rules = {
    { Tok::Lambda, std::regex(R"(^(\\|λ))") },
    { Tok::Dot,    std::regex(R"(^\.)") },
    { Tok::LParen, std::regex(R"(^\()") },
    { Tok::RParen, std::regex(R"(^\))") },
    { Tok::Ident,  std::regex(R"(^[a-zA-Z_][a-zA-Z0-9_]*)") },
};

std::vector<Token> tokenize(const std::string& input) {
    std::vector<Token> tokens;
    size_t pos = 0;

    while (pos < input.size()) {
        if (std::isspace(input[pos])) {
            ++pos;
            continue;
        }
        bool matched = false;
        for (const auto& rule : rules) {
            std::smatch m;

            if (std::regex_search(input.begin() + pos, input.end(), m, rule.pattern) && m.position() == 0) {
                tokens.push_back({
                    rule.kind,
                    m.str()
                });
                pos += m.length();
                matched = true;
                break;
            }
        }
        if (!matched) {
            throw std::runtime_error(
                "lex error at position " + std::to_string(pos)
            );
        }
    }
    tokens.push_back({Tok::End, ""});
    return tokens;
}
