using System.IO;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace MythicBrawl.Unity.Editor
{
    public static class MythicProjectSetup
    {
        private const string ScenePath = "Assets/Scenes/MythicBrawl.unity";
        private const string IconPath = "Assets/Art/mythic-brawl-icon.png";

        [MenuItem("Mythic Brawl/Generate Playable Scene")]
        public static void GeneratePlayableScene()
        {
            Directory.CreateDirectory("Assets/Scenes");
            Scene scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene,
                NewSceneMode.Single);
            var controller = new GameObject("Mythic Brawl");
            controller.AddComponent<MythicGameController>();

            if (!EditorSceneManager.SaveScene(scene, ScenePath))
            {
                throw new IOException("Could not save the Mythic Brawl startup scene.");
            }

            EditorBuildSettings.scenes = new[]
            {
                new EditorBuildSettingsScene(ScenePath, true)
            };

            PlayerSettings.companyName = "Mythic Brawl Studio";
            PlayerSettings.productName = "Mythic Brawl";
            PlayerSettings.defaultInterfaceOrientation = UIOrientation.LandscapeLeft;
            PlayerSettings.defaultScreenWidth = 1280;
            PlayerSettings.defaultScreenHeight = 720;
            PlayerSettings.runInBackground = false;
            PlayerSettings.Android.minSdkVersion = AndroidSdkVersions.AndroidApiLevel24;
            PlayerSettings.Android.targetArchitectures = AndroidArchitecture.ARM64;
            SetAndroidIcon();
            EditorSceneManager.OpenScene(ScenePath);
            Debug.Log("Generated the Mythic Brawl scene and Android player settings.");
        }

        [MenuItem("Mythic Brawl/Play Game")]
        public static void PlayGame()
        {
            EditorSceneManager.OpenScene(ScenePath);
            EditorApplication.delayCall += () => EditorApplication.isPlaying = true;
        }

        private static void SetAndroidIcon()
        {
            Texture2D icon = AssetDatabase.LoadAssetAtPath<Texture2D>(IconPath);
            if (icon == null)
            {
                throw new FileNotFoundException("The original Mythic Brawl icon is missing.", IconPath);
            }

            PlayerSettings.SetIconsForTargetGroup(BuildTargetGroup.Android, new[] { icon });
        }
    }
}
