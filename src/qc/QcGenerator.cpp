#include "QcGenerator.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iomanip>
#include <algorithm>
#include <iostream>

namespace Model2Source {

std::string QcGenerator::GenerateQc(const QcOptions& options) {
    std::stringstream sb;

    // Ensure model name ends with .mdl
    std::string mdlPath = options.modelName;
    std::replace(mdlPath.begin(), mdlPath.end(), '\\', '/');
    if (mdlPath.find(".mdl") == std::string::npos) {
        mdlPath += ".mdl";
    }

    sb << "$modelname \"" << mdlPath << "\"\n";
    sb << "$body \"body\" \"" << options.referenceSmd << "\"\n";

    // Material directory
    std::string matPath = options.materialPath;
    std::replace(matPath.begin(), matPath.end(), '\\', '/');
    if (matPath.back() != '/') {
        matPath += "/";
    }
    sb << "$cdmaterials \"" << matPath << "\"\n";

    sb << "$surfaceprop \"" << options.surfaceProp << "\"\n";
    sb << "$contents \"solid\"\n";

    if (options.scale != 1.0f) {
        sb << std::fixed << std::setprecision(4);
        sb << "$scale " << options.scale << "\n";
    }

    if (options.staticProp) {
        sb << "$staticprop\n";
    }

    // Sequences
    sb << "$sequence \"idle\" \"" << options.referenceSmd << "\" fps 1 loop\n";

    // Physics / Collision
    if (!options.physicsSmd.empty()) {
        sb << "$collisionmodel \"" << options.physicsSmd << "\" {\n";
        if (options.automaticCollision) {
            sb << "    $concave\n";
            sb << "    $maxconvexpieces 32\n";
        }
        sb << "}\n";
    }

    return sb.str();
}

void QcGenerator::SaveQc(const QcOptions& options, const std::string& outputQcPath) {
    std::string content = GenerateQc(options);

    // Create directory if it doesn't exist
    std::filesystem::path dirPath = std::filesystem::path(outputQcPath).parent_path();
    if (!dirPath.empty() && !std::filesystem::exists(dirPath)) {
        std::filesystem::create_directories(dirPath);
    }

    std::ofstream outFile(outputQcPath);
    if (outFile.is_open()) {
        outFile << content;
        outFile.close();
    } else {
        std::cerr << "Error: Could not open file for writing: " << outputQcPath << std::endl;
    }
}

} // namespace Model2Source