// model-impl.cc   (Day 1)
// Remembers every event and gate.
//
//  - Events have a probability and a position (declaration order).
//  - Declaration order is the BDD variable order.
//  - Owns the gate expressions.
//  - A gate can only use names that already exist, so cycles are impossible.

module engine;

import <stdexcept>;
import <string>;

// TODO: your definitions. This is a placeholder so the project links.
Definition Model::lookUp(const std::string &) const {
    throw std::logic_error("Model::lookUp is not written yet");
}

