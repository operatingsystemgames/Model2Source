using System;
using System.IO;
using System.Windows;
using System.Windows.Controls;
using Microsoft.Win32;
using Model2Source.Core.Compiler;
using Model2Source.Core.Exporter;
using Model2Source.Core.Importer;
using Model2Source.Core.Materials;
using Model2Source.Core.QC;
using Model2Source.Core.Steam;

namespace Model2Source.Gui
{
    public partial class MainWindow : Window
    {
        private string? _detectedStudioMdl;
        private string? _detectedGameDir;

        public MainWindow()
        {
            InitializeComponent();
            ScanSteamGames();
        }

        private void Log(string message)
        {
            TxtLog.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
            TxtLog.ScrollToEnd();
        }

        private void ScanSteamGames()
        {
            Log("Scanning Steam for installed Source Engine games...");
            try
            {
                CbGames.Items.Clear();
                var games = SteamDetector.DetectSourceGames();

                if (games.Count == 0)
                {
                    Log("No Source games automatically detected.");
                    CbGames.Items.Add("None Detected (Specify StudioMDL manually)");
                }
                else
                {
                    foreach (var g in games)
                    {
                        CbGames.Items.Add(new ComboBoxItem
                        {
                            Content = g.Name,
                            Tag = g
                        });
                    }
                    Log($"Found {games.Count} Source Engine games.");
                }

                CbGames.SelectedIndex = 0;
            }
            catch (Exception ex)
            {
                Log($"Error scanning games: {ex.Message}");
            }
        }

        private void BtnScan_Click(object sender, RoutedEventArgs e)
        {
            ScanSteamGames();
        }

        private void BtnBrowseInput_Click(object sender, RoutedEventArgs e)
        {
            var ofd = new OpenFileDialog
            {
                Filter = "3D Model Files|*.fbx;*.gltf;*.glb;*.obj;*.dae;*.blend|All Files|*.*"
            };

            if (ofd.ShowDialog() == true)
            {
                TxtInputFile.Text = ofd.FileName;
                Log($"Selected input model: {ofd.FileName}");

                // Auto-fill output directory
                if (string.IsNullOrEmpty(TxtOutputDir.Text))
                {
                    TxtOutputDir.Text = Path.Combine(Path.GetDirectoryName(ofd.FileName) ?? "", "Model2Source_Output");
                    Log($"Defaulted output folder: {TxtOutputDir.Text}");
                }
            }
        }

        private void BtnBrowseOutput_Click(object sender, RoutedEventArgs e)
        {
            // Simple folder dialog fallback using SaveFileDialog hack for folder path selection on WPF
            var dialog = new SaveFileDialog
            {
                Title = "Select Output Folder",
                Filter = "Directory|Directory",
                FileName = "Select Folder Here"
            };

            if (dialog.ShowDialog() == true)
            {
                string path = Path.GetDirectoryName(dialog.FileName) ?? "";
                if (Directory.Exists(path))
                {
                    TxtOutputDir.Text = path;
                    Log($"Selected output folder: {path}");
                }
            }
        }

        private void BtnBrowseStudioMdl_Click(object sender, RoutedEventArgs e)
        {
            var ofd = new OpenFileDialog
            {
                Filter = "studiomdl.exe|studiomdl.exe|Executables|*.exe"
            };

            if (ofd.ShowDialog() == true)
            {
                TxtStudioMdl.Text = ofd.FileName;
                Log($"Overridden studiomdl: {ofd.FileName}");
            }
        }

        private void BtnBrowseVtfCmd_Click(object sender, RoutedEventArgs e)
        {
            var ofd = new OpenFileDialog
            {
                Filter = "VTFCmd.exe|VTFCmd.exe|Executables|*.exe"
            };

            if (ofd.ShowDialog() == true)
            {
                TxtVtfCmd.Text = ofd.FileName;
                Log($"Set VTFCmd path: {ofd.FileName}");
            }
        }

        private void CbGames_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (CbGames.SelectedItem is ComboBoxItem item && item.Tag is SourceGameInfo g)
            {
                _detectedStudioMdl = g.StudioMdlPath;
                _detectedGameDir = g.GameDir;
                TxtStudioMdl.Text = g.StudioMdlPath;
                Log($"Selected target game: {g.Name}");
            }
            else
            {
                _detectedStudioMdl = null;
                _detectedGameDir = null;
            }
        }

