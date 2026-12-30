using System.Diagnostics;
using System.Globalization;
using System.Text.Json;

internal static class Program
{
    private const string ManifestRelativePath = "Manifests/potreby-four-core-fabric.v1.json";
    private static readonly HashSet<string> RequiredLanguages = new(StringComparer.Ordinal)
    {
        "C++20",
        "Reaper",
        "C# / .NET 10",
        "C17 / TensorCompute"
    };

    private sealed record Options(
        bool DryRun,
        bool EmitJson,
        bool SelfTest,
        int Jobs,
        int TimeoutSeconds,
        string? Python,
        string? Root);

    public static async Task<int> Main(string[] args)
    {
        try
        {
            if (args.Contains("--help", StringComparer.Ordinal))
            {
                PrintUsage();
                return 0;
            }

            Options options = ParseOptions(args);
            string root = FindRepositoryRoot(options.Root);
            string manifestPath = Path.Combine(root, ManifestRelativePath);

            if (options.SelfTest)
                return RunSelfTest(manifestPath);

            string python = options.Python ?? FindPythonExecutable();
            string runnerPath = Path.Combine(root, "tools", "polyglot_fabric.py");
            if (!File.Exists(runnerPath))
                throw new FileNotFoundException("The repository Polyglot Fabric runner is missing.", runnerPath);
            if (!File.Exists(manifestPath))
                throw new FileNotFoundException("The four-core lane manifest is missing.", manifestPath);

            var startInfo = new ProcessStartInfo
            {
                FileName = python,
                WorkingDirectory = root,
                UseShellExecute = false,
                RedirectStandardOutput = true,
                RedirectStandardError = true,
                CreateNoWindow = true
            };

            startInfo.ArgumentList.Add("-u");
            startInfo.ArgumentList.Add(runnerPath);
            startInfo.ArgumentList.Add("--manifest");
            startInfo.ArgumentList.Add(ManifestRelativePath);
            startInfo.ArgumentList.Add("--jobs");
            startInfo.ArgumentList.Add(options.Jobs.ToString(CultureInfo.InvariantCulture));
            startInfo.ArgumentList.Add("--timeout");
            startInfo.ArgumentList.Add(options.TimeoutSeconds.ToString(CultureInfo.InvariantCulture));
            startInfo.ArgumentList.Add("--json");
            if (options.DryRun)
                startInfo.ArgumentList.Add("--dry-run");

            using var process = new Process { StartInfo = startInfo };
            using var userCancellation = new CancellationTokenSource();
            ConsoleCancelEventHandler cancelHandler = (_, eventArgs) =>
            {
                eventArgs.Cancel = true;
                userCancellation.Cancel();
            };

            Console.CancelKeyPress += cancelHandler;
            try
            {
                if (!process.Start())
                    throw new InvalidOperationException("Could not start the repository Polyglot Fabric.");

                Task<string> stdoutTask = process.StandardOutput.ReadToEndAsync();
                Task<string> stderrTask = process.StandardError.ReadToEndAsync();

                using var timeout = new CancellationTokenSource(
                    TimeSpan.FromSeconds(options.TimeoutSeconds + 60));
                using var linked = CancellationTokenSource.CreateLinkedTokenSource(
                    userCancellation.Token, timeout.Token);

                try
                {
                    await process.WaitForExitAsync(linked.Token);
                }
                catch (OperationCanceledException)
                {
                    if (!process.HasExited)
                        process.Kill(entireProcessTree: true);

                    await Task.WhenAll(stdoutTask, stderrTask);
                    Console.Error.WriteLine(userCancellation.IsCancellationRequested
                        ? "Four-core execution cancelled."
                        : "Four-core execution exceeded the coordinator timeout.");
                    return userCancellation.IsCancellationRequested ? 130 : 124;
                }

                string stdout = await stdoutTask;
                string stderr = await stderrTask;

                if (!string.IsNullOrWhiteSpace(stderr))
                    Console.Error.WriteLine(stderr.TrimEnd());

                using JsonDocument report = JsonDocument.Parse(stdout);
                JsonElement rootElement = report.RootElement;
                string status = rootElement.GetProperty("status").GetString() ?? "unknown";
                JsonElement lanes = rootElement.GetProperty("lanes");

                bool allLanesPassed = true;
                foreach (JsonElement lane in lanes.EnumerateArray())
                {
                    string laneStatus = lane.GetProperty("status").GetString() ?? "unknown";
                    string expected = options.DryRun ? "planned" : "passed";
                    if (!string.Equals(laneStatus, expected, StringComparison.Ordinal))
                        allLanesPassed = false;
                }

                if (options.EmitJson)
                {
                    Console.WriteLine(JsonSerializer.Serialize(
                        rootElement,
                        new JsonSerializerOptions { WriteIndented = true }));
                }
                else
                {
                    PrintSummary(rootElement, status);
                }

                if (process.ExitCode != 0 || !allLanesPassed)
                {
                    Console.Error.WriteLine(
                        $"Four-core fabric did not complete cleanly (fabric={status}, exit={process.ExitCode}).");
                    return process.ExitCode == 0 ? 1 : process.ExitCode;
                }

                return 0;
            }
            finally
            {
                Console.CancelKeyPress -= cancelHandler;
            }
        }
        catch (Exception error)
        {
            Console.Error.WriteLine($"Potreby Polyglot Host: {error.Message}");
            return 2;
        }
    }

