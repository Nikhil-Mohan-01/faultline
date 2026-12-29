// analyzer-impl.cc   (Day 3)
// Exact probabilities from a BDD.
//
//  - prob: law of total probability at each node, remembering finished nodes.
//  - given: P(A and B) / P(B). It is an error if P(B) is 0.
//  - rank: force each event to 0 and to 1, and see which helps most.
//  - Changing a probability never requires rebuilding a BDD.

module analyzer;

// TODO: your definitions

