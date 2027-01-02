// model-impl.cc   (Day 1)
// Remembers every event and gate.
//
//  - Events have a probability and a position (declaration order).
//  - Declaration order is one of the BDD variable orders that gets tried.
//  - Owns the gate expressions.
//  - A gate can only use names that already exist, so cycles are impossible.

module engine;

import <map>;
import <memory>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;

static void requireProbability(double p) {
    if (p < 0 || p > 1) throw std::runtime_error("probability must be between 0 and 1");
}

void Model::requireUnused(const std::string &name) const {
    if (positions.contains(name) || gates.contains(name)) {
        throw std::runtime_error(name + " is already defined");
    }
}

void Model::addEvent(const std::string &name, double probability) {
    requireUnused(name);
    requireProbability(probability);
    positions[name] = static_cast<int>(events.size());
    events.push_back({name, probability});
}

void Model::addGate(const std::string &name, std::unique_ptr<Expr> formula) {
    requireUnused(name);
    formula->checkNames(*this);  // before storing, so a gate cannot use itself
    gates[name] = std::move(formula);
}

void Model::setProbability(const std::string &name, double probability) {
    auto event = positions.find(name);
    if (event == positions.end()) throw std::runtime_error("unknown event " + name);
    requireProbability(probability);
    events[event->second].probability = probability;
}

const std::vector<Event> &Model::getEvents() const {
    return events;
}

Definition Model::lookUp(const std::string &name) const {
    if (auto gate = gates.find(name); gate != gates.end()) {
        return {gate->second.get(), -1};
    }
    if (auto event = positions.find(name); event != positions.end()) {
        return {nullptr, event->second};
    }
    throw std::runtime_error("unknown name " + name);
}
