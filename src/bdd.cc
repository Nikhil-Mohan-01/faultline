export module engine:bdd;

import <array>;
import <compare>;
import <iostream>;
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

// Owns every node. Because all formulas share one manager, two formulas are
// equivalent exactly when their NodeIds are equal.
export class BddManager {
    std::vector<BddNode> nodes;
    std::map<BddNode, NodeId> uniqueTable;              // node -> where it is stored
    std::map<std::array<NodeId, 3>, NodeId> iteCache;   // (f, g, h) -> ite(f, g, h)

    NodeId makeNode(int variable, NodeId low, NodeId high);  // the only way to add a node
    std::set<NodeId> reachable(NodeId root) const;  // all nodes below root, except 0 and 1
    NodeId branch(NodeId node, int variable, bool value) const;  // node with variable fixed

    public:
    BddManager();
    NodeId variable(int v);                    // graph for the event at position v
    NodeId ite(NodeId f, NodeId g, NodeId h);  // if f then g, else h
    int size(NodeId root) const;               // nodes reachable from root, except 0 and 1
    std::set<int> variables(NodeId root) const;  // event positions that root depends on
    BddNode node(NodeId id) const;

    // Print the graph under root for Graphviz. names[v] labels the event at position v.
    void printDot(NodeId root, const std::vector<std::string> &names, std::ostream &out) const;
};
