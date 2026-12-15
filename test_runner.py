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

import re
import time
import platform
import argparse
import subprocess
from pathlib import Path

RED = '\033[31m'
GREEN = '\033[32m'
CYAN = '\033[36m'
YELLOW = '\033[33m'
RESET = '\033[0m'

BUILD_PATH = "cmake"
OS = platform.system()
COMPILER = Path(__file__).parent / BUILD_PATH / ("mello.exe" if OS == "Windows" else "mello")

FILE_EXTENSION = ".mello"
TESTS_DIR = Path(__file__).parent / "tests"

FLASH_PATTERN = re.compile(r"Sketch uses (\d+) bytes \(([\d.]+%)\)")
RAM_PATTERN = re.compile(r"Global variables use (\d+) bytes \(([\d.]+%)\)")

def parseMemoryUsage(output: str) -> tuple[str, str]:
    flashInfo = "N/A"
    RAMInfo = "N/A"

    flashMatch = FLASH_PATTERN.search(output)
    RAMMatch = RAM_PATTERN.search(output)

    flashInfo = f"{flashMatch.group(1)} Bytes ({flashMatch.group(2)})" if flashMatch else "N/A"
    RAMInfo = f"{RAMMatch.group(1)} Bytes ({RAMMatch.group(2)})" if RAMMatch else "N/A"

    return flashInfo, RAMInfo

def runFile(filePath: Path, board: str) -> dict:
    stats = {
        "file": filePath.name,
        "status": "FAILED",
        "time_ms": 0.0,
        "flash": "N/A",
        "ram": "N/A"
    }

    if not filePath.exists():
        print(f"Error: File '{filePath}' does not exist.")

        return stats

    if filePath.suffix != FILE_EXTENSION:
        print(f"Error: File '{filePath}' is not a valid Mello source file.")

        return stats

    try:
        startTime = time.perf_counter()

        result = subprocess.run(f'"{COMPILER}" "{filePath}" --{board}', cwd=COMPILER.parent, capture_output=True, text=True, shell=True)

        endTime = time.perf_counter()

        stats["time_ms"] = (endTime - startTime) * 1000

        fullOutput = (result.stdout or "") + '\n' + (result.stderr or "")

        flash, ram = parseMemoryUsage(fullOutput)

        stats["flash"] = flash
        stats["ram"] = ram

        if result.returncode == 0:
            stats["status"] = "PASS"

            print(f"  {CYAN}Time:{RESET} {stats['time_ms']:.2f} ms | {CYAN}Flash:{RESET} {flash} | {CYAN}RAM:{RESET} {ram}")
        else:
            print(f"{RED}Errors:{RESET}\n{result.stderr}")

    except Exception as error:
        print(f"{RED}An error occurred while running the compiler: {error}{RESET}")

    return stats

def main(board: str) -> None:
    if not TESTS_DIR.exists():
        print(f"[{RED}!{RESET}] {RED}Error{RESET}: Tests directory '{TESTS_DIR}' does not exist.")

        return

    results = []

    for filePath in TESTS_DIR.glob(f"*{FILE_EXTENSION}"):
        print(f"{GREEN}Running test: {filePath.name}{RESET}")

        stats = runFile(filePath, board)
        results.append(stats)

    print(f"\n{'=' * 100}")
    print(f"{'Test File':<35} | {'Status':<8} | {'Time (ms)':<12} | {'Flash':<15} | {'RAM':<15}")
    print('-' * 95)

    for r in results:
        color = GREEN if r["status"] == "PASS" else RED

        print(f"{r['file']:<35} | {color}{r['status']:<8}{RESET} | {r['time_ms']:<12.2f} | {r['flash']:<15} | {r['ram']:<15}")

    print(f"{'=' * 100}")

    totalTests = len(results)
    passedTests = sum(1 for r in results if r["status"] == "PASS")
    failedTests = totalTests - passedTests
    totalTimeSec = sum(r["time_ms"] for r in results) / 1000.0

    summaryColor = GREEN if failedTests == 0 else RED

    print(
        f"{summaryColor}Summary:{RESET} Total: {totalTests} | "
        f"{GREEN}Passed: {passedTests}{RESET} | "
        f"{RED}Failed: {failedTests}{RESET} | "
        f"{CYAN}Total Time: {totalTimeSec:.2f} s{RESET}"
    )

if __name__ == "__main__":
    parser = argparse.ArgumentParser()

    parser.add_argument("board", nargs="?", default="uno", choices=["uno", "nano", "esp32"], help="Input board name (default: uno)")

    args = parser.parse_args()

    try:
        main(args.board)

    except KeyboardInterrupt:
        print(f"[{YELLOW}!{RESET}] Build interrupted by user.")