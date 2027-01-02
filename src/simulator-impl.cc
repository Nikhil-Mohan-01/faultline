// simulator-impl.cc   (Day 4)
// Estimates a probability by random sampling.
//
//  - Must evaluate the expression tree, NOT the BDD.
//  - That independence is what makes agreement meaningful.
//  - Returns an estimate and a 95% confidence interval.
//  - Take the seed as an input so runs can be repeated.

module simulator;

import <algorithm>;
import <cmath>;
import <random>;
import <stdexcept>;
import <vector>;
import engine;

// 95% of a normal distribution lies within this many standard deviations
static constexpr double Z_95 = 1.96;

Simulator::Simulator(Model &model, unsigned seed) : model{model}, seed{seed} {}

Estimate Simulator::estimate(const Expr &formula, long long trials) const {
    if (trials <= 0) throw std::invalid_argument("trials must be positive");

    std::mt19937_64 generator{seed};
    std::uniform_real_distribution<double> uniform{0, 1};  // never returns 1

    const std::vector<Event> &events = model.getEvents();
    World world{std::vector<bool>(events.size())};
    long long successes = 0;

    for (long long trial = 0; trial < trials; ++trial) {
        for (std::size_t i = 0; i < events.size(); ++i) {
            world.happened[i] = uniform(generator) < events[i].probability;
        }
        if (formula.evaluate(model, world)) ++successes;
    }

    double value = static_cast<double>(successes) / trials;
    double margin = Z_95 * std::sqrt(value * (1 - value) / trials);
    return {value, std::max(0.0, value - margin), std::min(1.0, value + margin)};
}
