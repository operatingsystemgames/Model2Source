#pragma once

#include <string>
#include <vector>

namespace Model2Source {

struct VtfOptions {
    std::string inputTexture;
    std::string outputVtf;
    bool resize = false;
    int width = 512;
    int height = 512;
    std::string format = "DXT1";
    bool mipmaps = true;
    bool normalMap = false;
    float normalScale = 1.0f;
};

class VtfCmd {
public:
    bool ConvertTexture(const VtfOptions& options);
    bool GenerateNormalMap(const std::string& inputTexture, const std::string& outputVtf);

private:
    bool SaveVtfFile(const std::string& filename, const std::vector<unsigned char>& data,
                    int width, int height, const std::string& format);
};

} // namespace Model2Source