    private static Options ParseOptions(string[] args)
    {
        bool dryRun = false;
        bool emitJson = false;
        bool selfTest = false;
        int jobs = 4;
        int timeoutSeconds = 1800;
        string? python = null;
        string? root = null;

        for (int index = 0; index < args.Length; index++)
        {
            string argument = args[index];
            switch (argument)
            {
                case "--dry-run":
                    dryRun = true;
                    break;
                case "--json":
                    emitJson = true;
                    break;
                case "--self-test":
                    selfTest = true;
                    break;
                case "--jobs":
                    jobs = ParsePositiveInt(NextValue(args, ref index, argument), argument);
                    break;
                case "--timeout":
                    timeoutSeconds = ParsePositiveInt(NextValue(args, ref index, argument), argument);
                    break;
                case "--python":
                    python = NextValue(args, ref index, argument);
                    break;
                case "--root":
                    root = NextValue(args, ref index, argument);
                    break;
                default:
                    throw new ArgumentException($"Unknown argument: {argument}");
            }
        }

        if (jobs > 16)
            throw new ArgumentOutOfRangeException(nameof(jobs), "The fabric supports at most 16 workers.");

        return new Options(dryRun, emitJson, selfTest, jobs, timeoutSeconds, python, root);
    }

    private static string NextValue(string[] args, ref int index, string option)
    {
        index++;
        if (index >= args.Length || args[index].StartsWith("--", StringComparison.Ordinal))
            throw new ArgumentException($"{option} requires a value.");
        return args[index];
    }

    private static int ParsePositiveInt(string value, string option)
    {
        if (!int.TryParse(value, NumberStyles.None, CultureInfo.InvariantCulture, out int result) ||
            result <= 0)
            throw new ArgumentException($"{option} requires a positive integer.");
        return result;
    }

    private static string FindRepositoryRoot(string? requestedRoot)
    {
        if (!string.IsNullOrWhiteSpace(requestedRoot))
        {
            string fullPath = Path.GetFullPath(requestedRoot);
            if (IsRepositoryRoot(fullPath))
                return fullPath;
            throw new DirectoryNotFoundException($"Not a Potreby repository root: {fullPath}");
        }

        string[] startingPaths = [Directory.GetCurrentDirectory(), AppContext.BaseDirectory];
        foreach (string start in startingPaths)
        {
            DirectoryInfo? directory = new(Path.GetFullPath(start));
            while (directory is not null)
            {
                if (IsRepositoryRoot(directory.FullName))
                    return directory.FullName;
                directory = directory.Parent;
            }
        }

        throw new DirectoryNotFoundException(
            "Could not find the Potreby root. Run from the repository or pass --root PATH.");
    }

    private static bool IsRepositoryRoot(string path)
    {
        return File.Exists(Path.Combine(path, "tools", "polyglot_fabric.py")) &&
               File.Exists(Path.Combine(path, ManifestRelativePath));
    }

