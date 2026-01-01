#pragma once

#include "debruijn.h"
#include <memory>
#include <string>
#include <stdexcept>
#include <optional>
#include <utility>

namespace lc {

/* =========================
   Utilities
   ========================= */

inline std::unique_ptr<DBExpr> clone_db(const DBExpr& e) {
    if (auto v = dynamic_cast<const DBBoundVar*>(&e)) {
        return std::make_unique<DBBoundVar>(v->index);
    }
    if (auto v = dynamic_cast<const DBFreeVar*>(&e)) {
        return std::make_unique<DBFreeVar>(v->name);
    }
    if (auto a = dynamic_cast<const DBAbs*>(&e)) {
        return std::make_unique<DBAbs>(clone_db(*a->body));
    }
    if (auto ap = dynamic_cast<const DBApp*>(&e)) {
        return std::make_unique<DBApp>(clone_db(*ap->func), clone_db(*ap->arg));
    }
    throw std::runtime_error("clone_db: unknown DBExpr node type");
}

inline bool db_is_value(const DBExpr& e) {
    return dynamic_cast<const DBAbs*>(&e) != nullptr;
}

/* =========================
   De Bruijn core operations
   From TAPL style:
   shift(d, t, c)
   subst(j, s, t, c)
   subst_top(s, t) = shift(-1, subst(0, shift(1, s), t))
   ========================= */

inline std::unique_ptr<DBExpr> db_shift_impl(const DBExpr& t, int d, size_t cutoff) {
    if (auto v = dynamic_cast<const DBBoundVar*>(&t)) {
        if (v->index >= cutoff) {
            const auto ni = static_cast<size_t>(static_cast<long long>(v->index) + d);
            return std::make_unique<DBBoundVar>(ni);
        }
        return std::make_unique<DBBoundVar>(v->index);
    }

    if (auto v = dynamic_cast<const DBFreeVar*>(&t)) {
        return std::make_unique<DBFreeVar>(v->name);
    }

    if (auto a = dynamic_cast<const DBAbs*>(&t)) {
        return std::make_unique<DBAbs>(db_shift_impl(*a->body, d, cutoff + 1));
    }

    if (auto ap = dynamic_cast<const DBApp*>(&t)) {
        return std::make_unique<DBApp>(
            db_shift_impl(*ap->func, d, cutoff),
            db_shift_impl(*ap->arg, d, cutoff)
        );
    }

    throw std::runtime_error("db_shift_impl: unknown DBExpr node type");
}

inline std::unique_ptr<DBExpr> db_shift(const DBExpr& t, int d) {
    return db_shift_impl(t, d, 0);
}

inline std::unique_ptr<DBExpr> db_subst_impl(const DBExpr& t, size_t j, const DBExpr& s, size_t cutoff) {
    if (auto v = dynamic_cast<const DBBoundVar*>(&t)) {
        if (v->index == j + cutoff) {
            return db_shift_impl(s, static_cast<int>(cutoff), 0);
        }
        return std::make_unique<DBBoundVar>(v->index);
    }

    if (auto v = dynamic_cast<const DBFreeVar*>(&t)) {
        return std::make_unique<DBFreeVar>(v->name);
    }

    if (auto a = dynamic_cast<const DBAbs*>(&t)) {
        return std::make_unique<DBAbs>(db_subst_impl(*a->body, j, s, cutoff + 1));
    }

    if (auto ap = dynamic_cast<const DBApp*>(&t)) {
        return std::make_unique<DBApp>(
            db_subst_impl(*ap->func, j, s, cutoff),
            db_subst_impl(*ap->arg, j, s, cutoff)
        );
    }

    throw std::runtime_error("db_subst_impl: unknown DBExpr node type");
}

inline std::unique_ptr<DBExpr> db_subst_top(const DBExpr& s, const DBExpr& t) {
    auto s1 = db_shift(s, 1);
    auto t1 = db_subst_impl(t, 0, *s1, 0);
    return db_shift(*t1, -1);
}

/* =========================
   Beta reduce one redex
   (App (Abs body) arg) -> subst_top(arg, body)
   ========================= */

inline std::unique_ptr<DBExpr> db_beta(const DBAbs& abs, const DBExpr& arg) {
    return db_subst_top(arg, *abs.body);
}

/* =========================
   Small step: normal order
   leftmost outermost
   ========================= */

inline std::optional<std::unique_ptr<DBExpr>> step_normal_order(const DBExpr& t) {
    if (auto ap = dynamic_cast<const DBApp*>(&t)) {
        if (auto abs = dynamic_cast<const DBAbs*>(ap->func.get())) {
            return db_beta(*abs, *ap->arg);
        }

        if (auto nf = step_normal_order(*ap->func)) {
            return std::make_unique<DBApp>(std::move(*nf), clone_db(*ap->arg));
        }

        if (auto na = step_normal_order(*ap->arg)) {
            return std::make_unique<DBApp>(clone_db(*ap->func), std::move(*na));
        }

        return std::nullopt;
    }

    if (auto a = dynamic_cast<const DBAbs*>(&t)) {
        if (auto nb = step_normal_order(*a->body)) {
            return std::make_unique<DBAbs>(std::move(*nb));
        }
        return std::nullopt;
    }

    return std::nullopt;
}

/* =========================
   Small step: applicative order
   call by value, leftmost innermost
   ========================= */

inline std::optional<std::unique_ptr<DBExpr>> step_applicative_order(const DBExpr& t) {
    if (auto ap = dynamic_cast<const DBApp*>(&t)) {
        if (!db_is_value(*ap->func)) {
            if (auto nf = step_applicative_order(*ap->func)) {
                return std::make_unique<DBApp>(std::move(*nf), clone_db(*ap->arg));
            }
            return std::nullopt;
        }

        if (!db_is_value(*ap->arg)) {
            if (auto na = step_applicative_order(*ap->arg)) {
                return std::make_unique<DBApp>(clone_db(*ap->func), std::move(*na));
            }
            return std::nullopt;
        }

        if (auto abs = dynamic_cast<const DBAbs*>(ap->func.get())) {
            return db_beta(*abs, *ap->arg);
        }

        return std::nullopt;
    }

    if (auto a = dynamic_cast<const DBAbs*>(&t)) {
        if (auto nb = step_applicative_order(*a->body)) {
            return std::make_unique<DBAbs>(std::move(*nb));
        }
        return std::nullopt;
    }

    return std::nullopt;
}

/* =========================
   Full evaluation
   ========================= */

enum class Strategy {
    NormalOrder,
    ApplicativeOrder
};

inline std::unique_ptr<DBExpr> eval(const DBExpr& t, Strategy s, size_t max_steps = 200000) {
    auto cur = clone_db(t);

    for (size_t i = 0; i < max_steps; ++i) {
        std::optional<std::unique_ptr<DBExpr>> next;
        if (s == Strategy::NormalOrder) {
            next = step_normal_order(*cur);
        } else {
            next = step_applicative_order(*cur);
        }

        if (!next) {
            return cur;
        }
        cur = std::move(*next);
    }

    throw std::runtime_error("eval: exceeded max_steps, possible divergence");
}

inline std::unique_ptr<DBExpr> eval_normal_order(const DBExpr& t, size_t max_steps = 200000) {
    return eval(t, Strategy::NormalOrder, max_steps);
}

inline std::unique_ptr<DBExpr> eval_applicative_order(const DBExpr& t, size_t max_steps = 200000) {
    return eval(t, Strategy::ApplicativeOrder, max_steps);
}

/* =========================
   Debug pretty printer
   DBBoundVar prints as #<index>
   ========================= */

inline std::string to_string_db(const DBExpr& e) {
    if (auto v = dynamic_cast<const DBBoundVar*>(&e)) {
        return "#" + std::to_string(v->index);
    }
    if (auto v = dynamic_cast<const DBFreeVar*>(&e)) {
        return v->name;
    }
    if (auto a = dynamic_cast<const DBAbs*>(&e)) {
        return "(\\ " + to_string_db(*a->body) + ")";
    }
    if (auto ap = dynamic_cast<const DBApp*>(&e)) {
        return "(" + to_string_db(*ap->func) + " " + to_string_db(*ap->arg) + ")";
    }
    throw std::runtime_error("to_string_db: unknown DBExpr node type");
}

} // namespace lc
