// token enum and struct

export enum class TokenType {
    Name,
    Number,
    Not,
    And,
    Or,
    Arrow,
    LParen,
    RParen,
    Comma,
    Equals
};

export struct Token {
    TokenType type;
    std::string value;
};
