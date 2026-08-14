using System.Collections.Generic;
using System.Numerics;

namespace Model2Source.Core.Models
{
    public class Vertex
    {
        public Vector3 Position { get; set; }
        public Vector3 Normal { get; set; }
        public Vector2 UV { get; set; }
        public List<BoneWeight> BoneWeights { get; set; } = new List<BoneWeight>();
    }

    public class BoneWeight
    {
        public int BoneId { get; set; }
        public float Weight { get; set; }
    }

    public class Triangle
    {
        public Vertex V1 { get; set; } = new Vertex();
        public Vertex V2 { get; set; } = new Vertex();
        public Vertex V3 { get; set; } = new Vertex();
        public string MaterialName { get; set; } = "default";
    }

    public class MeshData
    {
        public string Name { get; set; } = "mesh";
        public List<Triangle> Triangles { get; set; } = new List<Triangle>();
    }

    public class BoneNode
    {
        public int Id { get; set; }
        public string Name { get; set; } = "bone";
        public int ParentId { get; set; } = -1;
        public Vector3 Position { get; set; }
        public Vector3 Rotation { get; set; } // Euler angles in radians or degrees
    }

    public class ModelScene
    {
        public string Name { get; set; } = "model";
        public List<BoneNode> Bones { get; set; } = new List<BoneNode>();
        public List<MeshData> Meshes { get; set; } = new List<MeshData>();
        public List<string> MaterialTexturePaths { get; set; } = new List<string>();
    }
}
