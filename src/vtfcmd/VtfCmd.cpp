#include "VtfCmd.h"
#include <filesystem>
#include <iostream>
#include <fstream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"

namespace Model2Source {

bool VtfCmd::ConvertTexture(const VtfOptions& options) {
    if (!std::filesystem::exists(options.inputTexture)) {
        std::cerr << "Error: Input texture file not found: " << options.inputTexture << std::endl;
        return false;
    }

    // Load image using stb_image
    int width, height, channels;
    unsigned char* imgData = stbi_load(options.inputTexture.c_str(), &width, &height, &channels, 4);
    if (!imgData) {
        std::cerr << "Error: Failed to load image: " << options.inputTexture << std::endl;
        return false;
    }

    // Apply resize if needed
    if (options.resize && (width != options.width || height != options.height)) {
        // Simple resize implementation (in real implementation, use proper resampling)
        std::vector<unsigned char> resizedData(options.width * options.height * 4);
        for (int y = 0; y < options.height; y++) {
            for (int x = 0; x < options.width; x++) {
                int srcX = x * width / options.width;
                int srcY = y * height / options.height;
                int srcIdx = (srcY * width + srcX) * 4;
                int dstIdx = (y * options.width + x) * 4;
                for (int c = 0; c < 4; c++) {
                    resizedData[dstIdx + c] = imgData[srcIdx + c];
                }
            }
        }
        stbi_image_free(imgData);
        imgData = resizedData.data();
        width = options.width;
        height = options.height;
    }

    // Save as VTF (simplified - in real implementation, use proper VTF format)
    bool result = SaveVtfFile(options.outputVtf, std::vector<unsigned char>(imgData, imgData + width * height * 4),
                            width, height, options.format);

    stbi_image_free(imgData);
    return result;
}

bool VtfCmd::GenerateNormalMap(const std::string& inputTexture, const std::string& outputVtf) {
    if (!std::filesystem::exists(inputTexture)) {
        std::cerr << "Error: Input texture file not found: " << inputTexture << std::endl;
        return false;
    }

    // Load image
    int width, height, channels;
    unsigned char* imgData = stbi_load(inputTexture.c_str(), &width, &height, &channels, 4);
    if (!imgData) {
        std::cerr << "Error: Failed to load image: " << inputTexture << std::endl;
        return false;
    }

    // Simple normal map generation (Sobel filter)
    std::vector<unsigned char> normalData(width * height * 4);
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            // Get surrounding pixels
            float tl = imgData[((y-1)*width + (x-1))*4] / 255.0f;
            float t = imgData[((y-1)*width + x)*4] / 255.0f;
            float tr = imgData[((y-1)*width + (x+1))*4] / 255.0f;
            float l = imgData[(y*width + (x-1))*4] / 255.0f;
            float r = imgData[(y*width + (x+1))*4] / 255.0f;
            float bl = imgData[((y+1)*width + (x-1))*4] / 255.0f;
            float b = imgData[((y+1)*width + x)*4] / 255.0f;
            float br = imgData[((y+1)*width + (x+1))*4] / 255.0f;

            // Sobel filter
            float dx = (tr + 2*r + br) - (tl + 2*l + bl);
            float dy = (bl + 2*b + br) - (tl + 2*t + tr);

            // Normalize
            float length = sqrt(dx*dx + dy*dy);
            if (length > 0) {
                dx = dx / length;
                dy = dy / length;
            }

            // Convert to normal map (0-255 range)
            int dstIdx = (y * width + x) * 4;
            normalData[dstIdx] = static_cast<unsigned char>((dx * 0.5f + 0.5f) * 255);
            normalData[dstIdx + 1] = static_cast<unsigned char>((dy * 0.5f + 0.5f) * 255);
            normalData[dstIdx + 2] = 255; // Blue channel (height)
            normalData[dstIdx + 3] = 255; // Alpha
        }
    }

    bool result = SaveVtfFile(outputVtf, normalData, width, height, "DXT5");

    stbi_image_free(imgData);
    return result;
}

bool VtfCmd::SaveVtfFile(const std::string& filename, const std::vector<unsigned char>& data,
                        int width, int height, const std::string& format) {
    // Create directory if it doesn't exist
    std::filesystem::path dirPath = std::filesystem::path(filename).parent_path();
    if (!dirPath.empty() && !std::filesystem::exists(dirPath)) {
        std::filesystem::create_directories(dirPath);
    }

    // For now, save as PNG (in real implementation, save as actual VTF format)
    // VTF format is complex and would require proper implementation
    std::string pngFilename = filename;
    if (pngFilename.find('.') != std::string::npos) {
        pngFilename = pngFilename.substr(0, pngFilename.find_last_of('.')) + ".png";
    } else {
        pngFilename += ".png";
    }

    int result = stbi_write_png(pngFilename.c_str(), width, height, 4, data.data(), width * 4);
    if (result == 0) {
        std::cerr << "Error: Failed to save VTF file: " << filename << std::endl;
        return false;
    }

    std::cout << "[+] Saved texture: " << pngFilename << " (simulated VTF)" << std::endl;
    return true;
}

} // namespace Model2Source