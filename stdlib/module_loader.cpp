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

#include "module_loader.hpp"

#include "ast.hpp"
#include "utils.hpp"
#include "lexer.hpp"
#include "token.hpp"
#include "parser.hpp"
#include "error_handler.hpp"

#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#elif __APPLE__
#include <mach-o/dyld.h>
#include <limits.h>
#endif

std::filesystem::path ModuleLoader::getBaseDirectory() {
    std::filesystem::path executableDirectory;
    std::error_code errorCode;

#ifdef _WIN32
    char buffer[MAX_PATH];

    if (GetModuleFileNameA(NULL, buffer, MAX_PATH) > 0) {
        executableDirectory = std::filesystem::path(buffer).parent_path();
    }

#elif __APPLE__
    char buffer[PATH_MAX];

    uint32_t size = sizeof(buffer);

    if (_NSGetExecutablePath(buffer, &size) == 0) {
        executableDirectory = std::filesystem::weakly_canonical(buffer, errorCode).parent_path();
    }

#else
    executableDirectory = std::filesystem::weakly_canonical("/proc/self/exe", errorCode).parent_path();

#endif

    if (std::filesystem::exists(executableDirectory / "stdlib", errorCode)) {
        return executableDirectory;
    }

    if (std::filesystem::exists(executableDirectory / "../stdlib", errorCode)) {
        return std::filesystem::weakly_canonical(executableDirectory / "..", errorCode);
    }

    return executableDirectory;
}

std::filesystem::path ModuleLoader::searchForFile(const std::filesystem::path& directory, const std::string& fileName) {
    try {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
            if (entry.is_regular_file() && entry.path().filename() == fileName) {
                return entry.path();
            }
        }
    } catch (const std::filesystem::filesystem_error& error) {
        ErrorHandler::report("Error while searching for the file:", error.what(), 0, 0, "", true);
    }

    ErrorHandler::report("Can't find the file:", fileName, 0, 0, "", true);

    return {};
}

std::vector<std::unique_ptr<ASTNode>> ModuleLoader::load() {
    if (std::find(loadedModules.begin(), loadedModules.end(), moduleName) != loadedModules.end()) {
        return {};
    }

    std::filesystem::path path;
    std::filesystem::path baseDirectory = getBaseDirectory();

    if (stdLibs.contains(moduleName)) {
        if (stdProtocol.contains(moduleName)) {
            path = baseDirectory / "stdlib" / "protocols" / moduleName / (moduleName + ".mello");
        } else {
            path = baseDirectory / "stdlib" / moduleName / (moduleName + ".mello");
        }
    } else if (libs.contains(moduleName)) {
        path = baseDirectory / "libs" / (moduleName + ".mello");
    } else {
        path = searchForFile(sourceDir, moduleName + ".mello");
    }

    std::ifstream moduleFile(path);

    if (!moduleFile.is_open()) {
        ErrorHandler::report("Can't open '" + moduleName + "' standard library file", "", 0, 0, "");

        return {};
    }

    loadedModules.push_back(moduleName);

    std::stringstream buffer;

    buffer << moduleFile.rdbuf();

    std::string sourceCode = buffer.str();

    Lexer lexer(sourceCode);
    std::vector<Token> tokens = lexer.tokenize();

    if (ErrorHandler::hasErrors()) {
        ErrorHandler::showErrors();

        return {};
    }
    
    std::vector<std::unique_ptr<ASTNode>> program;

    try {
        Parser parser(tokens, sourceCode);

        program = parser.parse();

        if (ErrorHandler::hasErrors()) {
            ErrorHandler::showErrors();

            return {};
        }
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << "\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
    }

    std::set<std::string> dependencies;

    for (const auto& node : program) {
        auto* useNode = dynamic_cast<UseNode*>(node.get());

        if (!useNode) {
            continue;
        }

        const std::string dependencyName = useNode->getLibraryName();

        if (dependencyName == moduleName || arduinoLibraries.contains(dependencyName)) {
            continue;
        }

        dependencies.insert(dependencyName);
    }

    std::vector<std::unique_ptr<ASTNode>> result;

    for (const auto& dependency : dependencies) {
        ModuleLoader dependencyLoader(dependency, sourceDir);

        auto dependencyNodes = dependencyLoader.load();

        for (auto& node : dependencyNodes) {
            result.push_back(std::move(node));
        }
    }

    userDefinedModulesNames.insert(moduleName);

    result.push_back(std::make_unique<ModuleNode>(moduleName, std::move(program), 0, 0, ""));

    return result;
}