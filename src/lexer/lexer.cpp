/*
 * Mello Programming Language
 *
 * Copyright (C) 2026 Mohammed Tamer Mohammed Ahmed El-Azab. All Rights Reserved.
 *
 * This source code is proprietary and confidential. Unauthorized copying, 
 * modification, distribution, or use of this file for any academic, 
 * commercial, or competitive purpose, via any medium, is strictly 
 * prohibited without the express written permission of the author.
 */

#include "lexer.hpp"

#include "error_handler.hpp"

#include <cctype>

Lexer::Lexer(std::string source) {
    this->source = std::move(source);
    this->position = 0;

    this->length = this->source.length();
    this->current = (this->length > 0) ? this->source[0] : '\0';

    this->line = 1;
    this->column = 0;

    this->indentationStack.push_back(0);
    this->isStartOfLine = true;
}

char Lexer::peek() {
    if (position + 1 < length) {
        return source[position + 1];
    } else {
        return '\0';
    }
}

void Lexer::advance() {
    column++;

    if (current == '\n') {
        line++;
        column = 0;
    }
    
    do {
        position++;

        if (position < length) {
            current = source[position];
        } else {
            current = '\0';
        }
    } while (current == '\r');
}

void Lexer::skipWhitespace() {
    while (current == ' ' || current == '\t' || current == '\r') {
        advance();
    }
}

void Lexer::skipComment() {
    if (current == '#') {
        while (current != '\n' && current != '\0') {
            advance();
        }
    }
}

