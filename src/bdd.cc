export module engine:bdd;

import <array>;
import <compare>;
import <cstddef>;
import <exception>;
import <iostream>;
import <limits>;
import <map>;
import <set>;
import <string>;
import <vector>;

export using NodeId = int;  // 0 is the false node, 1 is the true node
export constexpr NodeId FALSE_NODE = 0;
export constexpr NodeId TRUE_NODE = 1;

// "If variable then high, else low." The children are positions in the
// manager's node list, which stay valid when the list grows.
export struct BddNode {
    int variable;
    NodeId low;
    NodeId high;

    auto operator<=>(const BddNode &) const = default;  // lets a node be a map key
};

// Thrown when building a graph takes more steps than its manager allows.
export class WorkLimitReached : public std::exception {};

// Owns every node. Two formulas built in the same manager are equivalent exactly
// when their NodeIds are equal.
export class BddManager {
    std::vector<BddNode> nodes;
    std::vector<int> levels;  // levels[v] is how early the graph asks about event v
    std::size_t workLimit;    // the most entries iteCache may have
    std::map<BddNode, NodeId> uniqueTable;              // node -> where it is stored
    std::map<std::array<NodeId, 3>, NodeId> iteCache;   // (f, g, h) -> ite(f, g, h)

    int level(NodeId node) const;  // level of the event node asks about
    NodeId makeNode(int variable, NodeId low, NodeId high);  // the only way to add a node
    std::set<NodeId> reachable(NodeId root) const;  // all nodes below root, except 0 and 1
    NodeId branch(NodeId node, int variable, bool value) const;  // node with variable fixed

    public:
    static constexpr std::size_t NO_LIMIT = std::numeric_limits<std::size_t>::max();

    // order lists every event position, first question first.
    explicit BddManager(const std::vector<int> &order, std::size_t workLimit = NO_LIMIT);
    void removeLimit();
    NodeId variable(int v);                    // graph for the event at position v
    NodeId ite(NodeId f, NodeId g, NodeId h);  // if f then g, else h
    int size(NodeId root) const;               // nodes reachable from root, except 0 and 1
    std::set<int> variables(NodeId root) const;  // event positions that root depends on
    BddNode node(NodeId id) const;

    // Print the graph under root for Graphviz. names[v] labels the event at position v.
    void printDot(NodeId root, const std::vector<std::string> &names, std::ostream &out) const;
};
