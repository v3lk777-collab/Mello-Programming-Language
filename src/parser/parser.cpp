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

#include "parser.hpp"

#include "lexer.hpp"
#include "error_handler.hpp"

#include <cctype>
#include <algorithm>

Parser::Parser(const std::vector<Token>& tokens, const std::string& source)
    : tokens(tokens), source(source), position(0) {

    if (!tokens.empty()) {
        current = tokens[0];
    }
}

Token Parser::peek() const noexcept {
    if (position + 1 < tokens.size()) {
        return tokens[position + 1];
    } else {
        return Token(TokenType::EndOfFile, "", current.line);
    }
}

void Parser::advance() noexcept {
    if (position < tokens.size()) {
        position++;
    }

    if (position < tokens.size()) {
        current = tokens[position];
    } else {
        current = Token(TokenType::EndOfFile, "", current.line);
    }
}

bool Parser::match(TokenType type) noexcept {
    if (current.type == type) {
        advance();

        return true;
    }
    
    return false;
}

void Parser::consume(TokenType type, const std::string& errorMessage) {
    if (current.type == type) {
        advance();
    } else {
        ErrorHandler::report(errorMessage, current.value, current.line, current.column, this->source);
    }
}

std::unique_ptr<ExpressionNode> Parser::parseExpression() {
    return parseLogicalOr();
}

