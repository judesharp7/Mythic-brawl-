using UnityEngine;

namespace MythicBrawl.Unity
{
    public sealed class MythicStageView : MonoBehaviour
    {
        private readonly System.Collections.Generic.List<Material> materials =
            new System.Collections.Generic.List<Material>();

        public static MythicStageView Create(int stageId)
        {
            var root = new GameObject("Mythic Stage");
            var view = root.AddComponent<MythicStageView>();
            view.Build(stageId);
            return view;
        }

        private void Build(int stageId)
        {
            NativeStageInfo stage = MythicNative.GetStage(stageId);
            Color sky = MythicNative.ToColor(stage.SkyTopRgb);
            Color skyLow = MythicNative.ToColor(stage.SkyBottomRgb);
            Color ground = MythicNative.ToColor(stage.GroundRgb);
            Color accent = MythicNative.ToColor(stage.AccentRgb);

            RenderSettings.ambientLight = Color.Lerp(sky, skyLow, 0.45f);
            CreatePart(PrimitiveType.Cube, "Arena floor", transform,
                new Vector3(0f, -0.18f, 0.2f), new Vector3(13f, 0.36f, 4f), ground);
            CreatePart(PrimitiveType.Cube, "Horizon", transform,
                new Vector3(0f, 2.2f, 2.7f), new Vector3(16f, 5f, 0.3f), skyLow);
            CreatePart(PrimitiveType.Cube, "Stage line", transform,
                new Vector3(0f, 0.03f, -0.08f), new Vector3(13f, 0.045f, 3.8f), accent);

            for (int i = 0; i < 6; ++i)
            {
                float x = -6.1f + i * 2.44f;
                float height = 1.15f + ((i + stageId) % 3) * 0.32f;
                CreatePart(PrimitiveType.Cube, "Carved horizon pillar", transform,
                    new Vector3(x, 0.48f + height * 0.5f, 2.18f),
                    new Vector3(0.35f, height, 0.28f),
                    Color.Lerp(ground, accent, 0.18f));
                CreatePart(PrimitiveType.Cube, "Pillar inlay", transform,
                    new Vector3(x, 0.58f + height * 0.5f, 2f),
                    new Vector3(0.08f, height * 0.62f, 0.035f), accent);
            }

            for (int line = 0; line < 5; ++line)
            {
                CreatePart(PrimitiveType.Cube, "Horizon motif", transform,
                    new Vector3(0f, 0.62f + line * 0.22f, 2.42f),
                    new Vector3(13f - line * 0.85f, 0.025f, 0.04f),
                    new Color(accent.r, accent.g, accent.b, 0.5f));
            }

            GameObject cameraObject = new GameObject("Fight Camera");
            cameraObject.transform.SetParent(transform, false);
            cameraObject.transform.position = new Vector3(0f, 3.25f, -13f);
            cameraObject.transform.rotation = Quaternion.LookRotation(
                new Vector3(0f, 1.1f, 0f) - cameraObject.transform.position);
            Camera camera = cameraObject.AddComponent<Camera>();
            camera.orthographic = true;
            camera.orthographicSize = 4.25f;
            camera.nearClipPlane = 0.1f;
            camera.farClipPlane = 40f;
            camera.backgroundColor = sky;
            camera.allowHDR = false;
            camera.allowMSAA = false;

            GameObject lightObject = new GameObject("Arena Light");
            lightObject.transform.SetParent(transform, false);
            lightObject.transform.rotation = Quaternion.Euler(38f, -28f, 0f);
            Light light = lightObject.AddComponent<Light>();
            light.type = LightType.Directional;
            light.intensity = 1.15f;
            light.shadows = LightShadows.None;
        }

        private void CreatePart(PrimitiveType type, string partName, Transform parent,
            Vector3 position, Vector3 scale, Color color)
        {
            GameObject part = GameObject.CreatePrimitive(type);
            part.name = partName;
            part.transform.SetParent(parent, false);
            part.transform.localPosition = position;
            part.transform.localScale = scale;
            Shader shader = Shader.Find("Universal Render Pipeline/Lit");
            if (shader == null) shader = Shader.Find("Standard");
            if (shader == null)
            {
                throw new System.InvalidOperationException("No supported Unity lit shader is available.");
            }

            var material = new Material(shader) { color = color };
            materials.Add(material);
            part.GetComponent<Renderer>().sharedMaterial = material;
            Component collider = part.GetComponent("Collider");
            if (collider != null) Destroy(collider);
        }

        private void OnDestroy()
        {
            foreach (Material material in materials)
            {
                if (material != null) Destroy(material);
            }
        }
    }
}
