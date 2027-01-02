// expr-impl.cc   (Day 1)
// The expression tree: one abstract base and one subclass per node type.
//
//  - A node owns its children.
//  - Every node can print itself, evaluate itself, and build its own BDD (Day 2).
//  - Printing: binary nodes always get brackets, everything else never does.
//  - A name node stores only the name. The Model says what it means.

module engine;

import <iostream>;
import <memory>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;

// NameExpr
NameExpr::NameExpr(std::string name) : name{std::move(name)} {}

void NameExpr::print(std::ostream &out) const {
    out << name;
}

void NameExpr::checkNames(const Model &model) const {
    model.lookUp(name);
}

bool NameExpr::evaluate(Model &model, World &world) const {
    Definition def = model.lookUp(name);
    if (def.gate) return def.gate->evaluate(model, world);
    return world.happened.at(def.position);
}

NodeId NameExpr::buildBdd(Model &model, BddManager &manager) const {
    Definition def = model.lookUp(name);
    if (def.gate) return def.gate->buildBdd(model, manager);
    return manager.variable(def.position);
}

void NameExpr::collectEvents(const Model &model, std::vector<int> &order,
                             std::vector<bool> &seen) const {
    Definition def = model.lookUp(name);
    if (def.gate) {
        def.gate->collectEvents(model, order, seen);
    } else if (!seen.at(def.position)) {
        seen[def.position] = true;
        order.push_back(def.position);
    }
}

// ConstExpr
ConstExpr::ConstExpr(bool value) : value{value} {}

void ConstExpr::print(std::ostream &out) const {
    out << (value ? '1' : '0');
}

void ConstExpr::checkNames(const Model &) const {}

bool ConstExpr::evaluate(Model &, World &) const {
    return value;
}

NodeId ConstExpr::buildBdd(Model &, BddManager &) const {
    return value ? 1 : 0;  // nodes 0 and 1 always exist and mean false and true
}

void ConstExpr::collectEvents(const Model &, std::vector<int> &, std::vector<bool> &) const {}

// NotExpr
NotExpr::NotExpr(std::unique_ptr<Expr> child) : child{std::move(child)} {}

void NotExpr::print(std::ostream &out) const {
    out << '!';
    child->print(out);
}

void NotExpr::checkNames(const Model &model) const {
    child->checkNames(model);
}

bool NotExpr::evaluate(Model &model, World &world) const {
    return !child->evaluate(model, world);
}

NodeId NotExpr::buildBdd(Model &model, BddManager &manager) const {
    NodeId f = child->buildBdd(model, manager);
    return manager.ite(f, 0, 1);  // if f then false, else true
}

void NotExpr::collectEvents(const Model &model, std::vector<int> &order,
                            std::vector<bool> &seen) const {
    child->collectEvents(model, order, seen);
}

// BinaryExpr
BinaryExpr::BinaryExpr(BinaryOp op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right)
    : op{op}, left{std::move(left)}, right{std::move(right)} {}

void BinaryExpr::print(std::ostream &out) const {
    out << '(';
    left->print(out);
    switch (op) {
        case BinaryOp::AND:     out << " & ";  break;
        case BinaryOp::OR:      out << " | ";  break;
        case BinaryOp::IMPLIES: out << " -> "; break;
    }
    right->print(out);
    out << ')';
}

void BinaryExpr::checkNames(const Model &model) const {
    left->checkNames(model);
    right->checkNames(model);
}

bool BinaryExpr::evaluate(Model &model, World &world) const {
    bool l = left->evaluate(model, world);
    bool r = right->evaluate(model, world);
    switch (op) {
        case BinaryOp::AND:     return l && r;
        case BinaryOp::OR:      return l || r;
        case BinaryOp::IMPLIES: return !l || r;
    }
    throw std::logic_error("unknown binary operator");
}

NodeId BinaryExpr::buildBdd(Model &model, BddManager &manager) const {
    NodeId f = left->buildBdd(model, manager);
    NodeId g = right->buildBdd(model, manager);
    switch (op) {
        case BinaryOp::AND:     return manager.ite(f, g, 0);  // if f then g, else false
        case BinaryOp::OR:      return manager.ite(f, 1, g);  // if f then true, else g
        case BinaryOp::IMPLIES: return manager.ite(f, g, 1);  // if f then g, else true
    }
    throw std::logic_error("unknown binary operator");
}

void BinaryExpr::collectEvents(const Model &model, std::vector<int> &order,
                               std::vector<bool> &seen) const {
    left->collectEvents(model, order, seen);
    right->collectEvents(model, order, seen);
}
