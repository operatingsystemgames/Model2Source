#pragma once

#include "../include/ModelData.h"
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace Model2Source {

class SmdWriter {
public:
    void WriteSmd(const ModelScene& scene, const std::string& outputPath, bool isPhysMesh = false);

private:
    void WriteVertexLine(std::stringstream& sb, const Vertex& v);
};

} // namespace Model2Source