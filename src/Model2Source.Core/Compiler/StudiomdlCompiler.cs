using System;
using System.Diagnostics;
using System.IO;

namespace Model2Source.Core.Compiler
{
    public class CompileResult
    {
        public bool Success { get; set; }
        public string OutputLog { get; set; } = "";
        public string ErrorLog { get; set; } = "";
        public int ExitCode { get; set; } = -1;
    }

    public class StudiomdlCompiler
    {
        public CompileResult Compile(string studioMdlPath, string gameDir, string qcFilePath)
        {
            var result = new CompileResult();

            if (!File.Exists(studioMdlPath))
            {
                result.Success = false;
                result.ErrorLog = $"studiomdl.exe not found at path: {studioMdlPath}";
                return result;
            }

            if (!File.Exists(qcFilePath))
            {
                result.Success = false;
                result.ErrorLog = $"QC file not found at path: {qcFilePath}";
                return result;
            }

            try
            {
                var psi = new ProcessStartInfo
                {
                    FileName = studioMdlPath,
                    Arguments = $"-game \"{gameDir}\" -nop4 -verify \"{qcFilePath}\"",
                    WorkingDirectory = Path.GetDirectoryName(studioMdlPath),
                    UseShellExecute = false,
                    CreateNoWindow = true,
                    RedirectStandardOutput = true,
                    RedirectStandardError = true
                };

                using var process = new Process { StartInfo = psi };
                process.Start();

                string output = process.StandardOutput.ReadToEnd();
                string error = process.StandardError.ReadToEnd();
                process.WaitForExit();

                result.ExitCode = process.ExitCode;
                result.OutputLog = output;
                result.ErrorLog = error;
                result.Success = (process.ExitCode == 0);

                return result;
            }
            catch (Exception ex)
            {
                result.Success = false;
                result.ErrorLog = $"Exception during compilation: {ex.Message}";
                return result;
            }
        }
    }
}
