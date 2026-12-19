using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEngine;

namespace MythicBrawl.Unity.Editor
{
    public static class MythicBuilder
    {
        private const string ScenePath = "Assets/Scenes/MythicBrawl.unity";

        public static void BuildLinux64()
        {
            Build(BuildTarget.StandaloneLinux64, "Build/Linux64", "MythicBrawl.x86_64");
        }

        public static void BuildWindows64()
        {
            Build(BuildTarget.StandaloneWindows64, "Build/Windows64", "MythicBrawl.exe");
        }

        private static void Build(BuildTarget target, string outputDirectory, string executable)
        {
            Directory.CreateDirectory(outputDirectory);
            var options = new BuildPlayerOptions
            {
                scenes = new[] { ScenePath },
                locationPathName = Path.Combine(outputDirectory, executable),
                target = target,
                options = BuildOptions.None
            };

            BuildReport report = BuildPipeline.BuildPlayer(options);
            BuildSummary summary = report.summary;
            if (summary.result == BuildResult.Succeeded)
            {
                Debug.Log("Build succeeded: " + summary.totalSize + " bytes at " + summary.outputPath);
                EditorApplication.Exit(0);
            }
            else
            {
                Debug.LogError("Build failed: " + summary.result);
                EditorApplication.Exit(1);
            }
        }
    }
}
