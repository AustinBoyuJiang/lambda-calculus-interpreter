#pragma once

#include <string>
#include <vector>
#include <memory>

#include "debruijn.h"

/*
  de Bruijn -> named lambda pretty printer
*/

namespace pretty {

    inline std::string fresh_name(size_t i) {
        static const char* base = "xyzuvw";
        char c = base[i % 6];
        size_t n = i / 6;
        if (n == 0) return std::string(1, c);
        return std::string(1, c) + std::to_string(n);
    }

    inline std::string print_impl(
        const DBExpr& e,
        std::vector<std::string>& env
    ) {
        if (auto v = dynamic_cast<const DBBoundVar*>(&e)) {
            size_t idx = env.size() - 1 - v->index;
            return env[idx];
        }

        if (auto v = dynamic_cast<const DBFreeVar*>(&e)) {
            return v->name;
        }

        if (auto a = dynamic_cast<const DBAbs*>(&e)) {
            std::string name = fresh_name(env.size());
            env.push_back(name);
            std::string body = print_impl(*a->body, env);
            env.pop_back();
            return "(\\" + name + "." + body + ")";
        }

        if (auto ap = dynamic_cast<const DBApp*>(&e)) {
            std::string f = print_impl(*ap->func, env);
            std::string x = print_impl(*ap->arg, env);
            return "(" + f + " " + x + ")";
        }

        return "<error>";
    }

    inline std::string to_named(const DBExpr& e) {
        std::vector<std::string> env;
        return print_impl(e, env);
    }

}
