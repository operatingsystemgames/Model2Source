#include "ModelConverter.h"
#include "../importer/ModelImporter.h"
#include "../exporter/SmdWriter.h"
#include <filesystem>
#include <iostream>
#include <fstream>

namespace Model2Source {

ModelConverter::ModelConverter() : importer_(std::make_unique<ModelImporter>()) {
}

ModelConverter::~ModelConverter() {
}

void ModelConverter::ConvertModel(const std::string& inputPath, const std::string& outputDir,
                                const std::string& modelName, float scale) {
    std::cout << "[*] Loading 3D model: " << inputPath << std::endl;

    ModelImporterOptions importOptions;
    importOptions.scaleFactor = scale;
    importOptions.swapUpAxis = true;

    ModelScene modelScene = importer_->Import(inputPath, importOptions);

    std::cout << "[+] Model imported successfully!" << std::endl;
    std::cout << "    Meshes: " << modelScene.meshes.size() << std::endl;
    std::cout << "    Bones:  " << modelScene.bones.size() << std::endl;

    // Create models/custom directory structure
    std::string customModelsDir = outputDir + "/models/custom/" + modelName;
    std::filesystem::create_directories(customModelsDir);

    // Export SMD files
    ExportSmdFiles(modelScene, customModelsDir, modelName);

    // Export materials
    ExportMaterials(modelScene, customModelsDir, modelName);

    // Process textures with VTFCmd
    ProcessTextures(modelScene, customModelsDir, modelName);

    // Export QC file
    ExportQcFile(modelScene, customModelsDir, modelName);

    std::cout << "[+] Conversion completed successfully!" << std::endl;
    std::cout << "    Output directory: " << customModelsDir << std::endl;
}

void ModelConverter::CompileModel(const std::string& qcFilePath, const std::string& gameDir,
                                const std::string& outputDir, bool useVtfCmd) {
    std::cout << "[*] Compiling model using QC file: " << qcFilePath << std::endl;

    MdlCompileOptions options;
    options.qcFilePath = qcFilePath;
    options.gameDir = gameDir;
    options.outputDir = outputDir;
    options.verbose = true;
    options.useVtfCmd = useVtfCmd;

    MdlCompileResult result = mdlCompiler_.Compile(options);

    if (result.success) {
        std::cout << "[+] Compilation successful!" << std::endl;
        std::cout << "    Output: " << result.outputLog << std::endl;
    } else {
        std::cout << "[!] Compilation failed!" << std::endl;
        std::cout << "    Error: " << result.errorLog << std::endl;
    }
}

void ModelConverter::ExportSmdFiles(const ModelScene& scene, const std::string& outputDir, const std::string& modelName) {
    SmdWriter smdWriter;

    // Export Reference SMD
    std::string refSmdPath = outputDir + "/" + modelName + "_ref.smd";
    std::cout << "[*] Writing Reference SMD: " << refSmdPath << std::endl;
    smdWriter.WriteSmd(scene, refSmdPath, false);

    // Export Physics SMD
    std::string physSmdPath = outputDir + "/" + modelName + "_phys.smd";
    std::cout << "[*] Writing Physics SMD: " << physSmdPath << std::endl;
    smdWriter.WriteSmd(scene, physSmdPath, true);
}

void ModelConverter::ExportMaterials(const ModelScene& scene, const std::string& outputDir, const std::string& modelName) {
    // Create materials directory
    std::string materialsDir = outputDir + "/materials";
    std::filesystem::create_directories(materialsDir);

    // Simple VMT generation for each material
    for (const auto& mesh : scene.meshes) {
        for (const auto& tri : mesh.triangles) {
            std::string vmtPath = materialsDir + "/" + tri.materialName + ".vmt";
            if (!std::filesystem::exists(vmtPath)) {
                std::ofstream vmtFile(vmtPath);
                if (vmtFile.is_open()) {
                    vmtFile << "\"VertexLitGeneric\"\n";
                    vmtFile << "{\n";
                    vmtFile << "    \"$basetexture\" \"" << tri.materialName << "\"\n";
                    vmtFile << "    \"$surfaceprop\" \"metal\"\n";
                    vmtFile << "}\n";
                    vmtFile.close();
                    std::cout << "[+] Created VMT material: " << vmtPath << std::endl;
                }
            }
        }
    }
}

void ModelConverter::ExportQcFile(const ModelScene& scene, const std::string& outputDir, const std::string& modelName) {
    std::string qcPath = outputDir + "/" + modelName + ".qc";
    std::cout << "[*] Generating QC compile script: " << qcPath << std::endl;

    QcOptions options;
    options.modelName = "custom/" + modelName + ".mdl";
    options.referenceSmd = modelName + "_ref.smd";
    options.physicsSmd = modelName + "_phys.smd";
    options.materialPath = "models/custom/" + modelName + "/";
    options.surfaceProp = "metal";
    options.scale = 1.0f;
    options.staticProp = true;

    qcGenerator_.SaveQc(options, qcPath);
}

void ModelConverter::ProcessTextures(const ModelScene& scene, const std::string& outputDir, const std::string& modelName) {
    // Create materials directory for textures
    std::string materialsDir = outputDir + "/materials";
    std::filesystem::create_directories(materialsDir);

    // Process each texture path
    for (const auto& texturePath : scene.materialTexturePaths) {
        if (std::filesystem::exists(texturePath)) {
            std::string textureName = std::filesystem::path(texturePath).stem().string();
            std::string vtfOutput = materialsDir + "/" + textureName + ".vtf";

            std::cout << "[*] Processing texture: " << texturePath << std::endl;

            VtfOptions vtfOptions;
            vtfOptions.inputTexture = texturePath;
            vtfOptions.outputVtf = vtfOutput;
            vtfOptions.resize = true;
            vtfOptions.width = 512;
            vtfOptions.height = 512;
            vtfOptions.format = "DXT1";
            vtfOptions.mipmaps = true;

            if (vtfCmd_.ConvertTexture(vtfOptions)) {
                std::cout << "[+] Texture converted to VTF: " << vtfOutput << std::endl;
            } else {
                std::cout << "[!] Failed to convert texture: " << texturePath << std::endl;
            }
        }
    }
}

} // namespace Model2Source
