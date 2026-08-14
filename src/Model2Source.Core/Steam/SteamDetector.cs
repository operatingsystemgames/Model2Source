using System;
using System.Collections.Generic;
using System.IO;
using Microsoft.Win32;

namespace Model2Source.Core.Steam
{
    public class SourceGameInfo
    {
        public string Name { get; set; } = "Game";
        public string GameDir { get; set; } = ""; // Directory containing gameinfo.txt
        public string StudioMdlPath { get; set; } = ""; // Path to studiomdl.exe
    }

    public class SteamDetector
    {
        public static string? GetSteamPath()
        {
            if (OperatingSystem.IsWindows())
            {
                using var key = Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam");
                if (key != null)
                {
                    var val = key.GetValue("SteamPath") as string;
                    if (!string.IsNullOrEmpty(val) && Directory.Exists(val))
                    {
                        return val;
                    }
                }

                // Fallback default path
                var defaultPath = @"C:\Program Files (x86)\Steam";
                if (Directory.Exists(defaultPath)) return defaultPath;
            }

            return null;
        }

        public static List<SourceGameInfo> DetectSourceGames()
        {
            var results = new List<SourceGameInfo>();
            var steamPath = GetSteamPath();
            if (string.IsNullOrEmpty(steamPath)) return results;

            var libraryFolders = new List<string> { steamPath };

            // Read libraryfolders.vdf
            var libVdf = Path.Combine(steamPath, "steamapps", "libraryfolders.vdf");
            if (File.Exists(libVdf))
            {
                var lines = File.ReadAllLines(libVdf);
                foreach (var line in lines)
                {
                    if (line.Contains("\"path\""))
                    {
                        var parts = line.Split('"');
                        if (parts.Length >= 4)
                        {
                            var path = parts[3].Replace(@"\\", @"\");
                            if (Directory.Exists(path) && !libraryFolders.Contains(path))
                            {
                                libraryFolders.Add(path);
                            }
                        }
                    }
                }
            }

            // Known games
            var knownGames = new (string name, string relativePath, string gameFolder)[]
            {
                ("Garry's Mod", @"steamapps\common\GarrysMod", "garrysmod"),
                ("Counter-Strike: Source", @"steamapps\common\Counter-Strike Source", "cstrike"),
                ("Team Fortress 2", @"steamapps\common\Team Fortress 2", "tf"),
                ("Half-Life 2", @"steamapps\common\Half-Life 2", "hl2")
            };

            foreach (var lib in libraryFolders)
            {
                foreach (var game in knownGames)
                {
                    var gameRoot = Path.Combine(lib, game.relativePath);
                    var studioMdl = Path.Combine(gameRoot, "bin", "studiomdl.exe");
                    var gameDir = Path.Combine(gameRoot, game.gameFolder);

                    if (File.Exists(studioMdl) && Directory.Exists(gameDir) && File.Exists(Path.Combine(gameDir, "gameinfo.txt")))
                    {
                        results.Add(new SourceGameInfo
                        {
                            Name = game.name,
                            GameDir = gameDir,
                            StudioMdlPath = studioMdl
                        });
                    }
                }
            }

            return results;
        }
    }
}
