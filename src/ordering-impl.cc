// ordering-impl.cc
// Chooses a variable order, because a bad one can make a BDD exponentially large.
//
//  - Tries two orders and keeps the smaller graph:
//      declared:  the order of the event commands
//      first use: the order events are met when reading the formula. Events that
//                 are used together end up close together, which is usually good.
//  - Either order might be hopeless, so both get the same small work limit. It
//    only grows if neither finishes. A bad order is dropped, not waited for.
//  - A tie goes to the declared order.
//  - Finding the best order of all is NP-hard, so this does not promise it.

module ordering;

import <cstddef>;
import <optional>;
import <utility>;
import <vector>;
import engine;

static constexpr std::size_t FIRST_LIMIT = 256;
static constexpr std::size_t LIMIT_GROWTH = 4;

static std::vector<int> declaredOrder(const Model &model) {
    std::vector<int> order;
    for (std::size_t i = 0; i < model.getEvents().size(); ++i) order.push_back(static_cast<int>(i));
    return order;
}

// Events that the formulas never use go at the end.
static std::vector<int> firstUseOrder(const std::vector<const Expr *> &formulas, const Model &model) {
    std::vector<int> order;
    std::vector<bool> seen(model.getEvents().size());
    for (const Expr *formula : formulas) formula->collectEvents(model, order, seen);
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (!seen[i]) order.push_back(static_cast<int>(i));
    }
    return order;
}

// Returns nothing if the order needs more work than the limit allows.
static std::optional<Graph> tryOrder(const std::vector<const Expr *> &formulas, Model &model,
                                     const std::vector<int> &order, std::size_t limit) {
    Graph graph{BddManager{order, limit}, {}};
    try {
        for (const Expr *formula : formulas) {
            graph.roots.push_back(formula->buildBdd(model, graph.manager));
        }
    } catch (const WorkLimitReached &) {
        return std::nullopt;
    }
    graph.manager.removeLimit();  // the caller may combine the roots
    return graph;
}

static int totalSize(const Graph &graph) {
    int total = 0;
    for (NodeId root : graph.roots) total += graph.manager.size(root);
    return total;
}

Graph buildGraph(const std::vector<const Expr *> &formulas, Model &model) {
    std::vector<int> declared = declaredOrder(model);
    std::vector<int> firstUse = firstUseOrder(formulas, model);

    for (std::size_t limit = FIRST_LIMIT;; limit *= LIMIT_GROWTH) {
        std::optional<Graph> best = tryOrder(formulas, model, declared, limit);
        if (firstUse != declared) {
            std::optional<Graph> other = tryOrder(formulas, model, firstUse, limit);
            if (other && (!best || totalSize(*other) < totalSize(*best))) best = std::move(other);
        }
        if (best) return std::move(*best);
    }
}
