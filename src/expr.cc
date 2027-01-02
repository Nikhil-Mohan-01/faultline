export module engine:expr;

import <iostream>;
import <memory>;
import <string>;
import <vector>;
import :bdd;

// abstract base class for expression nodes

// Defined in model.cc, which imports this file
export class Model;
export class World;


export class Expr {
    public:
    virtual void print(std::ostream &out) const = 0;
    virtual void checkNames(const Model &model) const = 0;  // throws on the leftmost unknown name
    virtual bool evaluate(Model &model, World &world) const = 0;
    virtual NodeId buildBdd(Model &model, BddManager &manager) const = 0;
    // Append the position of each event not seen yet, in reading order.
    virtual void collectEvents(const Model &model, std::vector<int> &order,
                               std::vector<bool> &seen) const = 0;
    virtual ~Expr() = default;
};


export class NameExpr : public Expr {
    std::string name;

    public:
    explicit NameExpr(std::string name);
    void print(std::ostream &out) const override;
    void checkNames(const Model &model) const override;
    bool evaluate(Model &model, World &world) const override;
    NodeId buildBdd(Model &model, BddManager &manager) const override;
    void collectEvents(const Model &model, std::vector<int> &order,
                       std::vector<bool> &seen) const override;
};

export class ConstExpr : public Expr {
    bool value;

    public:
    explicit ConstExpr(bool value);
    void print(std::ostream &out) const override;
    void checkNames(const Model &model) const override;
    bool evaluate(Model &model, World &world) const override;
    NodeId buildBdd(Model &model, BddManager &manager) const override;
    void collectEvents(const Model &model, std::vector<int> &order,
                       std::vector<bool> &seen) const override;
};

export class NotExpr : public Expr {
    std::unique_ptr<Expr> child;

    public:
    explicit NotExpr(std::unique_ptr<Expr> child);
    void print(std::ostream &out) const override;
    void checkNames(const Model &model) const override;
    bool evaluate(Model &model, World &world) const override;
    NodeId buildBdd(Model &model, BddManager &manager) const override;
    void collectEvents(const Model &model, std::vector<int> &order,
                       std::vector<bool> &seen) const override;
};

export enum class BinaryOp {
    AND,
    OR,
    IMPLIES
};

export class BinaryExpr : public Expr {
    BinaryOp op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    public:
    BinaryExpr(BinaryOp op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right);
    void print(std::ostream &out) const override;
    void checkNames(const Model &model) const override;
    bool evaluate(Model &model, World &world) const override;
    NodeId buildBdd(Model &model, BddManager &manager) const override;
    void collectEvents(const Model &model, std::vector<int> &order,
                       std::vector<bool> &seen) const override;
};
