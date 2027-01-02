export module truthtable;

import <vector>;
import engine;

// The slow, obvious way to get exact answers: try every row of the truth table.
// It never uses a BDD, so fuzz and bench can compare the engine against it.

// Whether the formula is true in each row. In row r, event i happens when bit i
// of r is 1. The table has 2^n rows, so keep the number of events small.
export std::vector<bool> truthTable(const Expr &formula, Model &model);

// Add up the probability of every row where the formula is true.
export double bruteForce(const std::vector<bool> &table, const Model &model);
