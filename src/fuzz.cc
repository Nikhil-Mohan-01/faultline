// Day 4. Random formulas: compare the BDD probability with a brute-force sum
// over every row of the truth table. Print the seed so failures can be replayed.
//
// Usage: ./fuzz                 10,000 rounds from a random seed
//        ./fuzz SEED [ROUNDS]   round i uses SEED + i, so ./fuzz SEED 1 replays one round
//
// Each round makes a random gate and a random formula that may use it. It checks
//   1. both probabilities against brute force, and
//   2. that the two share a BDD node exactly when their truth tables match.
// Check 2 matters because a BDD that is not fully reduced still gives correct
// probabilities, so check 1 alone would miss a broken reduction rule.

import <cmath>;
import <exception>;
import <iomanip>;
import <iostream>;
import <memory>;
import <random>;
import <string>;
import <utility>;
import <vector>;
import analyzer;
import engine;

static constexpr int MAX_EVENTS = 10;
static constexpr int MAX_DEPTH = 5;
static constexpr double TOLERANCE = 1e-9;
static constexpr unsigned DEFAULT_ROUNDS = 10000;

static int randomInt(std::mt19937 &rng, int low, int high) {
    return std::uniform_int_distribution<int>{low, high}(rng);
}

// Mostly ordinary values, but sometimes exactly 0 or 1
static double randomProbability(std::mt19937 &rng) {
    if (randomInt(rng, 1, 10) == 1) return randomInt(rng, 0, 1);
    return std::uniform_real_distribution<double>{0, 1}(rng);
}

static std::unique_ptr<Expr> randomFormula(std::mt19937 &rng, const std::vector<std::string> &names,
                                           int depth) {
    int roll = randomInt(rng, 1, 100);
    if (depth == 0 || roll <= 10) {
        if (randomInt(rng, 1, 20) == 1) return std::make_unique<ConstExpr>(randomInt(rng, 0, 1) == 1);
        return std::make_unique<NameExpr>(names[randomInt(rng, 0, static_cast<int>(names.size()) - 1)]);
    }
    if (roll <= 30) return std::make_unique<NotExpr>(randomFormula(rng, names, depth - 1));

    static constexpr BinaryOp OPS[] = {BinaryOp::AND, BinaryOp::OR, BinaryOp::IMPLIES};
    BinaryOp op = OPS[randomInt(rng, 0, 2)];
    auto left = randomFormula(rng, names, depth - 1);
    auto right = randomFormula(rng, names, depth - 1);
    return std::make_unique<BinaryExpr>(op, std::move(left), std::move(right));
}

// In row r, event i happens when bit i of r is 1.
static World worldForRow(unsigned row, std::size_t eventCount) {
    World world{std::vector<bool>(eventCount)};
    for (std::size_t i = 0; i < eventCount; ++i) world.happened[i] = (row >> i) & 1;
    return world;
}

static std::vector<bool> truthTable(const Expr &formula, Model &model) {
    std::size_t eventCount = model.getEvents().size();
    std::vector<bool> table;
    for (unsigned row = 0; row < (1u << eventCount); ++row) {
        World world = worldForRow(row, eventCount);
        table.push_back(formula.evaluate(model, world));
    }
    return table;
}

// Add up the probability of every row where the formula is true.
static double bruteForce(const std::vector<bool> &table, const Model &model) {
    const std::vector<Event> &events = model.getEvents();
    double total = 0;
    for (unsigned row = 0; row < table.size(); ++row) {
        if (!table[row]) continue;
        World world = worldForRow(row, events.size());
        double p = 1;
        for (std::size_t i = 0; i < events.size(); ++i) {
            p *= world.happened[i] ? events[i].probability : 1 - events[i].probability;
        }
        total += p;
    }
    return total;
}

// Print the round as commands that can be pasted into ./faultline.
static void report(unsigned seed, const std::string &problem, const Model &model, const Expr &gate,
                   const Expr &formula) {
    std::cout << "FAILED: " << problem << "\nReplay with: ./fuzz " << seed << " 1\n\n" << std::fixed;
    for (const Event &event : model.getEvents()) {
        std::cout << "event " << event.name << " = " << std::setprecision(17) << event.probability << '\n';
    }
    std::cout << "gate g = ";
    gate.print(std::cout);
    std::cout << "\nprob g\nprob ";
    formula.print(std::cout);
    std::cout << "\nequiv g, ";
    formula.print(std::cout);
    std::cout << '\n';
}

// Returns false, after printing a report, if the engine is wrong.
static bool runRound(unsigned seed) {
    std::mt19937 rng{seed};
    Model model;
    std::vector<std::string> names;
    int eventCount = randomInt(rng, 1, MAX_EVENTS);
    for (int i = 0; i < eventCount; ++i) {
        names.push_back("x" + std::to_string(i));
        model.addEvent(names.back(), randomProbability(rng));
    }

    model.addGate("g", randomFormula(rng, names, MAX_DEPTH));
    const Expr &gate = *model.lookUp("g").gate;
    names.push_back("g");
    auto formula = randomFormula(rng, names, MAX_DEPTH);

    BddManager manager;
    Analyzer analyzer{model, manager};
    NodeId gateNode = gate.buildBdd(model, manager);
    NodeId formulaNode = formula->buildBdd(model, manager);
    std::vector<bool> gateTable = truthTable(gate, model);
    std::vector<bool> formulaTable = truthTable(*formula, model);

    std::string problem;
    if (std::abs(analyzer.probability(gateNode) - bruteForce(gateTable, model)) > TOLERANCE) {
        problem = "wrong probability for g";
    } else if (std::abs(analyzer.probability(formulaNode) - bruteForce(formulaTable, model)) > TOLERANCE) {
        problem = "wrong probability for the formula";
    } else if ((gateNode == formulaNode) != (gateTable == formulaTable)) {
        problem = "wrong answer for equiv";
    }
    if (problem.empty()) return true;

    report(seed, problem, model, gate, *formula);
    return false;
}

int main(int argc, char **argv) {
    unsigned seed = std::random_device{}();
    unsigned rounds = DEFAULT_ROUNDS;
    try {
        if (argc > 1) seed = static_cast<unsigned>(std::stoul(argv[1]));
        if (argc > 2) rounds = static_cast<unsigned>(std::stoul(argv[2]));
    } catch (const std::exception &) {
        std::cerr << "Usage: ./fuzz [SEED [ROUNDS]]\n";
        return 2;
    }

    std::cout << "Starting seed: " << seed << std::endl;
    for (unsigned i = 0; i < rounds; ++i) {
        if (!runRound(seed + i)) return 1;
    }
    std::cout << "OK: " << rounds << " rounds, " << 2ull * rounds << " formulas match brute force\n";
}
