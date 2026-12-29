// Expr, Model and BddManager refer to each other, so they are parts (partitions)
// of one module. Other files just write: import engine;
export module engine;

export import :bdd;
export import :expr;
export import :model;
