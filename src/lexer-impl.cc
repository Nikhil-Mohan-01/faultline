// lexer-impl.cc   (Day 1)
// Turns one line of text into a list of tokens.
//
//  - Token kinds: names, numbers, and the symbols ! & | -> ( ) , =
//  - Skips whitespace. "a&b" and "a & b" give the same tokens.
//  - "-" is only legal as the start of "->".
//  - Anything unrecognised becomes an Invalid token and ends the list. The
//    Parser or Shell reports it, so an unknown command is still noticed first.

module lexer;

import <cctype>;
import <string>;
import <vector>;
import <sstream>;
import token;


// The standard versions are undefined for negative chars, such as accented letters.
static bool isSpace(unsigned char c) { return std::isspace(c); }
static bool isDigit(unsigned char c) { return std::isdigit(c); }
static bool isLetter(unsigned char c) { return std::isalpha(c); }
static bool isLetterOrDigit(unsigned char c) { return std::isalnum(c); }

Lexer::Lexer(std::istream &input) : input(input) {}

std::vector<Token> Lexer::tokenize(std::string &line) {
    std::vector<Token> tokens;

    for (std::size_t i = 0; i < line.length(); ++i) {
        if (isSpace(line[i])) {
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
                tokens.push_back({TokenType::Invalid, "-"});
                return tokens;
            }
        } else if (line[i] == '(') {
            tokens.push_back({TokenType::LParen, "("});
        } else if (line[i] == ')') {
            tokens.push_back({TokenType::RParen, ")"});
        } else if (line[i] == ',') {
            tokens.push_back({TokenType::Comma, ","});
        } else if (line[i] == '=') {
            tokens.push_back({TokenType::Equals, "="});
        } else if (isDigit(line[i])) {
            std::string number;
            while (i < line.length() && isDigit(line[i])) {
                number += line[i];
                ++i;
            }
            // Optional decimal part: a '.' followed by at least one digit
            if (i + 1 < line.length() && line[i] == '.' && isDigit(line[i + 1])) {
                number += line[i];
                ++i;
                while (i < line.length() && isDigit(line[i])) {
                    number += line[i];
                    ++i;
                }
            }
            --i; // Adjust for the outer loop increment
            tokens.push_back({TokenType::Number, number});
        } else if (isLetter(line[i]) || line[i] == '_') {
            std::string name;
            while (i < line.length() && (isLetterOrDigit(line[i]) || line[i] == '_')) {
                name += line[i];
                ++i;
            }
            --i; // Adjust for the outer loop increment
            tokens.push_back({TokenType::Name, name});
        } else {
            tokens.push_back({TokenType::Invalid, std::string(1, line[i])});
            return tokens;
        }
    }

    return tokens;
}
