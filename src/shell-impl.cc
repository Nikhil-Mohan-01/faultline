// shell-impl.cc   (Day 1, extended daily)
// Reads commands, runs them, prints results and errors.
//
//  - One command per line. Ignore blank lines and lines starting with #,
//    even if the # is indented.
//  - event, gate and set print nothing when they succeed.
//  - An error prints one line to stdout, changes nothing, and does not exit.
//  - See the command and error tables in the guide for exact output.

module shell;

import <cstdlib>;
import <exception>;
import <iomanip>;
import <iostream>;
import <memory>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;
import analyzer;
import engine;
import lexer;
import ordering;
import parser;
import simulator;
import token;

// Take the next token, which must have this type, and return its text.
static std::string expect(Parser &parser, TokenType type) {
    Token token = parser.next();
    if (token.type != type) throw std::runtime_error("syntax");
    return token.value;
}

// Like expect, for the name of an event or gate. "given" is reserved.
static std::string expectName(Parser &parser) {
    std::string name = expect(parser, TokenType::Name);
    if (name == "given") throw std::runtime_error("syntax");
    return name;
}

// The "NAME = P" part of event and set.
static std::pair<std::string, double> expectNameAndProbability(Parser &parser) {
    std::string name = expectName(parser);
    expect(parser, TokenType::Equals);
    // strtod, unlike stod, does not throw when there are too many digits
    double probability = std::strtod(expect(parser, TokenType::Number).c_str(), nullptr);
    expect(parser, TokenType::End);
    return {name, probability};
}

// A positive whole number.
static long long expectCount(Parser &parser) {
    std::string text = expect(parser, TokenType::Number);
    if (text.find('.') != std::string::npos) throw std::runtime_error("syntax");
    try {
        long long count = std::stoll(text);
        if (count > 0) return count;
    } catch (const std::out_of_range &) {
        // too big to store: fall through to the syntax error
    }
    throw std::runtime_error("syntax");
}

static void printProbability(std::ostream &out, double probability) {
    out << std::fixed << std::setprecision(6) << probability << '\n';
}

void Shell::run(std::istream &in, std::ostream &out, const std::string &prompt) {
    Lexer lexer{in};
    std::string line;
    while (out << prompt << std::flush, std::getline(in, line)) {
        try {
            if (!execute(lexer, line, out)) break;
        } catch (const std::exception &e) {
            out << "error: " << e.what() << '\n';
        }
    }
}

bool Shell::execute(Lexer &lexer, std::string &line, std::ostream &out) {
    std::size_t start = line.find_first_not_of(" \t");
    if (start != std::string::npos && line[start] == '#') return true;

    std::vector<Token> tokens = lexer.tokenize(line);
    if (tokens.empty()) return true;

    Parser parser{std::move(tokens)};
    std::string command = parser.next().value;

    if (command == "quit") {
        expect(parser, TokenType::End);
        return false;
    }
    if (command == "event") event(parser);
    else if (command == "gate") gate(parser);
    else if (command == "show") show(parser, out);
    else if (command == "equiv") equiv(parser, out);
    else if (command == "size") size(parser, out);
    else if (command == "dot") dot(parser, out);
    else if (command == "prob") prob(parser, out);
    else if (command == "set") set(parser);
    else if (command == "rank") rank(parser, out);
    else if (command == "simulate") simulate(parser, out);
    else throw std::runtime_error("unknown command");
    return true;
}

Graph Shell::build(const std::vector<const Expr *> &formulas) {
    for (const Expr *formula : formulas) formula->checkNames(model);
    return buildGraph(formulas, model);
}

// event NAME = P
void Shell::event(Parser &parser) {
    auto [name, probability] = expectNameAndProbability(parser);
    model.addEvent(name, probability);
}

// gate NAME = F
void Shell::gate(Parser &parser) {
    std::string name = expectName(parser);
    expect(parser, TokenType::Equals);
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    model.addGate(name, std::move(formula));
}

// show F
void Shell::show(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    formula->checkNames(model);
    formula->print(out);
    out << '\n';
}

// equiv F , G
void Shell::equiv(Parser &parser, std::ostream &out) {
    auto left = parser.parseFormula();
    expect(parser, TokenType::Comma);
    auto right = parser.parseFormula();
    expect(parser, TokenType::End);
    Graph graph = build({left.get(), right.get()});
    out << (graph.roots[0] == graph.roots[1] ? "yes" : "no") << '\n';
}

// size F
void Shell::size(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    Graph graph = build({formula.get()});
    out << graph.manager.size(graph.roots[0]) << '\n';
}

// dot F
void Shell::dot(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    Graph graph = build({formula.get()});
    std::vector<std::string> names;
    for (const Event &event : model.getEvents()) names.push_back(event.name);
    graph.manager.printDot(graph.roots[0], names, out);
}

// prob F   or   prob F given G
void Shell::prob(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    std::unique_ptr<Expr> condition;
    if (parser.peek().value == "given") {
        parser.next();
        condition = parser.parseFormula();
    }
    expect(parser, TokenType::End);

    std::vector<const Expr *> formulas{formula.get()};
    if (condition) formulas.push_back(condition.get());
    Graph graph = build(formulas);
    Analyzer analyzer{model, graph.manager};
    if (condition) printProbability(out, analyzer.given(graph.roots[0], graph.roots[1]));
    else printProbability(out, analyzer.probability(graph.roots[0]));
}

// set NAME = P
void Shell::set(Parser &parser) {
    auto [name, probability] = expectNameAndProbability(parser);
    model.setProbability(name, probability);
}

// rank F
void Shell::rank(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    Graph graph = build({formula.get()});
    for (const Fix &fix : Analyzer{model, graph.manager}.rank(graph.roots[0])) {
        out << fix.event << (fix.certain ? " certain " : " impossible ");
        printProbability(out, fix.risk);
    }
}

// simulate F N
void Shell::simulate(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    long long trials = expectCount(parser);
    expect(parser, TokenType::End);
    formula->checkNames(model);

    Estimate result = Simulator{model, nextSeed++}.estimate(*formula, trials);
    out << std::fixed << std::setprecision(4)
        << result.value << " [" << result.low << ", " << result.high << "]\n";
}
