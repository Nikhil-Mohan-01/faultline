// lexer-impl.cc   (Day 1)
// Turns one line of text into a list of tokens.
//
//  - Token kinds: names, numbers, and the symbols ! & | -> ( ) , =
//  - Skips spaces. "a&b" and "a & b" give the same tokens.
//  - "-" is only legal as the start of "->".
//  - Anything unrecognised is a syntax error.

// TODO: your declarations

module lexer;

import <string>;
import <vector>;
import <sstream>;
import <stdexcept>;
import token;


Lexer::Lexer(std::istream &input) : input(input) {}

std::vector<Token> Lexer::tokenize(std::string &line) {
    std::vector<Token> tokens;

    // TODO: Identify tokens in the line and add them to the tokens vector

    for (std::size_t i = 0; i < line.length(); ++i) {
        if (line[i] == ' ') {
            continue;
        } else if (line[i] == '!') {
            tokens.push_back({TokenType::Not, "!"});
        } else if (line[i] == '&') {
            tokens.push_back({TokenType::And, "&"});
        } else if (line[i] == '|') {
            tokens.push_back({TokenType::Or, "|"});
        } else if (line[i] == '-') {
            if (i + 1 < line.length() && line[i + 1] == '>') {
                tokens.push_back({TokenType::Arrow, "->"});
                ++i; // Skip the next character
            } else {
                // Handle error for invalid token
                throw std::runtime_error("Invalid token: '-'");
            }
        } else if (line[i] == '(') {
            tokens.push_back({TokenType::LParen, "("});
        } else if (line[i] == ')') {
            tokens.push_back({TokenType::RParen, ")"});
        } else if (line[i] == ',') {
            tokens.push_back({TokenType::Comma, ","});
        } else if (line[i] == '=') {
            tokens.push_back({TokenType::Equals, "="});
        } else if (isdigit(line[i])) {
            std::string number;
            while (i < line.length() && isdigit(line[i])) {
                number += line[i];
                ++i;
            }
            // Optional decimal part: a '.' followed by at least one digit
            if (i + 1 < line.length() && line[i] == '.' && isdigit(line[i + 1])) {
                number += line[i];
                ++i;
                while (i < line.length() && isdigit(line[i])) {
                    number += line[i];
                    ++i;
                }
            }
            --i; // Adjust for the outer loop increment
            tokens.push_back({TokenType::Number, number});
        } else if (isalpha(line[i]) || line[i] == '_') {
            std::string name;
            while (i < line.length() && (isalnum(line[i]) || line[i] == '_')) {
                name += line[i];
                ++i;
            }
            --i; // Adjust for the outer loop increment
            tokens.push_back({TokenType::Name, name});
        } else {
            // Handle error for unrecognized character
            throw std::runtime_error(std::string("Unrecognized character: ") + line[i]);
        }
    }

    return tokens;
}
