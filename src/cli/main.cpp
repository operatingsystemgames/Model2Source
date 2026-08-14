#include "../core/ModelConverter.h"
#include <iostream>
#include <string>
#include <filesystem>

void PrintUsage() {
    std::cout << "Usage:" << std::endl;
    std::cout << "  Model2SourceCpp convert --input <model_path> --output <dir> [--scale <factor>]" << std::endl;
    std::cout << "  Model2SourceCpp compile --qc <qc_path> --game <game_dir> --output <dir> [--novtf]" << std::endl;
    std::cout << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --input    Path to 3D model file (.fbx, .gltf, .glb, .obj, .dae, .blend, etc.)" << std::endl;
    std::cout << "  --output   Directory where converted files will be saved" << std::endl;
    std::cout << "  --scale    Model scale multiplier (default: 1.0)" << std::endl;
    std::cout << "  --qc       Path to QC file for compilation" << std::endl;
    std::cout << "  --game     Path to game directory (e.g., garrysmod)" << std::endl;
    std::cout << "  --novtf    Disable VTF texture conversion" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  Model2SourceCpp convert --input chair.fbx --output output/ --scale 1.0" << std::endl;
    std::cout << "  Model2SourceCpp compile --qc model.qc --game garrysmod --output output/" << std::endl;
}

std::string GetArg(int argc, char* argv[], const std::string& flag) {
    for (int i = 0; i < argc - 1; i++) {
        if (std::string(argv[i]) == flag) {
            return argv[i + 1];
        }
    }
    return "";
}

int main(int argc, char* argv[]) {
    std::cout << "=================================================" << std::endl;
    std::cout << "        Model2Source C++ - Universal Model Compiler" << std::endl;
    std::cout << "          3D Models (.FBX/.GLTF/.OBJ) -> Valve   " << std::endl;
    std::cout << "=================================================" << std::endl;
    std::cout << std::endl;

    if (argc <= 1 || std::string(argv[1]) == "help" || std::string(argv[1]) == "--help") {
        PrintUsage();
        return 0;
    }

    std::string command = argv[1];

    if (command == "convert") {
        std::string inputPath = GetArg(argc, argv, "--input");
        std::string outputDir = GetArg(argc, argv, "--output");
        std::string scaleStr = GetArg(argc, argv, "--scale");

        if (inputPath.empty()) {
            std::cout << "[!] Error: --input argument is required." << std::endl;
            PrintUsage();
            return 1;
        }

        if (outputDir.empty()) {
            outputDir = "output";
        }

        float scale = 1.0f;
        if (!scaleStr.empty()) {
            try {
                scale = std::stof(scaleStr);
            } catch (...) {
                std::cout << "[!] Warning: Invalid scale value, using default 1.0" << std::endl;
            }
        }

        if (!std::filesystem::exists(inputPath)) {
            std::cout << "[!] Error: Input file not found: " << inputPath << std::endl;
            return 1;
        }

        try {
            Model2Source::ModelConverter converter;
            std::string modelName = std::filesystem::path(inputPath).stem().string();
            converter.ConvertModel(inputPath, outputDir, modelName, scale);
        } catch (const std::exception& e) {
            std::cout << "[!] Error during conversion: " << e.what() << std::endl;
            return 1;
        }

        return 0;
    } else if (command == "compile") {
        std::string qcPath = GetArg(argc, argv, "--qc");
        std::string gameDir = GetArg(argc, argv, "--game");
        std::string outputDir = GetArg(argc, argv, "--output");
        std::string noVtfFlag = GetArg(argc, argv, "--novtf");

        if (qcPath.empty()) {
            std::cout << "[!] Error: --qc argument is required." << std::endl;
            PrintUsage();
            return 1;
        }

        if (gameDir.empty()) {
            std::cout << "[!] Error: --game argument is required." << std::endl;
            PrintUsage();
            return 1;
        }

        if (outputDir.empty()) {
            outputDir = "output";
        }

        bool useVtfCmd = (noVtfFlag.empty());

        if (!std::filesystem::exists(qcPath)) {
            std::cout << "[!] Error: QC file not found: " << qcPath << std::endl;
            return 1;
        }

        if (!std::filesystem::exists(gameDir)) {
            std::cout << "[!] Error: Game directory not found: " << gameDir << std::endl;
            return 1;
        }

        try {
            Model2Source::ModelConverter converter;
            converter.CompileModel(qcPath, gameDir, outputDir, useVtfCmd);
        } catch (const std::exception& e) {
            std::cout << "[!] Error during compilation: " << e.what() << std::endl;
            return 1;
        }

        return 0;
    } else {
        std::cout << "[!] Unknown command: " << command << std::endl;
        PrintUsage();
        return 1;
    }
}