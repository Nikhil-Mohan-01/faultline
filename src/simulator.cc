export module simulator;

import engine;

// An estimated probability and its 95% confidence interval.
export struct Estimate {
    double value;
    double low;
    double high;
};

// Works from the expression tree only, never the BDD, so that it is an
// independent check on the Analyzer.
export class Simulator {
    Model &model;
    unsigned seed;

    public:
    Simulator(Model &model, unsigned seed);
    Estimate estimate(const Expr &formula, long long trials) const;  // trials must be positive
};
