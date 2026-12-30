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

#include <print>
#include <cstdlib>
#include <exception>

int main(int argc, char* argv[]) {
    try {
        Compiler compiler;

        if (!compiler.run(argc, argv)) [[unlikely]] {
            return EXIT_FAILURE;
        }

        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::println(stderr, "Fatal internal compiler error: {}", error.what());

        return EXIT_FAILURE;
    } catch (...) {
        std::println(stderr, "Fatal unknown internal compiler error.");

        return EXIT_FAILURE;
    }
}