        private void BtnCompile_Click(object sender, RoutedEventArgs e)
        {
            string inputPath = TxtInputFile.Text;
            string outputDir = TxtOutputDir.Text;
            string studioMdl = TxtStudioMdl.Text;
            string vtfCmd = TxtVtfCmd.Text;

            if (string.IsNullOrEmpty(inputPath) || !File.Exists(inputPath))
            {
                MessageBox.Show("Please select a valid input model first.", "Validation Error", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            if (string.IsNullOrEmpty(outputDir))
            {
                MessageBox.Show("Please select or specify an output folder.", "Validation Error", MessageBoxButton.OK, MessageBoxImage.Warning);
                return;
            }

            float scale = 1.0f;
            float.TryParse(TxtScale.Text, out scale);

            try
            {
                Log($"Starting conversion pipeline for {Path.GetFileName(inputPath)}...");
                Directory.CreateDirectory(outputDir);

                // 1. Import Model
                var importer = new ModelImporter();
                var modelScene = importer.Import(inputPath, new ModelImporterOptions
                {
                    ScaleFactor = scale,
                    SwapUpAxis = true
                });

                Log($"Successfully imported model! Meshes: {modelScene.Meshes.Count}, Bones: {modelScene.Bones.Count}");
                string modelName = modelScene.Name;

                // 2. Export Reference SMD
                string refSmdPath = Path.Combine(outputDir, $"{modelName}_ref.smd");
                Log($"Writing Reference SMD: {Path.GetFileName(refSmdPath)}");
                var smdWriter = new SmdWriter();
                smdWriter.WriteSmd(modelScene, refSmdPath, isPhysMesh: false);

                // 3. Export Physics SMD
                string physSmdPath = Path.Combine(outputDir, $"{modelName}_phys.smd");
                Log($"Writing Physics SMD: {Path.GetFileName(physSmdPath)}");
                smdWriter.WriteSmd(modelScene, physSmdPath, isPhysMesh: true);

                // 4. Generate Materials
                var matPipeline = new MaterialPipeline(vtfCmd);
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
                            Log($"Generated Material: {tri.MaterialName}.vmt");
                        }
                    }
                }

                // 5. Generate QC compile script
                string qcPath = Path.Combine(outputDir, $"{modelName}.qc");
                Log($"Writing compilation script: {Path.GetFileName(qcPath)}");
                var qcGen = new QcGenerator();
                qcGen.SaveQc(new QcOptions
                {
                    ModelName = $"custom/{modelName}.mdl",
                    ReferenceSmd = Path.GetFileName(refSmdPath),
                    PhysicsSmd = Path.GetFileName(physSmdPath),
                    MaterialPath = $"models/custom/{modelName}/",
                    SurfaceProp = "metal",
                    Scale = 1.0f,
                    StaticProp = ChkStaticProp.IsChecked == true
                }, qcPath);

                // 6. Invoke studiomdl compilation
                string? finalGameDir = _detectedGameDir;
                if (string.IsNullOrEmpty(finalGameDir) && CbGames.SelectedItem is ComboBoxItem cbi && cbi.Tag is SourceGameInfo sgi)
                {
                    finalGameDir = sgi.GameDir;
                }

                if (File.Exists(studioMdl) && !string.IsNullOrEmpty(finalGameDir))
                {
                    Log("Invoking studiomdl.exe compiler...");
                    var compiler = new StudiomdlCompiler();
                    var result = compiler.Compile(studioMdl, finalGameDir, qcPath);

                    if (result.Success)
                    {
                        Log("[+] COMPILATION SUCCESSFUL!");
                        Log(result.OutputLog);
                        MessageBox.Show("Model Compiled Successfully!", "Success", MessageBoxButton.OK, MessageBoxImage.Information);
                    }
                    else
                    {
                        Log("[!] Compilation failed. Review logs:");
                        Log(result.ErrorLog);
                        Log(result.OutputLog);
                        MessageBox.Show("studiomdl compiler returned failure. Check console log for details.", "Compilation Failed", MessageBoxButton.OK, MessageBoxImage.Error);
                    }
                }
                else
                {
                    Log("[+] Generation complete! QC and SMD files generated successfully.");
                    MessageBox.Show("Assets exported successfully!\nNow you can compile them using Crowbar.", "Success", MessageBoxButton.OK, MessageBoxImage.Information);
                }
            }
            catch (Exception ex)
            {
                Log($"[!] Pipeline error: {ex.Message}");
                MessageBox.Show($"An error occurred:\n{ex.Message}", "Error", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }
    }
}
