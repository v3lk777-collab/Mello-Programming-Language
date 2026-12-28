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

#pragma once

#include "token.hpp"

#include <set>
#include <string>
#include <vector>
#include <unordered_set>

inline const std::unordered_set<std::string> keywordsList = {
    "start", "loop", "use", "wait", "turn_on", "turn_off", "if", "elif", "else", "pulse_in",
    "write", "read", "serial", "scale", "fn", "return", "and", "or", "not", "range",
    "every", "while", "for", "in", "repeat", "on_press", "toggle", "break", "continue",
    "sleep", "pass", "int", "str", "float", "char", "bool", "void", "any", "true", "false",
    "save_memory", "read_memory", "HIGH", "LOW", "millis", "wait_ms", "pin_mode", "module",
    "class", "defined"
};

inline const std::unordered_set<std::string> serialKeywordsList = {
    "start", "print", "println", "read", "write", "available", "availableForWrite", "end",
    "find", "findUntil", "waitUntilSend", "parseFloat", "parseInt", "peek", "readStringUntil"
};

inline const std::unordered_set<std::string> arrayBuiltInFunctions = {
    "len"
};

class Lexer {
private:
    int line;
    int column;
    char current;
    size_t length;
    size_t position;
    std::string source;

    bool isStartOfLine;
    std::vector<int> indentationStack;

private:
    char peek();
    void advance();
    void skipWhitespace();
    void skipComment();
    bool fileIsEmpty();

public:
    std::vector<Token> tokenize();
    Lexer(std::string source);
};