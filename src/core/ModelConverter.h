#pragma once

#include "../include/ModelData.h"
#include "../qc/QcGenerator.h"
#include "../vtfcmd/VtfCmd.h"
#include "../mdl/MdlCompiler.h"
#include <string>
#include <memory>

namespace Model2Source {

class ModelImporter; // Forward declaration

class ModelConverter {
public:
    ModelConverter();
    ~ModelConverter();

    void ConvertModel(const std::string& inputPath, const std::string& outputDir,
                     const std::string& modelName, float scale = 1.0f);
    void CompileModel(const std::string& qcFilePath, const std::string& gameDir,
                     const std::string& outputDir, bool useVtfCmd = true);

private:
    std::unique_ptr<ModelImporter> importer_;
    QcGenerator qcGenerator_;
    VtfCmd vtfCmd_;
    MdlCompiler mdlCompiler_;

    void ExportSmdFiles(const ModelScene& scene, const std::string& outputDir, const std::string& modelName);
    void ExportMaterials(const ModelScene& scene, const std::string& outputDir, const std::string& modelName);
    void ExportQcFile(const ModelScene& scene, const std::string& outputDir, const std::string& modelName);
    void ProcessTextures(const ModelScene& scene, const std::string& outputDir, const std::string& modelName);
};

} // namespace Model2Source