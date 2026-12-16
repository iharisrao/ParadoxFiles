#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include "TestHelpers.h"
#include "Tests.h"
#include "core/DataLoader.h"

namespace
{
    std::string testFolder()
    {
        std::error_code error;
        std::filesystem::path folder = std::filesystem::temp_directory_path(error);
        if (error) {
            folder = std::filesystem::current_path(error);
        }
        folder /= "paradox_loader_test";
        std::filesystem::create_directories(folder, error);
        return folder.string();
    }

    std::string writeFile(const std::string& folder, const std::string& name, const std::string& text)
    {
        std::string path = (std::filesystem::path(folder) / name).string();
        std::ofstream file(path, std::ios::binary);
        file << text;
        return path;
    }

    bool hasError(const LoadReport& report, const std::string& text)
    {
        return report.errors.find(text) != std::string::npos;
    }
}

void runDataLoaderTests()
{
    TestHelpers::section("DataLoader (text files)");
}