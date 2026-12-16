using System.Collections.Generic;
using UnityEngine;

namespace MythicBrawl.Unity
{
    public sealed class FighterAvatar : MonoBehaviour
    {
        private Transform body;
        private Material bodyMaterial;
        private Color baseColor;
        private readonly List<Material> materials = new List<Material>();

        public static FighterAvatar Create(int characterId, NativeCharacterInfo character)
        {
            var root = new GameObject("Fighter_" + MythicNative.ReadString(character.Name));
            var avatar = root.AddComponent<FighterAvatar>();
            avatar.Build(characterId, character);
            return avatar;
        }

        private void Build(int characterId, NativeCharacterInfo character)
        {
            baseColor = MythicNative.ToColor(character.PrimaryRgb);
            Color accent = MythicNative.ToColor(character.AccentRgb);
            bodyMaterial = CreateMaterial(baseColor);
            var accentMaterial = CreateMaterial(accent);
            var darkMaterial = CreateMaterial(Color.Lerp(baseColor, Color.black, 0.48f));

            body = CreatePart(PrimitiveType.Capsule, "Body", transform,
                new Vector3(0f, 0.95f, 0f), new Vector3(0.64f, 0.75f, 0.42f), bodyMaterial);
            CreatePart(PrimitiveType.Sphere, "Head", transform,
                new Vector3(0f, 1.86f, 0f), new Vector3(0.44f, 0.44f, 0.4f), bodyMaterial);
            CreatePart(PrimitiveType.Cube, "Sash", transform,
                new Vector3(0f, 0.83f, -0.22f), new Vector3(0.62f, 0.12f, 0.055f), accentMaterial);

            for (int side = -1; side <= 1; side += 2)
            {
                CreatePart(PrimitiveType.Capsule, "Leg", transform,
                    new Vector3(side * 0.19f, 0.35f, 0f), new Vector3(0.2f, 0.4f, 0.22f), darkMaterial);
                CreatePart(PrimitiveType.Capsule, "Arm", transform,
                    new Vector3(side * 0.42f, 1.12f, 0f),
                    new Vector3(0.18f, 0.38f, 0.2f), bodyMaterial);
                CreatePart(PrimitiveType.Sphere, "Shoulder", transform,
                    new Vector3(side * 0.42f, 1.36f, 0f),
                    new Vector3(0.27f, 0.25f, 0.28f), accentMaterial);
                CreatePart(PrimitiveType.Cube, "Eye", transform,
                    new Vector3(side * 0.085f, 1.9f, -0.19f),
                    new Vector3(0.045f, 0.035f, 0.025f), accentMaterial);
            }

            BuildSignature(characterId, accentMaterial, darkMaterial);
        }

