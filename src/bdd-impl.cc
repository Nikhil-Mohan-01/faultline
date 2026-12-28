// bdd-impl.cc   (Day 2)
// Owns all BDD nodes and combines them.
//
//  - A node is (variable, low, high). Refer to nodes by index, not pointer.
//  - Rule 1: if low and high are the same, no node is made.
//  - Rule 2: never store the same (variable, low, high) twice.
//  - So: two formulas are equivalent exactly when their node ids match.

// TODO: your declarations

