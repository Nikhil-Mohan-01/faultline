// Day 4. Random formulas: compare the BDD probability with a brute-force sum
// over every row of the truth table. Print the seed so failures can be replayed.
//
// Usage: ./fuzz                 10,000 rounds from a random seed
//        ./fuzz SEED [ROUNDS]   round i uses SEED + i, so ./fuzz SEED 1 replays one round
//
// Each round makes a random gate and a random formula that may use it. It checks
//   1. both probabilities against brute force, and
//   2. that the two share a BDD node exactly when their truth tables match.
// It does both with the automatic variable order and again with a random one.
// Check 2 matters because a BDD that is not fully reduced still gives correct
// probabilities, so check 1 alone would miss a broken reduction rule.

import <algorithm>;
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
import ordering;
import truthtable;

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

// Returns what is wrong with the graph of {gate, formula}, or "" if nothing is.
static std::string findProblem(Graph &graph, const Model &model, const std::vector<bool> &gateTable,
                               const std::vector<bool> &formulaTable) {
    Analyzer analyzer{model, graph.manager};
    NodeId gate = graph.roots[0];
    NodeId formula = graph.roots[1];
    if (std::abs(analyzer.probability(gate) - bruteForce(gateTable, model)) > TOLERANCE) {
        return "wrong probability for g";
    }
    if (std::abs(analyzer.probability(formula) - bruteForce(formulaTable, model)) > TOLERANCE) {
        return "wrong probability for the formula";
    }
    if ((gate == formula) != (gateTable == formulaTable)) return "wrong answer for equiv";
    return "";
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

    std::vector<bool> gateTable = truthTable(gate, model);
    std::vector<bool> formulaTable = truthTable(*formula, model);

    Graph automatic = buildGraph({&gate, formula.get()}, model);
    std::string problem = findProblem(automatic, model, gateTable, formulaTable);
    if (problem.empty()) {
        std::vector<int> order;
        for (int i = 0; i < eventCount; ++i) order.push_back(i);
        std::shuffle(order.begin(), order.end(), rng);
        Graph shuffled{BddManager{order}, {}};
        shuffled.roots.push_back(gate.buildBdd(model, shuffled.manager));
        shuffled.roots.push_back(formula->buildBdd(model, shuffled.manager));
        problem = findProblem(shuffled, model, gateTable, formulaTable);
        if (!problem.empty()) problem += " (only with a random variable order)";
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
