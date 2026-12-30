// parser-impl.cc   (Day 1)
// Turns tokens into an expression tree.
//
//  - One function per precedence level, loosest first.
//  - Tightest to loosest: ! then & then | then ->
//  - & and | group to the left, -> groups to the right.
//  - Stops after one complete formula. The Shell checks what comes next.

module parser;
import token;
import <memory>;
import <stdexcept>;
import <utility>;
import <vector>;

Parser::Parser(std::vector<Token> tokens) : tokens{std::move(tokens)} {}

// formula -> or ( "->" formula )?
std::unique_ptr<Expr> Parser::parseFormula() {
    auto left = parseOr();
    if (peek().type == TokenType::Arrow) {
        next();
        auto right = parseFormula();  // recursion groups to the right
        return std::make_unique<BinaryExpr>(BinaryOp::IMPLIES, std::move(left), std::move(right));
    }
    return left;
}

// or -> and ( "|" and )*
std::unique_ptr<Expr> Parser::parseOr() {
    auto left = parseAnd();
    while (peek().type == TokenType::Or) {
        next();
        auto right = parseAnd();
        left = std::make_unique<BinaryExpr>(BinaryOp::OR, std::move(left), std::move(right));
    }
    return left;
}

// and -> unary ( "&" unary )*
std::unique_ptr<Expr> Parser::parseAnd() {
    auto left = parseUnary();
    while (peek().type == TokenType::And) {
        next();
        auto right = parseUnary();
        left = std::make_unique<BinaryExpr>(BinaryOp::AND, std::move(left), std::move(right));
    }
    return left;
}

// unary -> "!" unary | primary
std::unique_ptr<Expr> Parser::parseUnary() {
    if (peek().type == TokenType::Not) {
        next();
        return std::make_unique<NotExpr>(parseUnary());
    }
    return parsePrimary();
}

// primary -> NAME | "0" | "1" | "(" formula ")"
std::unique_ptr<Expr> Parser::parsePrimary() {
    Token token = next();
    if (token.type == TokenType::Name && token.value != "given") {
        return std::make_unique<NameExpr>(token.value);
    }
    if (token.type == TokenType::Number && (token.value == "0" || token.value == "1")) {
        return std::make_unique<ConstExpr>(token.value == "1");
    }
    if (token.type == TokenType::LParen) {
        auto inside = parseFormula();
        if (next().type != TokenType::RParen) throw std::runtime_error("syntax");
        return inside;
    }
    throw std::runtime_error("syntax");
}

Token Parser::peek() const {
    if (position >= tokens.size()) return {TokenType::End, ""};
    return tokens[position];
}

Token Parser::next() {
    Token token = peek();
    if (position < tokens.size()) ++position;
    return token;
}
