using System.Globalization;
using System.IO;
using System.Text;
using Model2Source.Core.Models;

namespace Model2Source.Core.Exporter
{
    public class SmdWriter
    {
        public void WriteSmd(ModelScene scene, string outputPath, bool isPhysMesh = false)
        {
            var directory = Path.GetDirectoryName(outputPath);
            if (!string.IsNullOrEmpty(directory) && !Directory.Exists(directory))
            {
                Directory.CreateDirectory(directory);
            }

            var sb = new StringBuilder();
            sb.AppendLine("version 1");

            // Write Nodes (Bones)
            sb.AppendLine("nodes");
            if (scene.Bones == null || scene.Bones.Count == 0)
            {
                sb.AppendLine("  0 \"static_prop_bone\" -1");
            }
            else
            {
                foreach (var bone in scene.Bones)
                {
                    sb.AppendLine(string.Format(CultureInfo.InvariantCulture, "  {0} \"{1}\" {2}", bone.Id, bone.Name, bone.ParentId));
                }
            }
            sb.AppendLine("end");

            // Write Skeleton
            sb.AppendLine("skeleton");
            sb.AppendLine("  time 0");
            if (scene.Bones == null || scene.Bones.Count == 0)
            {
                sb.AppendLine("    0 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000");
            }
            else
            {
                foreach (var bone in scene.Bones)
                {
                    sb.AppendLine(string.Format(CultureInfo.InvariantCulture,
                        "    {0} {1:F6} {2:F6} {3:F6} {4:F6} {5:F6} {6:F6}",
                        bone.Id, bone.Position.X, bone.Position.Y, bone.Position.Z,
                        bone.Rotation.X, bone.Rotation.Y, bone.Rotation.Z));
                }
            }
            sb.AppendLine("end");

            // Write Triangles
            sb.AppendLine("triangles");
            foreach (var mesh in scene.Meshes)
            {
                foreach (var tri in mesh.Triangles)
                {
                    string matName = isPhysMesh ? "phy" : tri.MaterialName;
                    sb.AppendLine(matName);

                    WriteVertexLine(sb, tri.V1);
                    WriteVertexLine(sb, tri.V2);
                    WriteVertexLine(sb, tri.V3);
                }
            }
            sb.AppendLine("end");

            File.WriteAllText(outputPath, sb.ToString(), Encoding.ASCII);
        }

        private void WriteVertexLine(StringBuilder sb, Models.Vertex v)
        {
            int parentBone = (v.BoneWeights != null && v.BoneWeights.Count > 0) ? v.BoneWeights[0].BoneId : 0;

            sb.Append(string.Format(CultureInfo.InvariantCulture,
                "  {0} {1:F6} {2:F6} {3:F6} {4:F6} {5:F6} {6:F6} {7:F6} {8:F6}",
                parentBone,
                v.Position.X, v.Position.Y, v.Position.Z,
                v.Normal.X, v.Normal.Y, v.Normal.Z,
                v.UV.X, v.UV.Y));

            if (v.BoneWeights != null && v.BoneWeights.Count > 0)
            {
                sb.Append(string.Format(CultureInfo.InvariantCulture, " {0}", v.BoneWeights.Count));
                foreach (var bw in v.BoneWeights)
                {
                    sb.Append(string.Format(CultureInfo.InvariantCulture, " {0} {1:F6}", bw.BoneId, bw.Weight));
                }
            }

            sb.AppendLine();
        }
    }
}
