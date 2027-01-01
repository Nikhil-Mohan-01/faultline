// analyzer-impl.cc   (Day 3)
// Exact probabilities from a BDD.
//
//  - prob: law of total probability at each node, remembering finished nodes.
//  - given: P(A and B) / P(B). It is an error if P(B) is 0.
//  - rank: force each event to 0 and to 1, and see which helps most.
//  - Changing a probability never requires rebuilding a BDD.

module analyzer;

import <algorithm>;
import <cmath>;
import <map>;
import <stdexcept>;
import <string>;
import <vector>;
import engine;

// Risks are compared as printed, to six decimals, so that tiny floating point
// differences do not break ties.
static double rounded(double risk) {
    return std::nearbyint(risk * 1e6);
}

Analyzer::Analyzer(const Model &model, BddManager &manager) : model{model}, manager{manager} {}

std::vector<double> Analyzer::eventProbabilities() const {
    std::vector<double> probabilities;
    for (const Event &event : model.getEvents()) probabilities.push_back(event.probability);
    return probabilities;
}

double Analyzer::probability(NodeId node, const std::vector<double> &events,
                             std::map<NodeId, double> &known) const {
    if (node == FALSE_NODE) return 0;
    if (node == TRUE_NODE) return 1;

    auto found = known.find(node);
    if (found != known.end()) return found->second;

    BddNode top = manager.node(node);
    double p = events.at(top.variable);
    double result = p * probability(top.high, events, known)
                  + (1 - p) * probability(top.low, events, known);
    known[node] = result;
    return result;
}

double Analyzer::probability(NodeId root, const std::vector<double> &events) const {
    std::map<NodeId, double> known;
    return probability(root, events, known);
}

double Analyzer::probability(NodeId root) const {
    return probability(root, eventProbabilities());
}

double Analyzer::given(NodeId a, NodeId b) const {
    double condition = probability(b);
    if (condition == 0) throw std::runtime_error("condition has probability 0");
    NodeId both = manager.ite(a, b, FALSE_NODE);
    return probability(both) / condition;
}

std::vector<Fix> Analyzer::rank(NodeId root) const {
    std::vector<double> events = eventProbabilities();
    std::vector<Fix> fixes;

    for (int v : manager.variables(root)) {  // in declaration order
        double original = events[v];
        events[v] = 0;
        double impossible = probability(root, events);
        events[v] = 1;
        double certain = probability(root, events);
        events[v] = original;

        bool useCertain = rounded(certain) < rounded(impossible);
        fixes.push_back({model.getEvents()[v].name, useCertain, useCertain ? certain : impossible});
    }

    // Stable, so ties stay in declaration order
    std::stable_sort(fixes.begin(), fixes.end(), [](const Fix &a, const Fix &b) {
        return rounded(a.risk) < rounded(b.risk);
    });
    return fixes;
}
