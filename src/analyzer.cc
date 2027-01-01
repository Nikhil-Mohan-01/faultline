export module analyzer;

import <map>;
import <string>;
import <vector>;
import engine;

// The best that fixing one event can do for a formula.
export struct Fix {
    std::string event;
    bool certain;  // true: make the event certain. false: make it impossible.
    double risk;   // probability of the formula after the fix
};

// Reads probabilities from the Model each time it is asked, so an answer is
// never out of date after a set.
export class Analyzer {
    const Model &model;
    BddManager &manager;

    std::vector<double> eventProbabilities() const;  // indexed by event position

    // known remembers finished nodes. It is only valid for one set of events.
    double probability(NodeId node, const std::vector<double> &events,
                       std::map<NodeId, double> &known) const;
    double probability(NodeId root, const std::vector<double> &events) const;

    public:
    Analyzer(const Model &model, BddManager &manager);
    double probability(NodeId root) const;
    double given(NodeId a, NodeId b) const;    // P(a given b), throws if P(b) is 0
    std::vector<Fix> rank(NodeId root) const;  // lowest risk first
};
