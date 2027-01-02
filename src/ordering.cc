export module ordering;

import <vector>;
import engine;

// Formulas built together in one manager, so equal formulas have equal roots.
export struct Graph {
    BddManager manager;
    std::vector<NodeId> roots;  // one per formula, in the same order
};

// Build the formulas, choosing the order that the graph asks about events in.
// Every name in them must be known.
export Graph buildGraph(const std::vector<const Expr *> &formulas, Model &model);
