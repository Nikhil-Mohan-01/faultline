export module lexer;

import token;
import "lexer-impl.cc"; // is this even needed
import <vector>;


// TODO: your definitions

class Lexer {
    std::istream input;

    public:
    Lexer(std::istream &input);

    std::vector<Token> tokenize(std::string &line);
};

