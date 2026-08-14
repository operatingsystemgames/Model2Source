using System;
using System.IO;
using Model2Source.Core.Compiler;
using Model2Source.Core.Exporter;
using Model2Source.Core.Importer;
using Model2Source.Core.Materials;
using Model2Source.Core.QC;
using Model2Source.Core.Steam;

namespace Model2Source.Cli
{
    class Program
    {
        static void Main(string[] args)
        {
            Console.WriteLine("=================================================");
            Console.WriteLine("        Model2Source - Universal Model Compiler   ");
            Console.WriteLine("          3D Models (.FBX/.GLTF/.OBJ) -> Valve   ");
            Console.WriteLine("=================================================");
            Console.WriteLine();

            if (args.Length == 0 || args[0].ToLower() == "help" || args[0].ToLower() == "--help")
            {
                PrintUsage();
                return;
            }

            string command = args[0].ToLower();

            switch (command)
            {
                case "detect":
                    RunDetect();
                    break;

                case "compile":
                case "convert":
                    RunConvert(args);
                    break;

                default:
                    Console.WriteLine($"[!] Unknown command: {command}");
                    PrintUsage();
                    break;
            }
        }

        static void PrintUsage()
        {
            Console.WriteLine("Usage:");
            Console.WriteLine("  Model2Source detect");
            Console.WriteLine("  Model2Source convert --input <model_path> --output <dir> [--game <game_name_or_dir>] [--scale <factor>]");
            Console.WriteLine();
            Console.WriteLine("Options:");
            Console.WriteLine("  --input    Path to 3D model file (.fbx, .gltf, .glb, .obj, .dae, .blend, etc.)");
            Console.WriteLine("  --output   Directory where converted .smd, .qc, .vmt, and compiled .mdl will be saved");
            Console.WriteLine("  --game     Name of installed Source game (e.g. \"Garry's Mod\") or path to gameinfo.txt dir");
            Console.WriteLine("  --scale    Model scale multiplier (default: 1.0)");
            Console.WriteLine("  --studiomdl Path to studiomdl.exe (optional, auto-detected if --game is specified)");
            Console.WriteLine("  --vtfcmd   Path to VTFCmd.exe for texture baking (optional)");
            Console.WriteLine();
            Console.WriteLine("Examples:");
            Console.WriteLine("  Model2Source convert --input chair.fbx --output output/ --game \"Garry's Mod\"");
        }

        static void RunDetect()
        {
            Console.WriteLine("[*] Scanning Steam for installed Source Engine games...");
            var games = SteamDetector.DetectSourceGames();

            if (games.Count == 0)
            {
                Console.WriteLine("[!] No Source games automatically detected.");
                Console.WriteLine("    Make sure Steam is installed or specify game paths manually.");
                return;
            }

            Console.WriteLine($"[+] Found {games.Count} Source Engine games:");
            foreach (var g in games)
            {
                Console.WriteLine($"  - {g.Name}");
                Console.WriteLine($"    Game Dir:   {g.GameDir}");
                Console.WriteLine($"    StudioMDL:  {g.StudioMdlPath}");
                Console.WriteLine();
            }
        }

