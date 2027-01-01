export module shell;

import <iostream>;
import <string>;
import engine;
import lexer;
import parser;

export class Shell {
    Model model;
    BddManager manager;  // shared by every command, so equal formulas get equal nodes

    bool execute(Lexer &lexer, std::string &line, std::ostream &out);  // false means quit

    // One function per command. Each reads what follows the command word.
    void event(Parser &parser);
    void gate(Parser &parser);
    void show(Parser &parser, std::ostream &out);
    void equiv(Parser &parser, std::ostream &out);
    void size(Parser &parser, std::ostream &out);

    public:
    void run(std::istream &in, std::ostream &out);
};
