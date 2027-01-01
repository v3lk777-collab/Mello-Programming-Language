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

#include "compiler.hpp"

#include "lexer.hpp"
#include "parser.hpp"

#include "module_loader.hpp"

#include "semantic_analyzer.hpp"

#include "visitor.hpp"

#include "avr_backend.hpp"
#include "xtensa_backend.hpp"
#include "riscv_backend.hpp"

#include <print>
#include <thread>
#include <vector>
#include <random>
#include <format>
#include <memory>
#include <string>
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#elif __APPLE__
#include <mach-o/dyld.h>
#include <limits.h>
#endif

std::filesystem::path Compiler::getBaseDirectory() {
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

const std::filesystem::path baseDirectory = Compiler::getBaseDirectory();

#ifdef _WIN32
const std::string ARDUINO_CLI_PATH = (baseDirectory / "bin" / "win32" / "arduino-cli.exe").string();
const std::string CLANG_FORMAT_PATH = (baseDirectory / "bin" / "win32" / "clang-format.exe").string();
#elif defined(__APPLE__)
const std::string ARDUINO_CLI_PATH = (baseDirectory / "bin" / "mac" / "arduino-cli").string();
const std::string CLANG_FORMAT_PATH = (baseDirectory / "bin" / "mac" / "clang-format").string();
#else
const std::string ARDUINO_CLI_PATH = (baseDirectory / "bin" / "linux" / "arduino-cli").string();
const std::string CLANG_FORMAT_PATH = (baseDirectory / "bin" / "linux" / "clang-format").string();
#endif

std::string Compiler::getComputerCoreNumber() {
    unsigned int coreCount = std::thread::hardware_concurrency();

    if (coreCount == 0) {
        coreCount = 4;
    }

    return std::to_string(coreCount);
}

std::filesystem::path Compiler::getTempsketchDirectory() {
    /*
    std::random_device rd;
    std::mt19937_64 generator(rd());
    std::uniform_int_distribution<uint64_t> distribution(0, 0xFFFFFFFFFFFFFFFF);

    uint64_t high_bits = distribution(generator);
    uint64_t low_bits = distribution(generator);

    low_bits = (low_bits & 0x3FFFFFFFFFFFFFFF) | 0x8000000000000000;

    high_bits = (high_bits & 0xFFFFFFFFFFFF0FFF) | 0x0000000000004000;

    auto uuid = std::format("{:08x}-{:04x}-{:04x}-{:04x}-{:012x}",
        (high_bits >> 32),
        ((high_bits >> 16) & 0xFFFF),
        (high_bits & 0xFFFF),
        (low_bits >> 48),
        (low_bits & 0xFFFFFFFFFFFF)
    );
    */

    return std::filesystem::temp_directory_path() / /* uuid */ "output";
}

bool Compiler::runCommand(const std::string& command, const std::string& successMessage, const std::string& failMessage) {
    int runStatue = std::system(command.c_str());

    if (runStatue == 0) {
        if (!successMessage.empty()) {
            std::println("{}", successMessage);
        }

        return true;
    } else {
        std::println("{}", failMessage);

        return false;
    }
}

bool Compiler::installLibraries() {
    if (includedLibraries.empty()) {
        return true; 
    }

    std::string command = ARDUINO_CLI_PATH + " lib list > \"" + (sketchDirectory / "libs.txt").string() + "\"";

    runCommand(command, "", "");

    std::unordered_set<std::string> installedLibraries;

    std::ifstream file(sketchDirectory / "libs.txt");
    std::string line;

    while (std::getline(file, line)) {
        installedLibraries.insert(line);
    }

    std::println("Checking and installing required libraries...");
    
    for (const auto& lib : includedLibraries) {
        if (installedLibraries.contains(lib)) {
            continue;
        }

        if (!lib.starts_with("avr") && lib != "EEPROM") {
            std::string installLibrariesCommand = ARDUINO_CLI_PATH + " lib install \"" + lib + "\"";

            if (!runCommand(installLibrariesCommand.c_str(), "", "")) {
                std::cerr << "Warning: Failed to install '" << lib << "'. It might be built-in or the name is incorrect." << "\n";
            }
        }
    }
    
    std::println("Finished checking libraries.");

    return true;
}

bool Compiler::compileCode() {
    std::println("Starting code compilation...");

    bool isEsp32 = (boardType == "esp32" || boardType.starts_with("esp32"));

    std::string fqbn = isEsp32 ? ("esp32:esp32:" + boardType) : ("arduino:avr:" + boardType);

    std::string compileCommand = ARDUINO_CLI_PATH + " compile --fqbn " + fqbn + " --build-property \"compiler.cpp.extra_flags=-std=gnu++14\"" + " --build-path \"" + sketchDirectory.string() + "/build_cache\"" + " --jobs " + getComputerCoreNumber() + " \"" + sketchDirectory.string() + "\"";

    return runCommand(compileCommand, "Compilation successful!", "Compilation failed!");
}

std::string Compiler::findArduinoBoard() {
    std::filesystem::path portsFilePath = std::filesystem::temp_directory_path() / "ports.txt";

    std::string listCommand = ARDUINO_CLI_PATH + " board list --format json > \"" + portsFilePath.string() + "\"";

    runCommand(listCommand.c_str(), "", "");

    std::ifstream portsFile(portsFilePath.string());
    std::string line;
    std::string detectedPort = "";

    if (portsFile.is_open()) {
        while (std::getline(portsFile, line)) {
            size_t addressPos = line.find("\"address\":");

            if (addressPos != std::string::npos) {
                size_t start = line.find("\"", addressPos + 10);

                if (start != std::string::npos) {
                    size_t end = line.find("\"", start + 1);

                    if (end != std::string::npos) {
                        detectedPort = line.substr(start + 1, end - start - 1);

                        break; 
                    }
                }
            }
        }

        portsFile.close();

        std::filesystem::remove(portsFilePath); 
    }

    if (detectedPort.empty()) [[unlikely]] {
        std::cerr << "No board detected! Please connect your board." << "\n";

        return "";
    }

    return detectedPort;
}

bool Compiler::uploadCode() {
    std::println("Searching for connected boards...");

    std::string detectedPort = findArduinoBoard();

    if (detectedPort.empty()) [[unlikely]] {
        return false;
    }

    std::println("Found Arduino on port: {}", detectedPort);
    std::println("Uploading code to the board...");

    bool isEsp32 = (boardType == "esp32" || boardType.starts_with("esp32"));

    std::string fqbn = isEsp32 ? ("esp32:esp32:" + boardType) : ("arduino:avr:" + boardType);

    std::string uploadCommand = ARDUINO_CLI_PATH + " upload -p " + detectedPort + " --fqbn " + fqbn + " --build-path \"" + sketchDirectory.string() + "/build_cache\"" + " \"" + sketchDirectory.string() + "\"";

    return runCommand(uploadCommand, "Upload successful!", "Upload failed! Check connection.");
}

void Compiler::printSketchFileCode(std::filesystem::path inoFilePath) {
    std::string sketchCode;

    std::ifstream sketchCodeFile(inoFilePath.string());

    constexpr char BORDER[] = "-------------------------------------------------------------------------------------";

    std::println("{}", BORDER);

    if (sketchCodeFile.is_open()) {
        while (getline(sketchCodeFile, sketchCode)) {
            std::println("| {:<82}|", sketchCode);
        }
    } else {
        std::cerr << "Warning: Cann't open the sketch code file\n";
    }

    std::println("{}", BORDER);

    sketchCodeFile.close();
}

bool Compiler::runCompiler(int argc, char* argv[]) {
    std::string filePath;

    if (argc > 1) {
        filePath = argv[1];
    }

    if (filePath.empty()) [[unlikely]] {
        std::println("Enter the Mello file path: ");

        std::cin >> filePath;
    }

    melloSourceFileName = std::filesystem::path(filePath).filename().string();

    std::ifstream file(filePath);

    if (!file.is_open()) [[unlikely]] {
        std::cerr << "Error: Could not open file " << filePath << "\n";

        return false;
    }

    std::string sourceCode((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    file.close();

    Lexer lexer(sourceCode);

    std::vector<Token> tokens = lexer.tokenize();

    if (ErrorHandler::hasErrors()) [[unlikely]] {
        ErrorHandler::showErrors();

        return false;
    }
    
    std::vector<std::unique_ptr<ASTNode>> program;

    std::vector<std::unique_ptr<ASTNode>> stdLibProgram;

    try {
        Parser parser(tokens, sourceCode);

        program = parser.parse();

        if (ErrorHandler::hasErrors()) [[unlikely]] {
            ErrorHandler::showErrors();

            return false;
        }

        std::string sourceDirectory = std::filesystem::path(filePath).parent_path().string();

        for (const auto& stdLib : includedStdLibs) {
            ModuleLoader moduleLoader(stdLib, sourceDirectory);

            auto moduleNodes = moduleLoader.load();

            for (auto& node : moduleNodes) {
                stdLibProgram.push_back(std::move(node));
            }
        }

        for (const auto& module : userIncludedFiles) {
            ModuleLoader moduleLoader(module, sourceDirectory);

            auto moduleNodes = moduleLoader.load();

            for (auto& node : moduleNodes) {
                stdLibProgram.push_back(std::move(node));
            }
        }

        SemanticAnalyzer analyzer;

        for (const auto& node : stdLibProgram) {
            analyzer.analyzeNode(node.get());
        }

        for (const auto& node : program) {
            analyzer.analyzeNode(node.get());
        }

        if (ErrorHandler::hasErrors()) [[unlikely]] {
            ErrorHandler::showErrors();

            return false;
        }
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << "\n";

        return false;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";

        return false;
    }

    sketchDirectory = getTempsketchDirectory();

    std::filesystem::create_directories(sketchDirectory);
    std::filesystem::path inoFilePath = sketchDirectory / (sketchDirectory.filename().string() + ".ino");

    std::ofstream outputFile(inoFilePath.string());

    if (!outputFile.is_open()) [[unlikely]] {
        std::cerr << "Error: Could not open output file." << "\n";

        return false;
    }

    bool isUpload = false;
    bool isCompileCode = true;
    bool printOutputCode = true;
    bool isShouldDeleteCache = false;
    bool isSaveSketchCodeDir = false;

    for (int i = 2; i < argc; ++i) {
        std::string_view argument = argv[i];

        if (!argument.starts_with("--")) {
            std::cerr << "Warning: There is no argument called '" << argument << "'\n";

            continue;
        }

        if (argument == "--upload") {
            isUpload = true;
        } else if (argument == "--no-output") {
            printOutputCode = false;
        } else if (argument == "--save-code") {
            isSaveSketchCodeDir = true;
        } else if (argument == "--no-compile") {
            isCompileCode = false;
        } else if (argument == "--delete-cache") {
            isShouldDeleteCache = true;
        } else {
            std::string board{argument.substr(2)};

            if (SUPPORTED_BOARDS.contains(board)) {
                boardType = std::move(board);
            } else [[unlikely]] {
                std::cerr << "Warning: There is no argument called '" << argument << "'\n";
            }
        }
    }

    std::unique_ptr<ASTVisitor> backend;

    if (boardType == "uno" || boardType == "nano") {
        backend = std::make_unique<AVRBackend>();
    } else if (boardType == "esp32") {
        backend = std::make_unique<XTENSABackend>();
    } else if (boardType == "esp32c3") {
        backend = std::make_unique<RISCVBackend>();
    } else [[unlikely]] {
        std::cerr << "Unsupported board type.\n";

        return false;
    }

    outputFile << backend->generate(stdLibProgram, program);

    if (ErrorHandler::hasErrors()) [[unlikely]] {
        ErrorHandler::showErrors();

        return false;
    }

    outputFile.close();

    if (!std::filesystem::exists(ARDUINO_CLI_PATH) && isCompileCode) [[unlikely]] {
        std::cerr << "Error: arduino-cli.exe not found at the specified path.\n";

        return false;
    }

    if (std::filesystem::exists(CLANG_FORMAT_PATH)) {
        std::string formatCommand = CLANG_FORMAT_PATH + " --style=Google -i \"" + inoFilePath.string() + "\"";

        runCommand(formatCommand.c_str(), "", "Warning: clang-format not found locally, skipping formatting.");
    } else [[unlikely]] {
        std::cerr << "Warning: clang-format not found locally, skipping formatting.\n";
    }

    // But wait, why are u reaing my code
    // yk, if u steal it, i will kill u
    // so btw, dont steal it (´▽`ʃ♡ƪ)

    if (printOutputCode) {
        printSketchFileCode(inoFilePath);
    }

    installLibraries();

    bool compiledSuccessfully = isCompileCode ? compileCode() : false;

    if (compiledSuccessfully && isUpload) {
        if (!uploadCode()) [[unlikely]] {
            return false;
        }
    }

    if (!isSaveSketchCodeDir) {
        for (const auto& entry : std::filesystem::directory_iterator(sketchDirectory)) {
            if (entry.path().filename() == "build_cache" && !isShouldDeleteCache) {
                continue;
            }

            std::filesystem::remove_all(entry.path());
        }
    } else {
        std::println("Transpiled Arduino C++ code saved inside: {}", sketchDirectory.string());
    }

    if (isShouldDeleteCache) {
        std::filesystem::remove_all(sketchDirectory);
    }

    return !isCompileCode || compiledSuccessfully;
}

[[nodiscard]] bool Compiler::run(int argc, char* argv[]) {
    return runCompiler(argc, argv);
}