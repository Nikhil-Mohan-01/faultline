// Day 1. Create a Shell and hand it std::cin and std::cout.
// Show a prompt only when someone is typing, so piped output stays clean.

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

import <iostream>;
import shell;

static bool isTyped() {
#ifdef _WIN32
    return _isatty(0);  // 0 is standard input
#else
    return isatty(0);
#endif
}

int main() {
    Shell shell;
    shell.run(std::cin, std::cout, isTyped() ? "> " : "");
}
