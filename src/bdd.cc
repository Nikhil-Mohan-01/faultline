export module engine:bdd;

export using NodeId = int;  // 0 is the false node, 1 is the true node

// TODO: your declarations. expr-impl.cc uses these two.
export class BddManager {
    public:
    NodeId variable(int v);                    // graph for the event at position v
    NodeId ite(NodeId f, NodeId g, NodeId h);  // if f then g, else h
};
