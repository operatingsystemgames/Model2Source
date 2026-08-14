#include "MdlCompiler.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <map>

namespace Model2Source {

MdlCompileResult MdlCompiler::Compile(const MdlCompileOptions& options) {
    MdlCompileResult result;

    if (!std::filesystem::exists(options.qcFilePath)) {
        result.errorLog = "QC file not found: " + options.qcFilePath;
        result.exitCode = 1;
        return result;
    }

    if (options.verbose) {
        std::cout << "[*] Parsing QC file: " << options.qcFilePath << std::endl;
    }

    // Parse QC file
    std::map<std::string, std::string> qcData;
    if (!ParseQcFile(options.qcFilePath, qcData)) {
        result.errorLog = "Failed to parse QC file";
        result.exitCode = 1;
        return result;
    }

    if (options.verbose) {
        std::cout << "[+] QC file parsed successfully" << std::endl;
        std::cout << "    Model name: " << qcData["$modelname"] << std::endl;
        std::cout << "    Reference SMD: " << qcData["$body"] << std::endl;
    }

    // Process SMD files
    if (!ProcessSmdFiles(qcData, options.gameDir)) {
        result.errorLog = "Failed to process SMD files";
        result.exitCode = 1;
        return result;
    }

    // Generate MDL file
    if (!GenerateMdlFile(qcData, options.outputDir)) {
        result.errorLog = "Failed to generate MDL file";
        result.exitCode = 1;
        return result;
    }

    result.success = true;
    result.outputLog = "Compilation completed successfully!";
    result.exitCode = 0;
    return result;
}

bool MdlCompiler::ParseQcFile(const std::string& qcPath, std::map<std::string, std::string>& qcData) {
    std::ifstream qcFile(qcPath);
    if (!qcFile.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(qcFile, line)) {
        // Remove comments
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty()) continue;

        // Parse key-value pairs
        if (line.find("$") == 0) {
            size_t spacePos = line.find(" ");
            if (spacePos != std::string::npos) {
                std::string key = line.substr(0, spacePos);
                std::string value = line.substr(spacePos + 1);

                // Remove quotes
                if (value.front() == '"' && value.back() == '"') {
                    value = value.substr(1, value.length() - 2);
                }

                qcData[key] = value;
            }
        }
    }

    return !qcData.empty();
}

bool MdlCompiler::ProcessSmdFiles(const std::map<std::string, std::string>& qcData, const std::string& gameDir) {
    // Check if SMD files exist
    std::string refSmd = qcData.at("$body");
    std::string physSmd = qcData.count("$collisionmodel") ? qcData.at("$collisionmodel") : "";

    // Extract SMD filename from collision model definition
    if (!physSmd.empty() && physSmd.find("\"") != std::string::npos) {
        size_t quoteStart = physSmd.find("\"");
        size_t quoteEnd = physSmd.find("\"", quoteStart + 1);
        if (quoteEnd != std::string::npos) {
            physSmd = physSmd.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
        }
    }

    std::string qcDir = std::filesystem::path(qcData.at("$modelname")).parent_path().string();
    if (qcDir.empty()) qcDir = ".";

    std::string refSmdPath = (std::filesystem::path(qcDir) / refSmd).string();
    if (!std::filesystem::exists(refSmdPath)) {
        std::cerr << "Error: Reference SMD file not found: " << refSmdPath << std::endl;
        return false;
    }

    if (!physSmd.empty()) {
        std::string physSmdPath = (std::filesystem::path(qcDir) / physSmd).string();
        if (!std::filesystem::exists(physSmdPath)) {
            std::cerr << "Warning: Physics SMD file not found: " << physSmdPath << std::endl;
        }
    }

    return true;
}

bool MdlCompiler::GenerateMdlFile(const std::map<std::string, std::string>& qcData, const std::string& outputDir) {
    // Create output directory if it doesn't exist
    std::filesystem::create_directories(outputDir);

    // In a real implementation, this would generate the actual MDL file
    // For now, we'll create a placeholder file to simulate the process

    std::string modelName = qcData.at("$modelname");
    std::string mdlPath = (std::filesystem::path(outputDir) / modelName).string();

    // Create directory for the model
    std::filesystem::create_directories(std::filesystem::path(mdlPath).parent_path());

    // Create a simple placeholder MDL file
    std::ofstream mdlFile(mdlPath, std::ios::binary);
    if (!mdlFile.is_open()) {
        return false;
    }

    // MDL file header (simplified)
    struct MdlHeader {
        char signature[4] = {'I', 'D', 'S', 'T'};
        int version = 10;
        char name[64] = {0};
        int length = 0;
    };

    MdlHeader header;
    strncpy(header.name, modelName.c_str(), sizeof(header.name) - 1);
    header.length = sizeof(MdlHeader);

    mdlFile.write(reinterpret_cast<const char*>(&header), sizeof(header));

    if (mdlFile.good()) {
        std::cout << "[+] Generated MDL file: " << mdlPath << " (simulated)" << std::endl;
        return true;
    }

    return false;
}

} // namespace Model2Source