using System;
using System.Diagnostics;
using System.IO;
using System.Text;

namespace Model2Source.Core.Materials
{
    public class VmtOptions
    {
        public string Shader { get; set; } = "VertexLitGeneric";
        public string BaseTextureRelativePath { get; set; } = ""; // e.g. "models/custom/chair/chair_diffuse"
        public string SurfaceProp { get; set; } = "metal";
        public bool Model { get; set; } = true;
        public string? BumpMapRelativePath { get; set; }
        public bool Phong { get; set; } = false;
    }

    public class MaterialPipeline
    {
        private readonly string? _vtfCmdPath;

        public MaterialPipeline(string? vtfCmdPath = null)
        {
            _vtfCmdPath = vtfCmdPath;
        }

        public string GenerateVmt(VmtOptions options)
        {
            var sb = new StringBuilder();
            sb.AppendLine($"\"{options.Shader}\"");
            sb.AppendLine("{");

            string baseTex = options.BaseTextureRelativePath.Replace("\\", "/");
            if (baseTex.EndsWith(".vtf")) baseTex = baseTex.Substring(0, baseTex.Length - 4);

            sb.AppendLine($"    \"$basetexture\" \"{baseTex}\"");

            if (!string.IsNullOrEmpty(options.BumpMapRelativePath))
            {
                string bumpTex = options.BumpMapRelativePath.Replace("\\", "/");
                if (bumpTex.EndsWith(".vtf")) bumpTex = bumpTex.Substring(0, bumpTex.Length - 4);
                sb.AppendLine($"    \"$bumpmap\" \"{bumpTex}\"");
            }

            if (options.SurfaceProp != null)
            {
                sb.AppendLine($"    \"$surfaceprop\" \"{options.SurfaceProp}\"");
            }

            if (options.Model)
            {
                sb.AppendLine("    \"$model\" \"1\"");
            }

            if (options.Phong)
            {
                sb.AppendLine("    \"$phong\" \"1\"");
                sb.AppendLine("    \"$phongexponent\" \"20\"");
                sb.AppendLine("    \"$phongboost\" \"1\"");
            }

            sb.AppendLine("}");
            return sb.ToString();
        }

        public bool ConvertImageToVtf(string imagePath, string outputVtfDir)
        {
            if (string.IsNullOrEmpty(_vtfCmdPath) || !File.Exists(_vtfCmdPath))
            {
                // VTFCmd not specified or not found
                return false;
            }

            if (!Directory.Exists(outputVtfDir))
            {
                Directory.CreateDirectory(outputVtfDir);
            }

            try
            {
                var psi = new ProcessStartInfo
                {
                    FileName = _vtfCmdPath,
                    Arguments = $"-file \"{imagePath}\" -output \"{outputVtfDir}\" -format dxt5 -silent",
                    UseShellExecute = false,
                    CreateNoWindow = true,
                    RedirectStandardOutput = true,
                    RedirectStandardError = true
                };

                using var process = Process.Start(psi);
                process?.WaitForExit();
                return process?.ExitCode == 0;
            }
            catch
            {
                return false;
            }
        }
    }
}
