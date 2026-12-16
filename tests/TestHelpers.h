#pragma once

#include <iostream>
#include <string>

namespace TestHelpers
{
    inline int passed = 0;
    inline int failed = 0;

    inline void reset()
    {
        passed = 0;
        failed = 0;
    }

    inline void section(const std::string& title)
    {
        std::cout << "\n=== " << title << " ===\n";
    }

    inline void check(bool condition, const std::string& name)
    {
        if (condition) {
            passed++;
            std::cout << "  [PASS] " << name << "\n";
        }
        else {
            failed++;
            std::cout << "  [FAIL] " << name << "\n";
        }
    }

    inline void notWritten()
    {
        std::cout << "  Tests not written yet.\n";
    }

    inline void summary()
    {
        std::cout << "\nResult: " << passed << " passed, " << failed << " failed\n";
    }
}