        static void RunConvert(string[] args)
        {
            string? inputPath = GetArg(args, "--input");
            string? outputDir = GetArg(args, "--output") ?? "output";
            string? gameNameOrDir = GetArg(args, "--game");
            float scale = 1.0f;
            if (float.TryParse(GetArg(args, "--scale"), out float s)) scale = s;

            string? studioMdlPath = GetArg(args, "--studiomdl");
            string? vtfCmdPath = GetArg(args, "--vtfcmd");

            if (string.IsNullOrEmpty(inputPath))
            {
                Console.WriteLine("[!] Error: --input argument is required.");
                PrintUsage();
                return;
            }

            if (!File.Exists(inputPath))
            {
                Console.WriteLine($"[!] Error: Input file not found: {inputPath}");
                return;
            }

            Console.WriteLine($"[*] Loading 3D model: {inputPath}");
            var importer = new ModelImporter();
            var modelScene = importer.Import(inputPath, new ModelImporterOptions
            {
                ScaleFactor = scale,
                SwapUpAxis = true
            });

            Console.WriteLine($"[+] Model imported successfully!");
            Console.WriteLine($"    Meshes: {modelScene.Meshes.Count}");
            Console.WriteLine($"    Bones:  {modelScene.Bones.Count}");

            Directory.CreateDirectory(outputDir);
            string modelName = modelScene.Name;

            // 1. Export Reference SMD
            string refSmdPath = Path.Combine(outputDir, $"{modelName}_ref.smd");
            Console.WriteLine($"[*] Writing Reference SMD: {refSmdPath}");
            var smdWriter = new SmdWriter();
            smdWriter.WriteSmd(modelScene, refSmdPath, isPhysMesh: false);

            // 2. Export Physics SMD
            string physSmdPath = Path.Combine(outputDir, $"{modelName}_phys.smd");
            Console.WriteLine($"[*] Writing Physics SMD: {physSmdPath}");
            smdWriter.WriteSmd(modelScene, physSmdPath, isPhysMesh: true);

            // 3. Generate Materials (.VMT)
            var matPipeline = new MaterialPipeline(vtfCmdPath);
            foreach (var mesh in modelScene.Meshes)
            {
                foreach (var tri in mesh.Triangles)
                {
                    string vmtPath = Path.Combine(outputDir, $"{tri.MaterialName}.vmt");
                    if (!File.Exists(vmtPath))
                    {
                        var vmtContent = matPipeline.GenerateVmt(new VmtOptions
                        {
                            Shader = "VertexLitGeneric",
                            BaseTextureRelativePath = $"models/custom/{modelName}/{tri.MaterialName}",
                            SurfaceProp = "metal"
                        });
                        File.WriteAllText(vmtPath, vmtContent);
                        Console.WriteLine($"[+] Created VMT material: {vmtPath}");
                    }
                }
            }

            // 4. Generate QC Script
            string qcPath = Path.Combine(outputDir, $"{modelName}.qc");
            Console.WriteLine($"[*] Generating QC compile script: {qcPath}");
            var qcGen = new QcGenerator();
            qcGen.SaveQc(new QcOptions
            {
                ModelName = $"custom/{modelName}.mdl",
                ReferenceSmd = Path.GetFileName(refSmdPath),
                PhysicsSmd = Path.GetFileName(physSmdPath),
                MaterialPath = $"models/custom/{modelName}/",
                SurfaceProp = "metal",
                Scale = 1.0f,
                StaticProp = true
            }, qcPath);

            // 5. Run studiomdl.exe Compilation if Game is provided or detected
            string? targetGameDir = null;
            if (!string.IsNullOrEmpty(gameNameOrDir))
            {
                var games = SteamDetector.DetectSourceGames();
                var foundGame = games.Find(g => g.Name.Equals(gameNameOrDir, StringComparison.OrdinalIgnoreCase));
                if (foundGame != null)
                {
                    studioMdlPath ??= foundGame.StudioMdlPath;
                    targetGameDir = foundGame.GameDir;
                }
                else if (Directory.Exists(gameNameOrDir))
                {
                    targetGameDir = gameNameOrDir;
                }
            }

            if (!string.IsNullOrEmpty(studioMdlPath) && !string.IsNullOrEmpty(targetGameDir))
            {
                Console.WriteLine($"[*] Invoking studiomdl.exe compiler...");
                var compiler = new StudiomdlCompiler();
                var compileResult = compiler.Compile(studioMdlPath, targetGameDir, qcPath);

                if (compileResult.Success)
                {
                    Console.WriteLine("[+] COMPILATION SUCCESSFUL!");
                    Console.WriteLine(compileResult.OutputLog);
                }
                else
                {
                    Console.WriteLine("[!] Compilation failed or output warnings:");
                    Console.WriteLine(compileResult.ErrorLog);
                    Console.WriteLine(compileResult.OutputLog);
                }
            }
            else
            {
                Console.WriteLine("[+] SMD files and QC script generated successfully!");
                Console.WriteLine($"    QC Path: {qcPath}");
                Console.WriteLine("    You can now compile it using Crowbar or studiomdl.exe.");
            }
        }

        static string? GetArg(string[] args, string flag)
        {
            for (int i = 0; i < args.Length - 1; i++)
            {
                if (args[i].Equals(flag, StringComparison.OrdinalIgnoreCase))
                {
                    return args[i + 1];
                }
            }
            return null;
        }
    }
}
