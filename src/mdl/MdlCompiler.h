#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>

namespace Model2Source {

struct MdlCompileOptions {
    std::string qcFilePath;
    std::string gameDir;
    std::string outputDir;
    bool verbose = false;
    bool useVtfCmd = true;
};

struct MdlCompileResult {
    bool success = false;
    std::string outputLog;
    std::string errorLog;
    int exitCode = -1;
};

class MdlCompiler {
public:
    MdlCompileResult Compile(const MdlCompileOptions& options);

private:
    bool ParseQcFile(const std::string& qcPath, std::map<std::string, std::string>& qcData);
    bool ProcessSmdFiles(const std::map<std::string, std::string>& qcData, const std::string& gameDir);
    bool GenerateMdlFile(const std::map<std::string, std::string>& qcData, const std::string& outputDir);
};

} // namespace Model2Source