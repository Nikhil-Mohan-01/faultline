export module shell;

import <iostream>;
import <string>;
import <vector>;
import engine;
import lexer;
import ordering;
import parser;

export class Shell {
    Model model;
    unsigned nextSeed = 1;  // a new seed per simulate, but the same ones every session

    bool execute(Lexer &lexer, std::string &line, std::ostream &out);  // false means quit

    // Checks the names, then builds the graph. Formulas that will be compared or
    // combined must be built together.
    Graph build(const std::vector<const Expr *> &formulas);

    // One function per command. Each reads what follows the command word.
    void event(Parser &parser);
    void gate(Parser &parser);
    void show(Parser &parser, std::ostream &out);
    void equiv(Parser &parser, std::ostream &out);
    void size(Parser &parser, std::ostream &out);
    void dot(Parser &parser, std::ostream &out);
    void prob(Parser &parser, std::ostream &out);
    void set(Parser &parser);
    void rank(Parser &parser, std::ostream &out);
    void simulate(Parser &parser, std::ostream &out);

    public:
    // prompt is printed before each line is read
    void run(std::istream &in, std::ostream &out, const std::string &prompt = "");
};
