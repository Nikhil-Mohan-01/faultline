// bdd-impl.cc   (Day 2)
// Owns all BDD nodes and combines them.
//
//  - A node is (variable, low, high). Refer to nodes by index, not pointer.
//  - Rule 1: if low and high are the same, no node is made.
//  - Rule 2: never store the same (variable, low, high) twice.
//  - So: two formulas are equivalent exactly when their node ids match.

module engine;

import <algorithm>;
import <array>;
import <cstddef>;
import <iostream>;
import <limits>;
import <map>;
import <set>;
import <string>;
import <vector>;

// Nodes 0 and 1 ask no question, so they sit after every real variable.
static constexpr int NO_VARIABLE = std::numeric_limits<int>::max();

static bool isConstant(NodeId node) {
    return node == FALSE_NODE || node == TRUE_NODE;
}

BddManager::BddManager(const std::vector<int> &order, std::size_t workLimit)
    : nodes{{NO_VARIABLE, FALSE_NODE, FALSE_NODE}, {NO_VARIABLE, TRUE_NODE, TRUE_NODE}},
      levels(order.size()), workLimit{workLimit} {
    for (std::size_t i = 0; i < order.size(); ++i) levels.at(order[i]) = static_cast<int>(i);
}

void BddManager::removeLimit() {
    workLimit = NO_LIMIT;
}

int BddManager::level(NodeId node) const {
    if (isConstant(node)) return NO_VARIABLE;  // after every real level too
    return levels[nodes[node].variable];
}

NodeId BddManager::makeNode(int variable, NodeId low, NodeId high) {
    if (low == high) return low;  // rule 1

    BddNode node{variable, low, high};
    auto found = uniqueTable.find(node);
    if (found != uniqueTable.end()) return found->second;  // rule 2

    NodeId id = static_cast<NodeId>(nodes.size());
    nodes.push_back(node);
    uniqueTable[node] = id;
    return id;
}

NodeId BddManager::variable(int v) {
    return makeNode(v, FALSE_NODE, TRUE_NODE);
}

// Only valid when variable is at or before the top of node. If node does not
// have variable at its top, fixing the variable changes nothing.
NodeId BddManager::branch(NodeId node, int variable, bool value) const {
    const BddNode &top = nodes[node];
    if (top.variable != variable) return node;
    return value ? top.high : top.low;
}

NodeId BddManager::ite(NodeId f, NodeId g, NodeId h) {
    if (f == TRUE_NODE) return g;
    if (f == FALSE_NODE) return h;

    std::array<NodeId, 3> key{f, g, h};
    auto found = iteCache.find(key);
    if (found != iteCache.end()) return found->second;

    if (iteCache.size() >= workLimit) throw WorkLimitReached{};

    // Shannon expansion on the earliest variable in any of the three graphs
    NodeId first = std::min({f, g, h}, [this](NodeId a, NodeId b) { return level(a) < level(b); });
    int v = nodes[first].variable;
    NodeId low = ite(branch(f, v, false), branch(g, v, false), branch(h, v, false));
    NodeId high = ite(branch(f, v, true), branch(g, v, true), branch(h, v, true));

    NodeId result = makeNode(v, low, high);
    iteCache[key] = result;
    return result;
}

std::set<NodeId> BddManager::reachable(NodeId root) const {
    std::set<NodeId> seen;  // a shared node must only count once
    std::vector<NodeId> toVisit{root};
    while (!toVisit.empty()) {
        NodeId node = toVisit.back();
        toVisit.pop_back();
        if (isConstant(node) || !seen.insert(node).second) continue;
        toVisit.push_back(nodes[node].low);
        toVisit.push_back(nodes[node].high);
    }
    return seen;
}

int BddManager::size(NodeId root) const {
    return static_cast<int>(reachable(root).size());
}

std::set<int> BddManager::variables(NodeId root) const {
    std::set<int> result;
    for (NodeId id : reachable(root)) result.insert(nodes[id].variable);
    return result;
}

BddNode BddManager::node(NodeId id) const {
    return nodes.at(id);
}

// Solid arrows mean the event happened, dashed arrows mean it did not.
void BddManager::printDot(NodeId root, const std::vector<std::string> &names,
                          std::ostream &out) const {
    out << "digraph {\n";
    // Any graph that asks a question can end both ways. A constant is a single box.
    for (NodeId end : {FALSE_NODE, TRUE_NODE}) {
        if (isConstant(root) && end != root) continue;
        out << "  n" << end << " [label=\"" << end << "\", shape=box]\n";
    }
    for (NodeId id : reachable(root)) {
        const BddNode &top = nodes[id];
        out << "  n" << id << " [label=\"" << names.at(top.variable) << "\"]\n"
            << "  n" << id << " -> n" << top.high << '\n'
            << "  n" << id << " -> n" << top.low << " [style=dashed]\n";
    }
    out << "}\n";
}
