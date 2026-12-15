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

#include "error_handler.hpp"

#include <set>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <unordered_map>

inline std::string currentScopeName = "";
inline std::string currentClassSelfName = "";

inline std::set<std::string> inputPins;
inline std::set<std::string> outputPins;
inline std::set<std::string> inputPullUpPins;

inline std::set<std::string> floatVariables;
inline std::set<std::string> stringVariables;
inline std::set<std::string> integerVariables;

inline std::unordered_map<std::string, std::string> variablesValues;

inline std::set<std::string> nonConstantVariables;

inline std::set<std::string> includedStdLibs;
inline std::set<std::string> userIncludedFiles;
inline std::set<std::string> includedLibraries;
inline std::set<std::string> installedLibraries;

inline std::set<std::string> parsedVariables;
inline std::set<std::string> declaredVariables;
inline std::set<std::string> reassignedVariables;

inline std::set<std::string> arraysNamesList;

inline std::set<std::string> funcParams;
inline std::set<std::string> userDefinedFunctionsNames;
inline std::unordered_map<std::string, int> userDefinedFunctionsParamsNumber;
inline std::unordered_map<std::string, std::string> userDefinedFunctionsReturnType;

inline std::vector<std::string> currentFunctionParams;

inline std::string currentParsingUserFunc = "";
inline std::vector<std::string> currentFuncParamNames;

inline std::unordered_map<std::string, std::vector<bool>> userFuncInputParams;
inline std::unordered_map<std::string, std::vector<bool>> userFuncOutputParams;

inline std::set<std::string> userDefinedModulesNames;
inline std::set<std::string> userDefinedClassesNames;

inline std::unordered_map<std::string, std::unordered_set<std::string>> classOutputMembers;
inline std::unordered_map<std::string, std::unordered_set<std::string>> classInputMembers;
inline std::unordered_map<std::string, std::unordered_set<std::string>> classInputPullUpMembers;

inline std::unordered_map<std::string, size_t> classConstructorParamsCount;

inline const std::unordered_map<std::string, size_t> builtInFunctions = {
    {"write", 2},
    {"read", 1},
    {"turn_on", 1},
    {"turn_off", 1},
    {"toggle", 1},
    {"wait", 1},
    {"wait_ms", 1},
    {"sleep", 1},
    {"scale", 5},
    {"save_memory", 2},
    {"read_memory", 1},
    {"pin_mode", 2},
    {"pulse_in", 3}
};

inline const std::unordered_set<std::string> arduinoLibraries = {
    "Servo", "WiFi"
};

const std::unordered_set<std::string> stdProtocol = {
    "i2c", "spi"
};

const std::unordered_set<std::string> stdLibs = {
    "math", "random", "i2c", "spi"
};

const std::unordered_set<std::string> libs = {
    "oled", "servo"
};

inline auto parseTime = [](std::string timeVal, int line, int column, const std::string& source) -> std::string {
    timeVal.erase(std::remove(timeVal.begin(), timeVal.end(), ' '), timeVal.end());
    timeVal.erase(std::remove(timeVal.begin(), timeVal.end(), '\"'), timeVal.end());

    if (timeVal.size() > 1) {
        std::string numPart = timeVal.substr(0, timeVal.size() - 1);

        try {
            long long num = std::stoll(numPart);

            switch(timeVal.back()) {
                case 's':
                    return std::to_string(num * 1000LL);

                case 'm':
                    return std::to_string(num * 60000LL);

                case 'h':
                    return std::to_string(num * 3600000LL);
            }
        } catch (const std::invalid_argument& error) {
            ErrorHandler::report("Expected a valid number in wait(), but got:", numPart, line, column, source);
        } catch (const std::out_of_range& error) {
            ErrorHandler::report("The time value '" + numPart + "' is too large!", "", line, column, source);
        } catch (...) {
            ErrorHandler::report("Unknown error while parsing time:", timeVal, line, column, source);

            return timeVal;
        }
    }

    return timeVal;
};

inline std::string mapReturnTypeToString(const std::string& returnType, const std::string& funcName, int currentLine, int currentColumn, const std::string& source) {
    if (returnType == "int") {
        return "int";
    } else if (returnType == "float") {
        return "float";
    } else if (returnType == "str") {
        return "String";
    } else if (returnType == "char") {
        return "char";
    } else if (returnType == "bool") {
        return "bool";
    } else if (returnType == "any" || returnType == "void") {
        return "auto";
    } else {
        ErrorHandler::report("Unknown return type for function '" + funcName + "':", returnType, currentLine, currentColumn, source);

        return "";
    }
}