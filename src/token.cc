// token enum and struct
export module token;

import <string>;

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
    Equals,
    End
};

export struct Token {
    TokenType type;
    std::string value;
};
