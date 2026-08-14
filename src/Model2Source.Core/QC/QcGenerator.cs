using System.Globalization;
using System.IO;
using System.Text;

namespace Model2Source.Core.QC
{
    public class QcOptions
    {
        public string ModelName { get; set; } = "custom/model.mdl";
        public string ReferenceSmd { get; set; } = "reference.smd";
        public string? PhysicsSmd { get; set; } = "physics.smd";
        public string MaterialPath { get; set; } = "models/custom/model/";
        public string SurfaceProp { get; set; } = "metal";
        public float Scale { get; set; } = 1.0f;
        public bool StaticProp { get; set; } = true;
        public bool AutomaticCollision { get; set; } = true;
    }

    public class QcGenerator
    {
        public string GenerateQc(QcOptions options)
        {
            var sb = new StringBuilder();

            // Ensure model name ends with .mdl
            string mdlPath = options.ModelName.Replace("\\", "/");
            if (!mdlPath.EndsWith(".mdl")) mdlPath += ".mdl";

            sb.AppendLine($"$modelname \"{mdlPath}\"");
            sb.AppendLine($"$body \"body\" \"{options.ReferenceSmd}\"");

            // Material directory
            string matPath = options.MaterialPath.Replace("\\", "/");
            if (!matPath.EndsWith("/")) matPath += "/";
            sb.AppendLine($"$cdmaterials \"{matPath}\"");

            sb.AppendLine($"$surfaceprop \"{options.SurfaceProp}\"");
            sb.AppendLine("$contents \"solid\"");

            if (options.Scale != 1.0f)
            {
                sb.AppendLine(string.Format(CultureInfo.InvariantCulture, "$scale {0:F4}", options.Scale));
            }

            if (options.StaticProp)
            {
                sb.AppendLine("$staticprop");
            }

            // Sequences
            sb.AppendLine($"$sequence \"idle\" \"{options.ReferenceSmd}\" fps 1 loop");

            // Physics / Collision
            if (!string.IsNullOrEmpty(options.PhysicsSmd))
            {
                sb.AppendLine($"$collisionmodel \"{options.PhysicsSmd}\" {{");
                if (options.AutomaticCollision)
                {
                    sb.AppendLine("    $concave");
                    sb.AppendLine("    $maxconvexpieces 32");
                }
                sb.AppendLine("}");
            }

            return sb.ToString();
        }

        public void SaveQc(QcOptions options, string outputQcPath)
        {
            var content = GenerateQc(options);
            var dir = Path.GetDirectoryName(outputQcPath);
            if (!string.IsNullOrEmpty(dir) && !Directory.Exists(dir))
            {
                Directory.CreateDirectory(dir);
            }
            File.WriteAllText(outputQcPath, content, Encoding.ASCII);
        }
    }
}