std::unique_ptr<ExpressionNode> Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();

    while (current.type == TokenType::KEYWORD && current.value == "or") {
        Token op = current;

        advance();

        auto right = parseLogicalAnd();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseLogicalAnd() {
    auto left = parseLogicalNot();

    while (current.type == TokenType::KEYWORD && current.value == "and") {
        Token op = current;

        advance();

        auto right = parseLogicalNot();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseLogicalNot() {
    if (current.type == TokenType::KEYWORD && current.value == "not") {
        Token op = current;
        
        advance();

        auto right = parseLogicalNot();

        return std::make_unique<UnaryOpNode>(op, std::move(right));
    }

    return parseEquality();
}

std::unique_ptr<ExpressionNode> Parser::parseEquality() {
    auto left = parseComparison();

    while (current.type == TokenType::EQUALITY || current.type == TokenType::NOT_EQUAL) {
        Token op = current;

        advance();

        auto right = parseComparison();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseComparison() {
    auto left = parseBitwise();

    while (current.type == TokenType::GREATER || current.type == TokenType::GREATER_EQUAL || current.type == TokenType::LESS || current.type == TokenType::LESS_EQUAL) {
        Token op = current;

        advance();
        auto right = parseBitwise();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseBitwise() {
    auto left = parseTerm();

    while (current.type == TokenType::BITWISE_AND || current.type == TokenType::BITWISE_OR || current.type == TokenType::BITWISE_XOR || current.type == TokenType::LSHIFT || current.type == TokenType::RSHIFT) {
        std::string bitwise = current.value;

        advance();
        auto right = parseTerm();

        left = std::make_unique<BitwiseNode>(std::move(left), std::move(bitwise), std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseTerm() {
    auto left = parseFactor();

    while (current.type == TokenType::PLUS || current.type == TokenType::MINUS) {
        Token op = current;

        advance();
        auto right = parseFactor();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseFactor() {
    auto left = parseUnary();

    while (current.type == TokenType::MULTIPLY || current.type == TokenType::DIVIDE || current.type == TokenType::MODULO) {
        Token op = current;

        advance();
        auto right = parseUnary();

        left = std::make_unique<BinaryOpNode>(std::move(left), op, std::move(right));
    }

    return left;
}

std::unique_ptr<ExpressionNode> Parser::parseUnary() {
    if (current.type == TokenType::BITWISE_NOT) {
        Token op = current;

        advance();

        auto right = parseUnary();

        return std::make_unique<UnaryOpNode>(std::move(op), std::move(right));
    }

    if (current.type == TokenType::MINUS || current.type == TokenType::PLUS) {
        Token op = current;

        advance();

        auto right = parseUnary();

        return std::make_unique<UnaryOpNode>(std::move(op), std::move(right));
    }

    return parsePrimary();
}

std::unique_ptr<ExpressionNode> Parser::parsePrimary() {
    if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT) {
        Token t = current;

        advance();

        return std::make_unique<LiteralNode>(t);
    }

    if (current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD) {
        Token t = current;
        std::string name = current.value;

        advance();

        if (current.type == TokenType::DOT) {
            advance();

            std::string methodName = current.value;

            advance();

            std::string targetName = name + "." + methodName;

            if (current.type == TokenType::EQUAL) {
                advance();

                std::unique_ptr<ExpressionNode> value = parseExpression();

                return std::make_unique<MemberAssignNode>(std::move(name), std::move(methodName), std::move(value));
            } else if (current.type == TokenType::PLUS_EQUAL || current.type == TokenType::MINUS_EQUAL || current.type == TokenType::MULTIPLY_EQUAL || current.type == TokenType::DIVIDE_EQUAL ||  current.type == TokenType::MODULO_EQUAL) {
                std::string op = current.value;

                advance();

                auto value = parseExpression();

                return std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op), std::move(value));
            } else if (current.type == TokenType::INCREMENT || current.type == TokenType::DECREMENT) {
                std::string op = (current.type == TokenType::INCREMENT) ? "++" : "--";

                advance();

                return std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op));
            } else if (current.type == TokenType::LPAREN) {
                advance();

                std::vector<std::unique_ptr<ExpressionNode>> args;

                if (current.type != TokenType::RPAREN) {
                    args.push_back(parseExpression());

                    while (current.type == TokenType::COMMA) {
                        advance();

                        args.push_back(parseExpression());
                    }
                }

                consume(TokenType::RPAREN, "Expected ')' after method arguments");

                if (arraysNamesList.contains(name) && arrayBuiltInFunctions.contains(methodName)) {
                    return std::make_unique<ArrayBuiltInFunctionsNode>(std::move(name), std::move(methodName), std::move(args));
                }

                std::unique_ptr<ASTNode> methodCall;

                if (name == "serial") {
                    methodCall = std::make_unique<SerialFunctionsCallNode>(std::move(methodName), std::move(args), current.line, current.column, this->source);
                } else {
                    methodCall = std::make_unique<FunctionCallNode>(std::move(methodName), std::move(args), false, current.line, current.column, this->source);
                }

                return std::make_unique<MethodCallNode>(std::move(name), std::move(methodCall), current.line, current.column, this->source);
            } else if (current.type == TokenType::LBRACKET) {
                advance();

                auto indexExpression = parseExpression();

                consume(TokenType::RBRACKET, "Expected ']' after array index");

                return std::make_unique<ArrayIndexNode>(std::move(targetName), std::move(indexExpression));
            } else {
                return std::make_unique<MemberAccessNode>(std::move(name), std::move(methodName));
            }
        }

        if (current.type == TokenType::LBRACKET) {
            advance();

            auto indexExpression = parseExpression();

            consume(TokenType::RBRACKET, "Expected ']' after array index");

            if (!arraysNamesList.contains(name) && !std::ranges::contains(currentFuncParamNames, name)) {
                ErrorHandler::report("Undefined array name", name, current.line, current.column, this->source);
            }

            return std::make_unique<ArrayIndexNode>(name, std::move(indexExpression));
        }

        if (current.type == TokenType::LPAREN) {
            advance();

            std::vector<std::unique_ptr<ExpressionNode>> args;

            while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
                if (current.type == TokenType::COMMA) {
                    advance();

                    if (current.type == TokenType::RPAREN) {
                        ErrorHandler::report("Trailing comma found in function call arguments", current.value, current.line, current.column, this->source);
                    }
                }

                if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD || current.type == TokenType::STRING || current.type == TokenType::CHARACTER || current.type == TokenType::BOOLEAN  || current.type == TokenType::LPAREN || current.type == TokenType::PLUS || current.type == TokenType::MINUS) {
                    args.push_back(parseExpression());
                } else {
                    ErrorHandler::report("Unexpected token inside function call:", current.value, current.line, current.column, this->source);

                    advance();

                    continue;
                }
            }

            consume(TokenType::RPAREN, "Expected ')' after function arguments");

            if (keywordsList.count(name)) {
                if (name == "int" || name == "str" || name == "float" || name == "char") {
                    return std::make_unique<TypeConversionCallNode>(name, std::move(args), current.line, current.column, this->source);
                } else {
                    return std::make_unique<BuiltInFunctionCallNode>(name, std::move(args), current.line, current.column, this->source);
                }
            } else if (userDefinedClassesNames.contains(name)) {
                return std::make_unique<ObjectCreationNode>(std::move(name), std::move(args), current.line, current.column, this->source);
            } else {
                return std::make_unique<FunctionCallNode>(name, std::move(args), false, current.line, current.column, this->source);
            }
        }

        return std::make_unique<LiteralNode>(t);
    }

    if (current.type == TokenType::STRING) {
        Token t = current;

        t.value = "\"" + t.value + "\"";

        advance();

        return std::make_unique<LiteralNode>(t);
    }

    if (current.type == TokenType::CHARACTER) {
        Token t = current;

        t.value = "\'" + t.value + "\'";

        advance();

        return std::make_unique<LiteralNode>(t);
    }

    if (current.type == TokenType::BOOLEAN) {
        Token t = current;

        advance();

        return std::make_unique<LiteralNode>(t);
    }

    if (current.type == TokenType::LPAREN) {
        advance();

        auto expression = parseExpression();

        consume(TokenType::RPAREN, "Expected ')' in expression");

        return std::make_unique<GroupNode>(std::move(expression));
    }

    ErrorHandler::report("Unexpected token in expression:", current.value, current.line, current.column, this->source);

    return {};
}

std::vector<std::unique_ptr<ASTNode>> Parser::parseBlock() {
    std::vector<std::unique_ptr<ASTNode>> body;

    while (current.type != TokenType::DEDENT && current.type != TokenType::EndOfFile) {
        if (match(TokenType::NEWLINE)) {
            continue;
        }

        if (current.type == TokenType::IDENTIFIER) {
            std::string name = current.value;

            advance();

            if (current.type == TokenType::LBRACKET) {
                body.push_back(parseArrayAssignment(name));
            } else if (current.type == TokenType::EQUAL) {
                body.push_back(parseAssignment(name));
            } else if (current.type == TokenType::LPAREN) {
                body.push_back(parseFunctionCall(name));
            } else if (current.type == TokenType::PLUS_EQUAL) {
                advance();
                auto value = parseExpression();

                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "+=", std::move(value)));
            } else if (current.type == TokenType::MINUS_EQUAL) {
                advance();
                auto value = parseExpression();

                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "-=", std::move(value)));
            } else if (current.type == TokenType::MULTIPLY_EQUAL) {
                advance();
                auto value = parseExpression();

                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "*=", std::move(value)));
            } else if (current.type == TokenType::DIVIDE_EQUAL) {
                advance();
                auto value = parseExpression();

                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "/=", std::move(value)));
            } else if (current.type == TokenType::MODULO_EQUAL) {
                advance();
                auto value = parseExpression();

                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "%=", std::move(value)));
            } else if (current.type == TokenType::INCREMENT) {
                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "++"));
            } else if (current.type == TokenType::DECREMENT) {
                advance();
                reassignedVariables.insert(name);

                body.push_back(std::make_unique<CompoundAssignNode>(name, "--"));
            } else if (current.type == TokenType::DOT) {
                advance();

                std::string methodName = current.value;

                advance();

                std::string targetName = name + "." + methodName;

                if (current.type == TokenType::LBRACKET) {
                    body.push_back(parseArrayAssignment(targetName));
                } else if (current.type == TokenType::EQUAL) {
                    advance();

                    if (current.type == TokenType::LBRACKET) {
                        auto arrayNode = parseArrayLiteral(targetName);

                        body.push_back(std::move(arrayNode));
                    } else {
                        std::unique_ptr<ExpressionNode> value = parseExpression();

                        body.push_back(std::make_unique<MemberAssignNode>(std::move(name), std::move(methodName), std::move(value)));
                    }
                } else if (current.type == TokenType::PLUS_EQUAL || current.type == TokenType::MINUS_EQUAL || current.type == TokenType::MULTIPLY_EQUAL || current.type == TokenType::DIVIDE_EQUAL ||  current.type == TokenType::MODULO_EQUAL) {
                    std::string op = current.value;

                    advance();

                    auto value = parseExpression();

                    body.push_back(std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op), std::move(value)));
                } else if (current.type == TokenType::INCREMENT || current.type == TokenType::DECREMENT) {
                    std::string op = (current.type == TokenType::INCREMENT) ? "++" : "--";

                    advance();

                    body.push_back(std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op)));
                } else if (current.type == TokenType::LPAREN) {
                    std::unique_ptr<ASTNode> methodCall;

                    if (name == "serial") {
                        methodCall = parseSerialFunctionsCall(methodName);
                    } else {
                        methodCall = parseFunctionCall(methodName);
                    }
                    
                    body.push_back(std::make_unique<MethodCallNode>(name, std::move(methodCall), current.line, current.column, this->source));
                } else {
                    body.push_back(std::make_unique<MemberAccessNode>(std::move(name), std::move(methodName)));
                }
            }
        } else if (current.type == TokenType::KEYWORD) {
            std::string keyword = current.value;

            if (keyword == "module") {
                body.push_back(parseModule());
            } else if (keyword == "if") {
                body.push_back(parseIfStatement());
            } else if (keyword == "fn") {
                body.push_back(parseUserFuncDefinition());
            } else if (keyword == "return") {
                body.push_back(parseReturnStatement());
            } else if (keyword == "every") {
                body.push_back(parseEveryStatement());
            } else if (keyword == "while") {
                body.push_back(parseWhileStatement());
            } else if (keyword == "for") {
                body.push_back(parseForStatement());
            } else if (keyword == "repeat") {
                body.push_back(parseRepeatStatement());
            } else if (keyword == "on_press") {
                body.push_back(parseOnPressStatement());
            } else if (keyword == "break" || keyword == "continue") {
                body.push_back(parseControlTransferStatements(keyword));
            } else if (keyword == "int" || keyword == "str" || keyword == "float") {
                body.push_back(parseTypeConversionCall(keyword));
            } else {
                advance();

                if (current.type == TokenType::DOT) {
                    advance();

                    std::string methodName = current.value;

                    advance();

                    std::string targetName = keyword + "." + methodName;

                    if (current.type == TokenType::EQUAL) {
                        advance();

                        std::unique_ptr<ExpressionNode> value = parseExpression();

                        body.push_back(std::make_unique<MemberAssignNode>(std::move(keyword), std::move(methodName), std::move(value)));
                    } else if (current.type == TokenType::PLUS_EQUAL || current.type == TokenType::MINUS_EQUAL || current.type == TokenType::MULTIPLY_EQUAL || current.type == TokenType::DIVIDE_EQUAL ||  current.type == TokenType::MODULO_EQUAL) {
                        std::string op = current.value;

                        advance();

                        auto value = parseExpression();

                        body.push_back(std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op), std::move(value)));
                    } else if (current.type == TokenType::INCREMENT || current.type == TokenType::DECREMENT) {
                        std::string op = (current.type == TokenType::INCREMENT) ? "++" : "--";

                        advance();

                        body.push_back(std::make_unique<CompoundAssignNode>(std::move(targetName), std::move(op)));
                    } else if (current.type == TokenType::LPAREN) {
                        std::unique_ptr<ASTNode> methodCall;

                        if (keyword == "serial") {
                            methodCall = parseSerialFunctionsCall(methodName);
                        } else {
                            methodCall = parseFunctionCall(methodName);
                        }
                        
                        body.push_back(std::make_unique<MethodCallNode>(keyword, std::move(methodCall), current.line, current.column, this->source));
                    } else {
                        body.push_back(std::make_unique<MemberAccessNode>(std::move(keyword), std::move(methodName)));
                    }
                } else if (current.type == TokenType::LPAREN) {
                    if (keywordsList.count(keyword)) {
                        body.push_back(parseBuiltInFunctionCall(keyword));
                    } else {
                        body.push_back(parseFunctionCall(keyword));
                    }
                }
            }
        } else {
            advance();
        }
    }

    return body;
}

