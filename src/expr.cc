import "expr-impl.cc";

// TODO: your definitions
// abstract base class for expression nodes

class Expr {
    public:
    void print(std::ostream &out) const;
    bool evaluate(Model &model, World &world);
    NodeId buildBdd(Model &model, Manager &manager);
};

