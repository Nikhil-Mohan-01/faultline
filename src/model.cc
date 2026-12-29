export module engine:model;

import <string>;
import <vector>;
import :expr;

// One possible outcome: happened[i] says whether the event at position i happened.
export class World {
    public:
    std::vector<bool> happened;
};

// What a name means. For a gate, gate is its formula. For an event, gate is
// nullptr and position is its place in declaration order.
export struct Definition {
    const Expr *gate;
    int position;
};

// TODO: your declarations. expr-impl.cc uses this one.
export class Model {
    public:
    Definition lookUp(const std::string &name) const;  // throws if name is unknown
};
