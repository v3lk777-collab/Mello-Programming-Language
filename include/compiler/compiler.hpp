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

#include <string>
#include <filesystem>
#include <unordered_set>

inline std::string melloSourceFileName;

class Compiler {
private:
    std::string boardType = "uno";
    std::filesystem::path sketchDirectory;

    const std::unordered_set<std::string> SUPPORTED_BOARDS = {
        "uno", "nano", "esp32", "esp32c3"
    };

private:
    void printSketchFileCode(std::filesystem::path inoFilePath);

private:
    std::string getComputerCoreNumber();
    std::filesystem::path getTempsketchDirectory();

    bool runCommand(const std::string& command, const std::string& successMessage, const std::string& failMessage);

private:
    std::string findArduinoBoard();

private:
    bool installLibraries();
    bool compileCode();
    bool uploadCode();
    bool runCompiler(int argc, char* argv[]);

public:
    Compiler() = default;

public:
    static std::filesystem::path getBaseDirectory();

public:
    [[nodiscard]] bool run(int argc, char* argv[]);
};