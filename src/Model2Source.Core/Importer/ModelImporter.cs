using System;
using System.Collections.Generic;
using System.IO;
using System.Numerics;
using Assimp;
using Model2Source.Core.Models;

namespace Model2Source.Core.Importer
{
    public class ModelImporterOptions
    {
        public bool ScaleUnits { get; set; } = true;
        public float ScaleFactor { get; set; } = 1.0f;
        public bool SwapUpAxis { get; set; } = true; // Y-up to Z-up for Source Engine
        public bool GenerateRootBoneIfMissing { get; set; } = true;
    }

    public class ModelImporter
    {
        public ModelScene Import(string filePath, ModelImporterOptions? options = null)
        {
            options ??= new ModelImporterOptions();

            if (!File.Exists(filePath))
            {
                throw new FileNotFoundException($"Model file not found: {filePath}");
            }

            using var importer = new AssimpContext();
            var postProcessFlags = PostProcessSteps.Triangulate |
                                   PostProcessSteps.GenerateNormals |
                                   PostProcessSteps.CalculateTangentSpace |
                                   PostProcessSteps.FlipUVs |
                                   PostProcessSteps.LimitBoneWeights;

            var scene = importer.ImportFile(filePath, postProcessFlags);
            if (scene == null || scene.SceneFlags.HasFlag(SceneFlags.Incomplete) || scene.RootNode == null)
            {
                throw new Exception($"Failed to import 3D model file: {filePath}");
            }

            var modelScene = new ModelScene
            {
                Name = Path.GetFileNameWithoutExtension(filePath)
            };

            // Setup default root bone
            var rootBone = new BoneNode
            {
                Id = 0,
                Name = "static_prop_bone",
                ParentId = -1,
                Position = Vector3.Zero,
                Rotation = Vector3.Zero
            };
            modelScene.Bones.Add(rootBone);

            var materialNames = new List<string>();
            if (scene.HasMaterials)
            {
                foreach (var mat in scene.Materials)
                {
                    string matName = !string.IsNullOrWhiteSpace(mat.Name) ? mat.Name : "material_default";
                    // Sanitize material name
                    matName = matName.Replace(" ", "_").Replace("#", "_").Replace(".", "_");
                    materialNames.Add(matName);

                    if (mat.HasTextureDiffuse)
                    {
                        var texPath = mat.TextureDiffuse.FilePath;
                        if (!string.IsNullOrEmpty(texPath))
                        {
                            var fullTexPath = Path.IsPathRooted(texPath)
                                ? texPath
                                : Path.Combine(Path.GetDirectoryName(filePath) ?? "", texPath);
                            if (File.Exists(fullTexPath))
                            {
                                modelScene.MaterialTexturePaths.Add(fullTexPath);
                            }
                        }
                    }
                }
            }

            // Extract Meshes
            if (scene.HasMeshes)
            {
                foreach (var mesh in scene.Meshes)
                {
                    var meshData = new MeshData
                    {
                        Name = string.IsNullOrWhiteSpace(mesh.Name) ? "submesh" : mesh.Name
                    };

                    string matName = (mesh.MaterialIndex >= 0 && mesh.MaterialIndex < materialNames.Count)
                        ? materialNames[mesh.MaterialIndex]
                        : "material_default";

                    for (int i = 0; i < mesh.FaceCount; i++)
                    {
                        var face = mesh.Faces[i];
                        if (face.IndexCount != 3) continue;

                        var tri = new Triangle { MaterialName = matName };
                        tri.V1 = ExtractVertex(mesh, face.Indices[0], options);
                        tri.V2 = ExtractVertex(mesh, face.Indices[1], options);
                        tri.V3 = ExtractVertex(mesh, face.Indices[2], options);

                        meshData.Triangles.Add(tri);
                    }

                    modelScene.Meshes.Add(meshData);
                }
            }

            return modelScene;
        }

        private Models.Vertex ExtractVertex(Mesh mesh, int index, ModelImporterOptions options)
        {
            var pos = mesh.Vertices[index];
            var norm = mesh.HasNormals ? mesh.Normals[index] : new Vector3D(0, 1, 0);
            var uv = mesh.HasTextureCoords(0) ? mesh.TextureCoordinateChannels[0][index] : new Vector3D(0, 0, 0);

            var vPos = new Vector3(pos.X, pos.Y, pos.Z);
            var vNorm = new Vector3(norm.X, norm.Y, norm.Z);
            var vUv = new Vector2(uv.X, uv.Y);

            // Apply Coordinate swap for Source Engine (Y-up -> Z-up if enabled)
            if (options.SwapUpAxis)
            {
                vPos = new Vector3(vPos.X, vPos.Z, vPos.Y);
                vNorm = new Vector3(vNorm.X, vNorm.Z, vNorm.Y);
            }

            // Apply Scaling
            if (options.ScaleFactor != 1.0f)
            {
                vPos *= options.ScaleFactor;
            }

            var vertex = new Models.Vertex
            {
                Position = vPos,
                Normal = vNorm,
                UV = vUv
            };

            // Default bone weight pointing to root bone (0)
            vertex.BoneWeights.Add(new Models.BoneWeight { BoneId = 0, Weight = 1.0f });

            return vertex;
        }
    }
}
