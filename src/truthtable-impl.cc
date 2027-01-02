// truthtable-impl.cc   (Days 4 and 5)
// Brute force over every combination of events.

module truthtable;

import <vector>;
import engine;

std::vector<bool> truthTable(const Expr &formula, Model &model) {
    std::size_t eventCount = model.getEvents().size();
    std::size_t rows = std::size_t{1} << eventCount;
    std::vector<bool> table(rows);
    World world{std::vector<bool>(eventCount)};
    for (std::size_t row = 0; row < rows; ++row) {
        for (std::size_t i = 0; i < eventCount; ++i) world.happened[i] = (row >> i) & 1;
        table[row] = formula.evaluate(model, world);
    }
    return table;
}

double bruteForce(const std::vector<bool> &table, const Model &model) {
    const std::vector<Event> &events = model.getEvents();
    double total = 0;
    for (std::size_t row = 0; row < table.size(); ++row) {
        if (!table[row]) continue;
        double p = 1;
        for (std::size_t i = 0; i < events.size(); ++i) {
            p *= ((row >> i) & 1) ? events[i].probability : 1 - events[i].probability;
        }
        total += p;
    }
    return total;
}