bool Lexer::fileIsEmpty() {
    if (current == '\0') {
        return true;
    }

    return false;
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    tokens.reserve(length / 4);

    while (current != '\0') {
        if (isStartOfLine) {
            int currentIndex = 0;

            while (current == ' ' || current == '\t') {
                if (current == '\t') {
                    currentIndex += 4;
                } else {
                    currentIndex += 1;
                }

                advance();
            }

            if (current == '\n' || current == '#') {
                skipComment();

                if (current == '\n') {
                    advance();
                }

                isStartOfLine = true;

                continue;
            }

            int lastIndex = indentationStack.back();

            if (currentIndex > lastIndex) {
                indentationStack.emplace_back(currentIndex);

                tokens.emplace_back(TokenType::INDENT, "", line, column, source);
            } else if (currentIndex < lastIndex) {
                while (!indentationStack.empty() && indentationStack.back() > currentIndex) {
                    indentationStack.pop_back();

                    tokens.emplace_back(TokenType::DEDENT, "", line, column, source);
                }

                if (indentationStack.empty() || indentationStack.back() != currentIndex) [[unlikely]] {
                    ErrorHandler::report("Indentation Error: Unindent does not match any outer level", "", line, column, source);
                }
            }

            isStartOfLine = false;
        }

        if (current == ' ' || current == '\t' || current == '\r') {
            skipWhitespace();

            continue;
        }

        if (current == '#') {
            skipComment();

            continue;
        }

        if (current == '\n') {
            tokens.emplace_back(TokenType::NEWLINE, "", line, column, source);

            advance();

            isStartOfLine = true;
            continue;
        }

        if (fileIsEmpty()) {
            break;
        }

        switch (current) {
        case '+':
            if (peek() == '+') {
                tokens.emplace_back(TokenType::INCREMENT, "++", line, column, source);

                advance();
            } else if (peek() == '=') {
                tokens.emplace_back(TokenType::PLUS_EQUAL, "+=", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::PLUS, "+", line, column, source);
            }

            advance();
            continue;

        case '-':
            if (peek() == '-') {
                tokens.emplace_back(TokenType::DECREMENT, "--", line, column, source);

                advance();
            } else if (peek() == '=') {
                tokens.emplace_back(TokenType::MINUS_EQUAL, "-=", line, column, source);

                advance();
            } else if (peek() == '>') {
                tokens.emplace_back(TokenType::ARROW, "->", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::MINUS, "-", line, column, source);
            }

            advance();
            continue;

        case '*':
            if (peek() == '=') {
                tokens.emplace_back(TokenType::MULTIPLY_EQUAL, "*=", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::MULTIPLY, "*", line, column, source);
            }

            advance();
            continue;

        case '/':
            if (peek() == '=') {
                tokens.emplace_back(TokenType::DIVIDE_EQUAL, "/=", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::DIVIDE, "/", line, column, source);
            }

            advance();
            continue;

        case '%':
            if (peek() == '=') {
                tokens.emplace_back(TokenType::MODULO_EQUAL, "%=", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::MODULO, "%", line, column, source);
            }

            advance();
            continue;

        case '(':
            tokens.emplace_back(TokenType::LPAREN, "(", line, column, source);

            advance();
            continue;

        case ')':
            tokens.emplace_back(TokenType::RPAREN, ")", line, column, source);

            advance();
            continue;

        case '[':
            tokens.emplace_back(TokenType::LBRACKET, "[", line, column, source);

            advance();
            continue;

        case ']':
            tokens.emplace_back(TokenType::RBRACKET, "]", line, column, source);

            advance();
            continue;

        case ',':
            tokens.emplace_back(TokenType::COMMA, ",", line, column, source);

            advance();
            continue;

        case ':':
            tokens.emplace_back(TokenType::COLON, ":", line, column, source);

            advance();
            continue;

        case '.':
            tokens.emplace_back(TokenType::DOT, ".", line, column, source);

            advance();
            continue;

        case '&':
            tokens.emplace_back(TokenType::BITWISE_AND, "&", line, column, source);

            advance();
            continue;

        case '|':
            tokens.emplace_back(TokenType::BITWISE_OR, "|", line, column, source);

            advance();
            continue;

        case '^':
            tokens.emplace_back(TokenType::BITWISE_XOR, "^", line, column, source);

            advance();
            continue;

        case '~':
            tokens.emplace_back(TokenType::BITWISE_NOT, "~", line, column, source);

            advance();
            continue;
        }

        if (current == '!' && peek() == '=') {
            tokens.emplace_back(TokenType::NOT_EQUAL, "!=", line, column, source);

            advance();
            advance();
            continue;
        }

        if (current == '=') {
            if (peek() == '=') {
                tokens.emplace_back(TokenType::EQUALITY, "==", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::EQUAL, "=", line, column, source);
            }

            advance();
            continue;
        }

        if (current == '>') {
            if (peek() == '=') {
                tokens.emplace_back(TokenType::GREATER_EQUAL, ">=", line, column, source);

                advance();
            } else if (peek() == '>') {
                tokens.emplace_back(TokenType::RSHIFT, ">>", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::GREATER, ">", line, column, source);
            }

            advance();
            continue;
        }

        if (current == '<') {
            if (peek() == '=') {
                tokens.emplace_back(TokenType::LESS_EQUAL, "<=", line, column, source);

                advance();
            } else if (peek() == '<') {
                tokens.emplace_back(TokenType::LSHIFT, "<<", line, column, source);

                advance();
            } else {
                tokens.emplace_back(TokenType::LESS, "<", line, column, source);
            }

            advance();
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(current))) {
            std::string number;
            bool isFloat = false;

            if (current == '0' && (peek() == 'x' || peek() == 'X')) {
                number += current;

                advance();

                number += current;

                advance();

                if (!std::isxdigit(static_cast<unsigned char>(current))) {
                    ErrorHandler::report("Expected hexadecimal digit after 0x", number, line, column, source);

                    continue;
                }

                while (current != '\0' && (std::isxdigit(static_cast<unsigned char>(current)))) {
                    number += current;

                    advance();
                }

                if (std::isalnum(static_cast<unsigned char>(current)) || current == '_') {
                    ErrorHandler::report("Invalid hexadecimal number", number + current, line, column, source);

                    continue;
                }

                tokens.emplace_back(TokenType::INTEGER, number, line, column, source);

                continue;
            }

            while (current != '\0' && current != '\n' && (std::isdigit(static_cast<unsigned char>(current)) || current == '.')) {
                if (current == '.') {
                    if (!isFloat) {
                        isFloat = true;
                    } else {
                        ErrorHandler::report("Can't type two dots in the same number", "..", line, column, source);
                    }
                }

                number += current;

                advance();
            }

            if (current == 's' || current == 'm' || current == 'h') {
                number += current;

                advance();
            }

            if (isFloat) {
                tokens.emplace_back(TokenType::FLOAT, number, line, column, source);
            } else {
                tokens.emplace_back(TokenType::INTEGER, number, line, column, source);
            }

            continue;
        }

        if (current == '"' || current == '\'') {
            std::string word;
            char quoteType = current;

            advance();

            while (current != '\0' && current != '\n' && current != quoteType) {
                if (current == '\\') {
                    advance();

                    if (current == '\0' || current == '\n') {
                        break;
                    }

                    word += '\\';
                    word += current;

                    advance();

                    continue;
                }

                word += current;

                advance();
            }

            if (current == quoteType) {
                if (current == '\'' && word.length() == 1) {
                    tokens.emplace_back(TokenType::CHARACTER, word, line, column, source);
                } else {
                    tokens.emplace_back(TokenType::STRING, word, line, column, source);
                }

                advance();
            } else {
                ErrorHandler::report("Unterminated string literal", "", line, column, source);
            }

            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(current)) || current == '_') {
            std::string word;

            while (current != '\0' && (std::isalnum(static_cast<unsigned char>(current)) || current == '_')) {
                word += current;

                advance();
            }

            if (keywordsList.contains(word) || serialKeywordsList.contains(word) || arrayBuiltInFunctions.contains(word)) {
                if (word == "true" || word == "false") {
                    tokens.emplace_back(TokenType::BOOLEAN, word, line, column, source);
                } else {
                    tokens.emplace_back(TokenType::KEYWORD, word, line, column, source);
                }
            } else {
                tokens.emplace_back(TokenType::IDENTIFIER, word, line, column, source);
            }

            continue;
        }

        [[unlikely]] ErrorHandler::report("Unknown character", std::string(1, current), line, column, source);

        advance(); 
    }

    while (indentationStack.size() > 1) {
        indentationStack.pop_back();

        tokens.emplace_back(TokenType::DEDENT, "", line, column, source);
    }

    tokens.emplace_back(TokenType::EndOfFile, "", line, column, source);

    return tokens;
}