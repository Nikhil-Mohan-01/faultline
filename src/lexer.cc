export module lexer;

import token;
import <istream>;
import <string>;
import <vector>;


// TODO: your definitions

export class Lexer {
    std::istream &input;

    public:
    Lexer(std::istream &input);

    std::vector<Token> tokenize(std::string &line);
};