    private static string FindPythonExecutable()
    {
        string[] candidates = OperatingSystem.IsWindows()
            ? ["python", "python3"]
            : ["python3", "python"];

        foreach (string candidate in candidates)
        {
            if (IsOnPath(candidate))
                return candidate;
        }

        throw new FileNotFoundException(
            "Python was not found on PATH. Install Python 3 or pass --python EXECUTABLE.");
    }

    private static bool IsOnPath(string executable)
    {
        if (Path.IsPathRooted(executable))
            return File.Exists(executable);

        string[] extensions = OperatingSystem.IsWindows()
            ? ["", ".exe", ".cmd", ".bat"]
            : [""];
        string pathValue = Environment.GetEnvironmentVariable("PATH") ?? string.Empty;

        foreach (string directory in pathValue.Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries))
        {
            foreach (string extension in extensions)
            {
                string candidate = Path.Combine(directory, executable + extension);
                if (File.Exists(candidate))
                    return true;
            }
        }

        return false;
    }

    private static int RunSelfTest(string manifestPath)
    {
        using JsonDocument document = JsonDocument.Parse(File.ReadAllText(manifestPath));
        JsonElement root = document.RootElement;

        if (root.GetProperty("schema").GetString() != "vhs.polyglot-fabric.v1")
            throw new InvalidDataException("Unexpected four-core fabric schema.");

        var ids = new HashSet<string>(StringComparer.Ordinal);
        var languages = new HashSet<string>(StringComparer.Ordinal);
        foreach (JsonElement lane in root.GetProperty("lanes").EnumerateArray())
        {
            string id = lane.GetProperty("id").GetString() ?? string.Empty;
            string language = lane.GetProperty("language").GetString() ?? string.Empty;
            if (id.Length == 0 || !ids.Add(id))
                throw new InvalidDataException("Lane IDs must be unique and non-empty.");
            languages.Add(language);
        }

        if (!languages.SetEquals(RequiredLanguages))
            throw new InvalidDataException(
                "The profile must contain exactly C++20, Reaper, C#/.NET 10 and C17/TensorCompute lanes.");

        Console.WriteLine("POTREBY_FOUR_CORE_POLYGLOT_HOST_V1:PASS");
        Console.WriteLine($"Validated {ids.Count} lanes across {languages.Count} technology cores.");
        return 0;
    }

    private static void PrintSummary(JsonElement report, string status)
    {
        Console.WriteLine($"Potreby Four-Core Polyglot Fabric · {status.ToUpperInvariant()}");
        foreach (JsonElement lane in report.GetProperty("lanes").EnumerateArray())
        {
            string id = lane.GetProperty("id").GetString() ?? "unknown";
            string language = lane.GetProperty("language").GetString() ?? "unknown";
            string laneStatus = lane.GetProperty("status").GetString() ?? "unknown";
            double duration = lane.TryGetProperty("duration_seconds", out JsonElement durationValue)
                ? durationValue.GetDouble()
                : 0.0;
            Console.WriteLine($"[{laneStatus.ToUpperInvariant(),8}] {language} · {id} · {duration:F2}s");

            if (lane.TryGetProperty("reason", out JsonElement reason))
                Console.WriteLine($"  {reason.GetString()}");
        }

        double wallSeconds = report.GetProperty("wall_seconds").GetDouble();
        int workers = report.GetProperty("parallel_workers").GetInt32();
        Console.WriteLine($"Wall time: {wallSeconds:F2}s · parallel workers: {workers}");
    }

    private static void PrintUsage()
    {
        Console.WriteLine("""
            Potreby Polyglot Host

            --self-test          Validate the four-core manifest without launching workers.
            --dry-run            Validate and print the four-core execution plan.
            --jobs N             Maximum concurrent fabric workers (default: 4, max: 16).
            --timeout N          Per-lane timeout in seconds (default: 1800).
            --python PATH        Python executable used to launch the repository fabric.
            --root PATH          Potreby repository root.
            --json               Emit the versioned JSON fabric report.
            """);
    }
}
