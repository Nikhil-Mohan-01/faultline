export module engine:bdd;

import <array>;
import <compare>;
import <map>;
import <vector>;

export using NodeId = int;  // 0 is the false node, 1 is the true node

// "If variable then high, else low." The children are positions in the
// manager's node list, which stay valid when the list grows.
struct BddNode {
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
    NodeId branch(NodeId node, int variable, bool value) const;  // node with variable fixed

    public:
    BddManager();
    NodeId variable(int v);                    // graph for the event at position v
    NodeId ite(NodeId f, NodeId g, NodeId h);  // if f then g, else h
    int size(NodeId root) const;               // nodes reachable from root, except 0 and 1
};
