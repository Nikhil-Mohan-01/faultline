// shell-impl.cc   (Day 1, extended daily)
// Reads commands, runs them, prints results and errors.
//
//  - One command per line. Ignore blank lines and lines starting with #.
//  - event, gate and set print nothing when they succeed.
//  - An error prints one line to stdout, changes nothing, and does not exit.
//  - See the command and error tables in the guide for exact output.

module shell;

import <exception>;
import <iostream>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;
import engine;
import lexer;
import parser;
import token;

// Take the next token, which must have this type, and return its text.
static std::string expect(Parser &parser, TokenType type) {
    Token token = parser.next();
    if (token.type != type) throw std::runtime_error("syntax");
    return token.value;
}

// Like expect, for a name being declared. "given" is reserved.
static std::string expectNewName(Parser &parser) {
    std::string name = expect(parser, TokenType::Name);
    if (name == "given") throw std::runtime_error("syntax");
    return name;
}

void Shell::run(std::istream &in, std::ostream &out) {
    Lexer lexer{in};
    std::string line;
    while (std::getline(in, line)) {
        try {
            if (!execute(lexer, line, out)) break;
        } catch (const std::exception &e) {
            out << "error: " << e.what() << '\n';
        }
    }
}

bool Shell::execute(Lexer &lexer, std::string &line, std::ostream &out) {
    if (line.starts_with('#')) return true;

    std::vector<Token> tokens = lexer.tokenize(line);
    if (tokens.empty()) return true;

    Parser parser{std::move(tokens)};
    std::string command = parser.next().value;

    if (command == "quit") return false;
    if (command == "event") event(parser);
    else if (command == "gate") gate(parser);
    else if (command == "show") show(parser, out);
    else if (command == "equiv") equiv(parser, out);
    else if (command == "size") size(parser, out);
    else throw std::runtime_error("unknown command");
    return true;
}

// event NAME = P
void Shell::event(Parser &parser) {
    std::string name = expectNewName(parser);
    expect(parser, TokenType::Equals);
    double probability = std::stod(expect(parser, TokenType::Number));
    expect(parser, TokenType::End);
    model.addEvent(name, probability);
}

// gate NAME = F
void Shell::gate(Parser &parser) {
    std::string name = expectNewName(parser);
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
    left->checkNames(model);
    right->checkNames(model);
    bool same = left->buildBdd(model, manager) == right->buildBdd(model, manager);
    out << (same ? "yes" : "no") << '\n';
}

// size F
void Shell::size(Parser &parser, std::ostream &out) {
    auto formula = parser.parseFormula();
    expect(parser, TokenType::End);
    formula->checkNames(model);
    out << manager.size(formula->buildBdd(model, manager)) << '\n';
}
