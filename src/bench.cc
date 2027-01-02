// Day 5. Time the BDD against brute force, and good variable orders against bad.
//
// Every formula is (a1 & b1) | (a2 & b2) | ... with two events per pair.
//   good order: a1 b1 a2 b2 ...   bad order: a1 a2 ... b1 b2 ...

import <chrono>;
import <cmath>;
import <iomanip>;
import <iostream>;
import <memory>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;
import analyzer;
import engine;
import truthtable;

static constexpr int MAX_PAIRS = 10;
static constexpr int BDD_REPEATS = 200;  // one BDD run is too quick to time alone

enum class Order { GOOD, BAD };

static void declareEvents(Model &model, int pairs, Order order) {
    auto declare = [&model](const std::string &letter, int i) {
        model.addEvent(letter + std::to_string(i), 0.1);
    };
    if (order == Order::GOOD) {
        for (int i = 1; i <= pairs; ++i) {
            declare("a", i);
            declare("b", i);
        }
    } else {
        for (int i = 1; i <= pairs; ++i) declare("a", i);
        for (int i = 1; i <= pairs; ++i) declare("b", i);
    }
}

static std::unique_ptr<Expr> pairsFormula(int pairs) {
    std::unique_ptr<Expr> formula;
    for (int i = 1; i <= pairs; ++i) {
        std::string number = std::to_string(i);
        std::unique_ptr<Expr> pair = std::make_unique<BinaryExpr>(
            BinaryOp::AND, std::make_unique<NameExpr>("a" + number),
            std::make_unique<NameExpr>("b" + number));
        if (formula) {
            formula = std::make_unique<BinaryExpr>(BinaryOp::OR, std::move(formula), std::move(pair));
        } else {
            formula = std::move(pair);
        }
    }
    return formula;
}

template <typename Work>
static double milliseconds(Work work) {
    auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

struct BddRun {
    double probability;
    int size;
    double time;  // average ms to build the graph from nothing and read the answer
};

static BddRun runBdd(const Expr &formula, Model &model) {
    BddRun run{};
    double total = milliseconds([&] {
        for (int i = 0; i < BDD_REPEATS; ++i) {
            BddManager manager;  // new each time, so nothing is remembered
            NodeId root = formula.buildBdd(model, manager);
            run.probability = Analyzer{model, manager}.probability(root);
            run.size = manager.size(root);
        }
    });
    run.time = total / BDD_REPEATS;
    return run;
}

static void requireSame(double a, double b) {
    if (std::abs(a - b) > 1e-9) throw std::logic_error("the two methods disagree");
}

static void bddAgainstBruteForce() {
    std::cout << "BDD against brute force (good order)\n"
              << "events    BDD ms   brute force ms    speedup\n";
    for (int pairs = 2; pairs <= MAX_PAIRS; ++pairs) {
        Model model;
        declareEvents(model, pairs, Order::GOOD);
        auto formula = pairsFormula(pairs);

        BddRun bdd = runBdd(*formula, model);
        double answer = 0;
        double bruteTime = milliseconds([&] { answer = bruteForce(truthTable(*formula, model), model); });
        requireSame(bdd.probability, answer);

        std::cout << std::setw(6) << 2 * pairs << std::setprecision(4) << std::setw(10) << bdd.time
                  << std::setw(17) << bruteTime << std::setprecision(1) << std::setw(10)
                  << bruteTime / bdd.time << "x\n";
    }
}

static void goodOrderAgainstBad() {
    std::cout << "\nGood order against bad\n"
              << "events   good nodes   bad nodes   good ms    bad ms\n";
    for (int pairs = 2; pairs <= MAX_PAIRS; ++pairs) {
        auto formula = pairsFormula(pairs);
        Model goodModel;
        Model badModel;
        declareEvents(goodModel, pairs, Order::GOOD);
        declareEvents(badModel, pairs, Order::BAD);

        BddRun good = runBdd(*formula, goodModel);
        BddRun bad = runBdd(*formula, badModel);
        requireSame(good.probability, bad.probability);

        std::cout << std::setw(6) << 2 * pairs << std::setw(13) << good.size << std::setw(12) << bad.size
                  << std::setprecision(4) << std::setw(10) << good.time << std::setw(10) << bad.time << '\n';
    }
}

int main() {
    std::cout << std::fixed;
    bddAgainstBruteForce();
    goodOrderAgainstBad();
}