        private void BuildSignature(int characterId, Material accent, Material dark)
        {
            switch (characterId)
            {
                case 0:
                case 3:
                    CreatePart(PrimitiveType.Cylinder, "Thunder staff", transform,
                        new Vector3(0.67f, 1.04f, 0f), new Vector3(0.075f, 0.72f, 0.075f), dark)
                        .localRotation = Quaternion.Euler(0f, 0f, -24f);
                    CreatePart(PrimitiveType.Cube, "Staff head", transform,
                        new Vector3(0.92f, 1.6f, 0f), new Vector3(0.42f, 0.15f, 0.16f), accent)
                        .localRotation = Quaternion.Euler(0f, 0f, 28f);
                    break;
                case 1:
                    for (int side = -1; side <= 1; side += 2)
                    {
                        CreatePart(PrimitiveType.Capsule, "Victory horn", transform,
                            new Vector3(side * 0.22f, 2.13f, 0f),
                            new Vector3(0.15f, 0.35f, 0.14f), accent)
                            .localRotation = Quaternion.Euler(0f, 0f, -side * 32f);
                    }
                    break;
                case 2:
                    CreatePart(PrimitiveType.Sphere, "Earthstone", transform,
                        new Vector3(0.52f, 0.86f, -0.1f), new Vector3(0.22f, 0.22f, 0.22f), accent);
                    CreatePart(PrimitiveType.Cylinder, "Earth ring", transform,
                        new Vector3(0f, 0.74f, 0f), new Vector3(0.5f, 0.06f, 0.5f), dark);
                    break;
                case 4:
                    CreatePart(PrimitiveType.Cube, "Iron blade", transform,
                        new Vector3(0.7f, 1.36f, 0f), new Vector3(0.13f, 0.8f, 0.08f), accent)
                        .localRotation = Quaternion.Euler(0f, 0f, -18f);
                    CreatePart(PrimitiveType.Cylinder, "Blade grip", transform,
                        new Vector3(0.57f, 0.94f, 0f), new Vector3(0.1f, 0.2f, 0.1f), dark);
                    break;
                case 5:
                    for (int side = -1; side <= 1; side += 2)
                    {
                        CreatePart(PrimitiveType.Cube, "Wind fan", transform,
                            new Vector3(side * 0.63f, 1.27f, 0f),
                            new Vector3(0.36f, 0.25f, 0.08f), accent)
                            .localRotation = Quaternion.Euler(0f, 0f, -side * 32f);
                    }
                    break;
                case 6:
                    CreatePart(PrimitiveType.Cylinder, "Crossroads staff", transform,
                        new Vector3(0.68f, 1.0f, 0f), new Vector3(0.06f, 0.8f, 0.06f), dark)
                        .localRotation = Quaternion.Euler(0f, 0f, -18f);
                    CreatePart(PrimitiveType.Cube, "Path marker", transform,
                        new Vector3(0.54f, 1.55f, -0.05f), new Vector3(0.27f, 0.27f, 0.1f), accent)
                        .localRotation = Quaternion.Euler(0f, 0f, 45f);
                    break;
                case 7:
                    CreatePart(PrimitiveType.Cylinder, "Renewal staff", transform,
                        new Vector3(0.65f, 0.98f, 0f), new Vector3(0.07f, 0.78f, 0.07f), dark)
                        .localRotation = Quaternion.Euler(0f, 0f, -22f);
                    CreatePart(PrimitiveType.Sphere, "Staff pommel", transform,
                        new Vector3(0.82f, 1.59f, 0f), new Vector3(0.2f, 0.2f, 0.2f), accent);
                    break;
                case 8:
                    CreatePart(PrimitiveType.Sphere, "Forest leaf", transform,
                        new Vector3(0.5f, 1.58f, 0f), new Vector3(0.2f, 0.44f, 0.08f), accent)
                        .localRotation = Quaternion.Euler(0f, 0f, -26f);
                    break;
                case 9:
                    CreatePart(PrimitiveType.Sphere, "Tide orb", transform,
                        new Vector3(0.58f, 1.55f, 0f), new Vector3(0.32f, 0.32f, 0.32f), accent);
                    CreatePart(PrimitiveType.Sphere, "Current bead", transform,
                        new Vector3(-0.49f, 0.86f, -0.12f), new Vector3(0.16f, 0.16f, 0.16f), dark);
                    break;
            }
        }

        public void Apply(NativePlayerSnapshot snapshot)
        {
            transform.position = new Vector3(snapshot.PosXMilli / 1000f,
                snapshot.PosYMilli / 1000f, 0f);
            transform.localScale = new Vector3(snapshot.Facing < 0 ? -1f : 1f, 1f, 1f);

            bool attacking = snapshot.StateId >= 9 && snapshot.StateId <= 17;
            body.localRotation = Quaternion.Euler(0f, 0f, attacking ? -12f : 0f);
            bool inHitstun = snapshot.StateId >= 20 && snapshot.StateId <= 22;
            bodyMaterial.color = inHitstun
                ? Color.Lerp(baseColor, new Color(1f, 0.32f, 0.28f), 0.65f)
                : baseColor;
        }

        private static Transform CreatePart(PrimitiveType type, string partName, Transform parent,
            Vector3 position, Vector3 scale, Material material)
        {
            GameObject part = GameObject.CreatePrimitive(type);
            part.name = partName;
            part.transform.SetParent(parent, false);
            part.transform.localPosition = position;
            part.transform.localScale = scale;
            part.GetComponent<Renderer>().sharedMaterial = material;
            Collider collider = part.GetComponent<Collider>();
            if (collider != null) Destroy(collider);
            return part.transform;
        }

        private static Material CreateMaterial(Color color)
        {
            Shader shader = Shader.Find("Universal Render Pipeline/Lit");
            if (shader == null) shader = Shader.Find("Standard");
            if (shader == null)
            {
                throw new System.InvalidOperationException("No supported Unity lit shader is available.");
            }

            var material = new Material(shader) { color = color };
            materials.Add(material);
            return material;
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
