export module engine:model;

import <map>;
import <memory>;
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

export struct Event {
    std::string name;
    double probability;
};

export class Model {
    std::vector<Event> events;             // in declaration order
    std::map<std::string, int> positions;  // event name -> index in events
    std::map<std::string, std::unique_ptr<Expr>> gates;

    void requireUnused(const std::string &name) const;  // throws if name is taken

    public:
    void addEvent(const std::string &name, double probability);
    void addGate(const std::string &name, std::unique_ptr<Expr> formula);
    void setProbability(const std::string &name, double probability);  // events only
    Definition lookUp(const std::string &name) const;  // throws if name is unknown
    const std::vector<Event> &getEvents() const;       // in declaration order
};