std::unique_ptr<ASTNode> Parser::parseUseStatement() {
    advance();

    std::string libName = current.value;

    advance();

    if (stdLibs.contains(libName)) {
        includedStdLibs.insert(libName);
    } else if (arduinoLibraries.contains(libName)) {
        includedLibraries.insert(libName);
    } else {
        userIncludedFiles.insert(libName);
    }

    return std::make_unique<UseNode>(libName, current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseFunctionCall(const std::string& funcName) {
    consume(TokenType::LPAREN, "Expected '(' after " + funcName);

    std::vector<std::unique_ptr<ExpressionNode>> args;

    while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
        if (current.type == TokenType::COMMA) {
            advance();

            if (current.type == TokenType::RPAREN) {
                ErrorHandler::report("Trailing comma found in function call arguments", current.value, current.line, current.column, this->source);
            }
        }

        if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD || current.type == TokenType::STRING || current.type == TokenType::CHARACTER || current.type == TokenType::BOOLEAN  || current.type == TokenType::LPAREN || current.type == TokenType::PLUS || current.type == TokenType::MINUS) {            
            args.push_back(parseExpression());
        } else {
            ErrorHandler::report("Unexpected token inside function call:", current.value, current.line, current.column, this->source);

            advance();

            continue;
        }
    }

    consume(TokenType::RPAREN, "Expected ')' after arguments in " + funcName);

    return std::make_unique<FunctionCallNode>(funcName, std::move(args), true, current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseBuiltInFunctionCall(const std::string& funcName) {
    consume(TokenType::LPAREN, "Expected '(' after " + funcName);

    std::vector<std::unique_ptr<ExpressionNode>> args;

    while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
        if (current.type == TokenType::COMMA) {
            advance();

            if (current.type == TokenType::RPAREN) {
                ErrorHandler::report("Trailing comma found in function call arguments", current.value, current.line, current.column, this->source);
            }
        }

        if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD || current.type == TokenType::STRING || current.type == TokenType::CHARACTER || current.type == TokenType::BOOLEAN  || current.type == TokenType::LPAREN || current.type == TokenType::PLUS || current.type == TokenType::MINUS) {            
            args.push_back(parseExpression());
        } else {
            ErrorHandler::report("Unexpected token inside function call:", current.value, current.line, current.column, this->source);

            advance();

            continue;
        }
    }

    consume(TokenType::RPAREN, "Expected ')' after arguments in " + funcName);

    return std::make_unique<BuiltInFunctionCallNode>(funcName, std::move(args), current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseSerialFunctionsCall(const std::string& funcName) {
    consume(TokenType::LPAREN, "Expected '(' after " + funcName);

    std::vector<std::unique_ptr<ExpressionNode>> args;

    while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
        if (current.type == TokenType::COMMA) {
            advance();

            if (current.type == TokenType::RPAREN) {
                ErrorHandler::report("Trailing comma found in function call arguments", current.value, current.line, current.column, this->source);
            }
        }

        if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD || current.type == TokenType::STRING || current.type == TokenType::CHARACTER || current.type == TokenType::BOOLEAN  || current.type == TokenType::LPAREN || current.type == TokenType::PLUS || current.type == TokenType::MINUS) {            
            args.push_back(parseExpression());
        } else {
            ErrorHandler::report("Unexpected token inside function call:", current.value, current.line, current.column, this->source);

            advance();
            continue;
        }
    }
    
    consume(TokenType::RPAREN, "Expected ')' after arguments in " + funcName);
    
    return std::make_unique<SerialFunctionsCallNode>(funcName, std::move(args), current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseAssignment(const std::string& varName) {
    advance();

    if (current.type == TokenType::LBRACKET) {
        if (!arraysNamesList.contains(varName)) {
            arraysNamesList.insert(varName);
        }

        auto listNode = parseArrayLiteral(varName);

        if (parsedVariables.contains(varName)) {
            reassignedVariables.insert(varName);
        } else {
            parsedVariables.insert(varName);
        }

        if (current.type == TokenType::NEWLINE) {
            advance();
        }

        return listNode;
    }

    std::string raw = current.value;
    TokenType typeOfValue = current.type;

    bool isConstantVar = false;
    bool isAllUpercase = std::all_of(varName.begin(), varName.end(), [] (unsigned char c) { return std::isupper(c) || c == '_'; });

    auto value = parseExpression();

    auto getValueFromExpression = [](ExpressionNode* expression) -> std::string {
        if (!expression) {
            return "";
        }

        if (auto* it = dynamic_cast<LiteralNode*>(expression)) {
            return it->getToken().value;
        }

        if (auto* it = dynamic_cast<UserFuncNode*>(expression)) {
            const std::string& returnValue = it->getUserReturnType();

            return returnValue.empty() ? "auto" : returnValue;
        }

        if (auto* it = dynamic_cast<MethodCallNode*>(expression)) {
            return "auto";
        }

        return "";
    };

    if (!variablesValues.contains(varName)) {
        variablesValues[varName] = getValueFromExpression(value.get());
    }

    if (parsedVariables.contains(varName)) {
        reassignedVariables.insert(varName);
    } else {
        parsedVariables.insert(varName);
    }

    if (isAllUpercase) {
        isConstantVar = true;
    }

    if (current.type == TokenType::NEWLINE) {
        advance();
    }

    return std::make_unique<VarAssignNode>(varName, std::move(value), raw, typeOfValue, isConstantVar, current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseArrayLiteral(const std::string& name) {
    advance();

    bool isConstant = false;

    if (std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isupper(c) || c == '_'; })) {
        isConstant = true;
    }

    while (current.type == TokenType::NEWLINE || current.type == TokenType::INDENT || current.type == TokenType::DEDENT) {
        advance();
    }

    std::vector<std::unique_ptr<ExpressionNode>> members;

    while (current.type != TokenType::RBRACKET) {
        auto element = parseExpression();

        members.push_back(std::move(element));

        while (current.type == TokenType::NEWLINE || current.type == TokenType::INDENT || current.type == TokenType::DEDENT) {
            advance();
        }

        if (current.type == TokenType::COMMA) {
            advance();

            while (current.type == TokenType::NEWLINE || current.type == TokenType::INDENT || current.type == TokenType::DEDENT) {
                advance();
            }
        } else {
            break;
        }
    }

    consume(TokenType::RBRACKET, "Expected ']' to close list literal");

    return std::make_unique<ArrayNode>(name, std::move(members), isConstant, current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseArrayAssignment(const std::string& name) {
    advance();

    if (!arraysNamesList.contains(name)) {
        ErrorHandler::report("Undefined array name", name, current.line, current.column, this->source);
    }

    auto indexExpression = parseExpression();

    consume(TokenType::RBRACKET, "Expected ']' after array index");
    consume(TokenType::EQUAL, "Expected '=' after array index for assignment");

    auto valueExpression = parseExpression();

    if (current.type == TokenType::NEWLINE) {
        advance();
    }

    return std::make_unique<ArrayAssignNode>(name, std::move(indexExpression), std::move(valueExpression));
}

std::unique_ptr<ASTNode> Parser::parseKeywordFunctionCall(const std::string& keyword) {
    advance();
    consume(TokenType::LPAREN, "Expected '(' after '" + keyword + "'");

    std::vector<std::unique_ptr<ExpressionNode>> args;
    
    while (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::STRING || current.type == TokenType::KEYWORD) {
        args.push_back(std::make_unique<LiteralNode>(current));
        advance();

        if (current.type == TokenType::COMMA) {
            advance();
        }
    }

    consume(TokenType::RPAREN, "Expected ')' after arguments in '" + keyword + "'");

    return std::make_unique<FunctionCallNode>(keyword, std::move(args), true, current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseIfStatement() {
    advance();
    
    auto condition = parseExpression();

    consume(TokenType::COLON, "Expected ':' after if condition");

    match(TokenType::NEWLINE);
    consume(TokenType::INDENT, "Expected indentation after 'if'");

    auto thenBody = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent after 'if' body");

    while (current.type == TokenType::NEWLINE) {
        advance();
    }

    auto ifNode = std::make_unique<IfNode>(std::move(condition), std::move(thenBody));

    ifNode->setElseBody(parseElseChain());

    return ifNode;
}

std::vector<std::unique_ptr<ASTNode>> Parser::parseElseChain() {
    std::vector<std::unique_ptr<ASTNode>> result;

    if (current.type != TokenType::KEYWORD) {
        return result;
    }

    if (current.value == "elif") {
        advance();
        
        auto condition = parseExpression();

        consume(TokenType::COLON, "Expected ':' after elif condition");

        match(TokenType::NEWLINE);
        consume(TokenType::INDENT, "Expected indentation after elif");

        auto body = parseBlock();

        consume(TokenType::DEDENT, "Expected dedent after elif body");

        while (current.type == TokenType::NEWLINE) {
            advance();
        }

        auto elifNode = std::make_unique<IfNode>(std::move(condition), std::move(body));

        elifNode->setElseBody(parseElseChain());

        result.push_back(std::move(elifNode));

    } else if (current.value == "else") {
        advance();

        consume(TokenType::COLON, "Expected ':' after else");

        match(TokenType::NEWLINE);
        consume(TokenType::INDENT, "Expected indentation after else");

        auto body = parseBlock();

        consume(TokenType::DEDENT, "Expected dedent after else body");
        
        for (auto& node : body) {
            result.push_back(std::move(node));
        }
    }

    return result;
}

std::unique_ptr<ASTNode> Parser::parseControlTransferStatements(const std::string& statement) {
    advance();

    return std::make_unique<ControlTransferStatementsNode>(statement);
}

std::unique_ptr<ASTNode> Parser::parseUserFuncDefinition() {
    advance();

    const Token functionToken = current;

    std::string funcName = functionToken.value;

    advance();
    consume(TokenType::LPAREN, "Expected '(' after function name");

    std::vector<std::string> params;

    while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
        if (current.type == TokenType::COMMA) {
            advance();

            continue;
        }

        params.push_back(current.value);

        advance();
    }

    consume(TokenType::RPAREN, "Expected ')' after parameters");

    std::string returnType = "any";

    if (match(TokenType::ARROW)) {
        returnType = current.value;

        if (returnType != "int" && returnType != "str" && returnType != "char" && returnType != "float" && returnType != "bool" && returnType != "any" && returnType != "void") {
            ErrorHandler::report("Invalid return type for function: " + funcName, current.value, functionToken.line, functionToken.column, this->source);
        }

        advance();
    }

    consume(TokenType::COLON, "Expected ':' after function signature");

    match(TokenType::NEWLINE);

    currentParsingUserFunc = funcName;
    currentFuncParamNames = params;

    userDefinedFunctionsParamsNumber[funcName] = params.size();
    userFuncOutputParams[funcName] = std::vector<bool>(params.size(), false);
    userFuncInputParams[funcName] = std::vector<bool>(params.size(), false);

    for (const auto& param : params) {
        funcParams.insert(param);
    }

    consume(TokenType::INDENT, "Expected indentation after function");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of function body");

    currentParsingUserFunc = "";

    currentFuncParamNames.clear();
    funcParams.clear();

    if (funcName == "loop" || funcName == "start") {
        if (returnType != "void" && returnType != "any") {
            ErrorHandler::report("Function '" + funcName + "' cannot have a return type", current.value, functionToken.line, functionToken.column, this->source);
        }

        return std::make_unique<FunctionNode>(funcName, std::move(body), functionToken.line, functionToken.column, this->source);
    } else {
        userDefinedFunctionsNames.insert(funcName);
        userDefinedFunctionsReturnType[funcName] = mapReturnTypeToString(returnType, funcName, functionToken.line, functionToken.column, this->source);

        return std::make_unique<UserFuncNode>(funcName, std::move(params), std::move(returnType), std::move(body), functionToken.line, functionToken.column, this->source);
    }
}

std::unique_ptr<ASTNode> Parser::parseReturnStatement() {
    advance();

    if (current.type == TokenType::NEWLINE || current.type == TokenType::DEDENT || current.type == TokenType::EndOfFile || current.value.empty()) {
        return std::make_unique<ReturnNode>(nullptr);
    }

    auto value = parseExpression();

    return std::make_unique<ReturnNode>(std::move(value));
}

std::unique_ptr<ASTNode> Parser::parseEveryStatement() {
    advance();

    if (current.type != TokenType::INTEGER && current.type != TokenType::FLOAT && current.type != TokenType::IDENTIFIER) {
        ErrorHandler::report("Expected a number or identifier for interval", current.value, current.line, current.column, this->source);
    }

    std::string interval;

    while (current.type != TokenType::COLON && current.type != TokenType::NEWLINE && current.type != TokenType::EndOfFile) {
        interval += current.value;

        advance();
    }

    if (interval.empty()) {
        ErrorHandler::report("Missing interval after 'every'", current.value, current.line, current.column, this->source);
    }

    consume(TokenType::COLON, "Expected ':' after every interval");
    match(TokenType::NEWLINE);
    
    consume(TokenType::INDENT, "Expected indentation after every");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of every block");

    return std::make_unique<EveryNode>(interval, std::move(body), current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseWhileStatement() {
    advance();
    
    auto condition = parseExpression();

    consume(TokenType::COLON, "Expected ':' after while condition");
    match(TokenType::NEWLINE);

    consume(TokenType::INDENT, "Expected indentation after while");

    auto body = parseBlock();
    consume(TokenType::DEDENT, "Expected dedent at end of while block");

    return std::make_unique<WhileNode>(std::move(condition), std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseForStatement() {
    advance();

    if (current.type == TokenType::IDENTIFIER && peek().type == TokenType::KEYWORD && peek().value == "in") {
        std::string varName = current.value;

        advance();

        if (current.value != "in") {
            ErrorHandler::report("Expected 'in' keyword", current.value, current.line, current.column, this->source);
        }

        advance();

        if (current.value != "range") {
            ErrorHandler::report("Expected 'range' after 'in'", current.value, current.line, current.column, this->source);
        }

        advance();

        consume(TokenType::LPAREN, "Expected '(' after 'range'");

        auto startExpression = parseExpression();
        std::unique_ptr<ExpressionNode> stopExpression;
        std::unique_ptr<ExpressionNode> stepExpression;

        if (current.type == TokenType::COMMA) {
            advance();

            stopExpression = parseExpression();
        } else {
            stopExpression = std::move(startExpression);
            startExpression = std::make_unique<LiteralNode>(Token(TokenType::INTEGER, "0", current.line));
        }

        if (current.type == TokenType::COMMA) {
            advance();

            stepExpression = parseExpression();
        } else {
            stepExpression = std::make_unique<LiteralNode>(Token(TokenType::INTEGER, "1", current.line));
        }

        consume(TokenType::RPAREN, "Expected ')' after range arguments");
        consume(TokenType::COLON, "Expected ':' after for-range");

        match(TokenType::NEWLINE);
        consume(TokenType::INDENT, "Expected indentation after for");

        auto body = parseBlock();

        consume(TokenType::DEDENT, "Expected dedent at end of for block");

        return std::make_unique<ForRangeNode>(varName, std::move(startExpression), std::move(stopExpression), std::move(stepExpression), std::move(body), current.line, current.column, this->source);
    }

    auto condition = parseExpression();

    consume(TokenType::COLON, "Expected ':' after while condition");
    match(TokenType::NEWLINE);

    consume(TokenType::INDENT, "Expected indentation after while");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of while block");

    return std::make_unique<ForNode>(std::move(condition), std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseRepeatStatement() {
    advance();

    std::string count = current.value;

    advance();

    consume(TokenType::COLON, "Expected ':' after repeat count");
    match(TokenType::NEWLINE);

    consume(TokenType::INDENT, "Expected indentation after repeat");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of repeat block");

    return std::make_unique<RepeatNode>(count, std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseTypeConversionCall(const std::string& funcName) {
    consume(TokenType::LPAREN, "Expected '(' after " + funcName);

    std::vector<std::unique_ptr<ExpressionNode>> args;
    
    while (current.type != TokenType::RPAREN && current.type != TokenType::EndOfFile) {
        if (current.type == TokenType::COMMA) {
            advance();
            
            if (current.type == TokenType::RPAREN) {
                ErrorHandler::report("Trailing comma found in function call arguments", current.value, current.line, current.column, this->source);
            }
        }

        if (current.type == TokenType::INTEGER || current.type == TokenType::FLOAT || current.type == TokenType::IDENTIFIER || current.type == TokenType::KEYWORD || current.type == TokenType::STRING || current.type == TokenType::CHARACTER || current.type == TokenType::BOOLEAN  || current.type == TokenType::LPAREN || current.type == TokenType::PLUS || current.type == TokenType::MINUS) {            
            args.push_back(parseExpression());
        } else {
            ErrorHandler::report("Unexpected token inside function call:", current.value, current.line, current.column, this->source);

            advance();

            continue;
        }
    }
    
    consume(TokenType::RPAREN, "Expected ')' after arguments in " + funcName);

    return std::make_unique<TypeConversionCallNode>(funcName, std::move(args), current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseOnPressStatement() {
    advance();

    std::string pin = current.value;

    advance();

    consume(TokenType::COLON, "Expected ':' after 'on_press' signature");

    match(TokenType::NEWLINE);
    consume(TokenType::INDENT, "Expected indentation after 'on_press'");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of 'on_press' block");

    return std::make_unique<OnPressNode>(std::move(pin), std::move(body));
}

std::unique_ptr<ASTNode> Parser::parseModule() {
    advance();

    std::string moduleName = current.value;

    userDefinedModulesNames.insert(moduleName);

    advance();
    consume(TokenType::COLON, "Expected ':' after 'module' signature");

    match(TokenType::NEWLINE);
    consume(TokenType::INDENT, "Expected indentation after 'module'");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of 'module' block");

    return std::make_unique<ModuleNode>(std::move(moduleName), std::move(body), current.line, current.column, this->source);
}

std::unique_ptr<ASTNode> Parser::parseClass() {
    advance();

    std::string className = current.value;

    userDefinedClassesNames.insert(className);

    advance();

    std::string baseClassName = "";

    if (match(TokenType::LPAREN)) {
        baseClassName = current.value;

        advance();

        if (!userDefinedClassesNames.contains(baseClassName)) {
            ErrorHandler::report("Undefined base class name", baseClassName, current.line, current.column, this->source);
        }

        consume(TokenType::RPAREN, "Expected ')' after base class name");
    }

    consume(TokenType::COLON, "Expected ':' after 'class' signature");

    match(TokenType::NEWLINE);
    consume(TokenType::INDENT, "Expected indentation after 'class'");

    auto body = parseBlock();

    consume(TokenType::DEDENT, "Expected dedent at end of 'class' block");

    return std::make_unique<ClassNode>(std::move(className), std::move(body), std::move(baseClassName), current.line, current.column, this->source);
}

std::vector<std::unique_ptr<ASTNode>> Parser::parse() {
    std::vector<std::unique_ptr<ASTNode>> program;

    while (current.type != TokenType::EndOfFile) {
        size_t start_position = position;
        
        if (match(TokenType::NEWLINE)) {
            continue;
        }

        if (current.type == TokenType::IDENTIFIER) {
            std::string name = current.value;

            advance();

            if (current.type == TokenType::EQUAL) {
                program.push_back(parseAssignment(name));
            } else if (current.type == TokenType::LPAREN) {
                program.push_back(parseFunctionCall(name));
            }
        }

        if (current.type == TokenType::KEYWORD) {
            std::string keyword = current.value;

            if (keyword == "use") {
                program.push_back(parseUseStatement());
            } else if (keyword == "class") {
                program.push_back(parseClass());
            } else if (keyword == "module") {
                program.push_back(parseModule());
            } else if (keyword == "if") {
                program.push_back(parseIfStatement());
            } else if (keyword == "fn") {
                program.push_back(parseUserFuncDefinition());
            } else if (keyword == "every") {
                program.push_back(parseEveryStatement());
            } else if (keyword == "while") {
                program.push_back(parseWhileStatement());
            } else if (keyword == "for") {
                program.push_back(parseForStatement());
            } else if (keyword == "repeat") {
                program.push_back(parseRepeatStatement());
            } else if (keyword == "on_press") {
                program.push_back(parseOnPressStatement());
            } else if (keyword == "break" || keyword == "continue") {
                program.push_back(parseControlTransferStatements(keyword));
            } else if (keyword == "int" || keyword == "str" || keyword == "float") {
                program.push_back(parseTypeConversionCall(keyword));
            } else if (keyword == "pass") {
                advance();
            } else if (keywordsList.count(keyword)) {
                program.push_back(parseKeywordFunctionCall(keyword));
            }
        }

        if (position == start_position) {
            std::string badToken = current.value;

            advance();

            ErrorHandler::report("Unexpected token in expression", badToken, current.line, current.column, this->source);
        }
    }

    return program;
}