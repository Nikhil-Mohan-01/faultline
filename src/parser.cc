export module parser;
import token;
import <memory>;
import <vector>;
import engine;

export class Parser {
    std::vector<Token> tokens;
    std::size_t position = 0;

    // One function per precedence level. parseFormula is the loosest (->).
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePrimary();

    public:
    explicit Parser(std::vector<Token> tokens);

    std::unique_ptr<Expr> parseFormula();
    Token peek() const;  // the current token, or End if there are none left
    Token next();        // returns the current token, then moves past it
};
