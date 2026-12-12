"""
 * Mello Programming Language
 *
 * Copyright (C) 2026 Mohammed Tamer Mohammed Ahmed El-Azab. All Rights Reserved.
 *
 * This source code is proprietary and confidential. Unauthorized copying, 
 * modification, distribution, or use of this file for any academic, 
 * commercial, or competitive purpose, via any medium, is strictly 
 * prohibited without the express written permission of the author.
"""

import os
import argparse
import platform
import subprocess

RED = '\033[31m'
GREEN = '\033[32m'
YELLOW = '\033[33m'
RESET = '\033[0m'

BUILD_PATH = "cmake"

def clearScreen() -> None:
    subprocess.run(["cls" if platform.system() == "Windows" else "clear"], shell=True)

def main(board: str) -> None:
    clearScreen()

    currentOS = platform.system()

    if currentOS == "Windows":
        VCVARS_PATH = r"C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Auxiliary/Build/vcvars64.bat"

        if not os.path.exists(VCVARS_PATH):
            print(f"[{RED}!{RESET}] {RED}Error{RESET}: Visual Studio vcvars64.bat not found at '{VCVARS_PATH}'. Please ensure Visual Studio is installed.")
            return

        if not os.path.exists(BUILD_PATH):
            print(f"[{RED}i{RESET}] {RED}Can't find build directory in '{BUILD_PATH}'.")
            print(f"[{RED}i{RESET}] {RED}Re-build the project in '{BUILD_PATH}'...")

            result = subprocess.run(f"cmake -B \"{BUILD_PATH}\" -S .", shell=True)

            if result.returncode != 0:
                print(f"[{RED}!{RESET}] {RED}Error{RESET}: CMake build failed with error code {result.returncode}.")

                if result.stdout:
                    print(f"    {GREEN}----->{RESET} {result.stdout}")

                if result.stderr:
                    print(f"    {RED}----->{RESET} {result.stderr}")

                return
            else:
                print(f"[{GREEN}!{RESET}] {GREEN}Success{RESET}: CMake build completed successfully.\n")

        print(f"[{GREEN}*{RESET}] {GREEN}Compiling Mello project...{RESET}")

        result = subprocess.run(f"\"{VCVARS_PATH}\" && cmake --build \"{BUILD_PATH}\" --parallel", shell=True, text=True, capture_output=True)

        if result.returncode != 0:
            print(f"[{RED}!{RESET}] {RED}Error{RESET}: CMake build failed with error code {result.returncode}.")

            if result.stdout:
                print(f"    {GREEN}----->{RESET} {result.stdout}")

            if result.stderr:
                print(f"    {RED}----->{RESET} {result.stderr}")

            return
        else:
            print(f"[{GREEN}!{RESET}] {GREEN}Success{RESET}: CMake build completed successfully.\n")

        subprocess.run(f"py test_runner.py {board}", shell=True)
    elif currentOS in ["Linux", "Darwin"]:
        if not os.path.exists(BUILD_PATH):
            print(f"[{RED}i{RESET}] {RED}Can't find build directory in '{BUILD_PATH}'.")
            print(f"[{RED}i{RESET}] {RED}Re-build the project in '{BUILD_PATH}'...")

            result = subprocess.run(f"cmake -B \"{BUILD_PATH}\" -S .", shell=True)

            if result.returncode != 0:
                print(f"[{RED}!{RESET}] {RED}Error{RESET}: CMake build failed with error code {result.returncode}.")

                if result.stdout:
                    print(f"    {GREEN}----->{RESET} {result.stdout}")

                if result.stderr:
                    print(f"    {RED}----->{RESET} {result.stderr}")

                return
            else:
                print(f"[{GREEN}!{RESET}] {GREEN}Success{RESET}: CMake build completed successfully.\n")

        print(f"[{GREEN}*{RESET}] {GREEN}Compiling Mello project...{RESET}")

        result = subprocess.run(f"cmake --build \"{BUILD_PATH}\" --parallel", shell=True, text=True, capture_output=True)

        if result.returncode != 0:
            print(f"[{RED}!{RESET}] {RED}Error{RESET}: CMake build failed with error code {result.returncode}.")

            if result.stdout:
                print(f"    {GREEN}----->{RESET} {result.stdout}")

            if result.stderr:
                print(f"    {RED}----->{RESET} {result.stderr}")

            return
        else:
            print(f"[{GREEN}!{RESET}] {GREEN}Success{RESET}: CMake build completed successfully.")

        subprocess.run(f"python3 test_runner.py {board}", shell=True)
    else:
        print(f"[{RED}!{RESET}] {RED}Error{RESET}: Unsupported operating system: {currentOS}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()

    parser.add_argument("board", nargs="?", default="uno", choices=["uno", "nano", "esp32"], help="Input board name (default: uno)")

    args = parser.parse_args()

    try:
        main(args.board)

    except KeyboardInterrupt:
        print(f"[{YELLOW}!{RESET}] Build interrupted by user.")