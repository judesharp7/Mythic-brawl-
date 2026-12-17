using System;
using System.Text;
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace MythicBrawl.Unity
{
    public sealed class MythicGameController : MonoBehaviour
    {
        private const float SimulationStepSeconds = 1f / 60f;
        private const int MaxCatchUpSteps = 4;
        private const ushort Up = 1 << 0;
        private const ushort Down = 1 << 1;
        private const ushort Left = 1 << 2;
        private const ushort Right = 1 << 3;
        private const ushort Light = 1 << 4;
        private const ushort Medium = 1 << 5;
        private const ushort Heavy = 1 << 6;
        private const ushort Special = 1 << 7;
        private const ushort Throw = 1 << 8;
        private const ushort Block = 1 << 9;

        private int characterCount;
        private int stageCount;
        private int playerOneCharacter;
        private int playerTwoCharacter = 3;
        private int stageId = 1;
        private float simulationAccumulator;
        private bool matchActive;

        private FighterAvatar playerOneView;
        private FighterAvatar playerTwoView;
        private MythicStageView stageView;

        private GameObject selectionPanel;
        private GameObject matchHud;
        private GameObject touchControls;
        private Text playerOneCard;
        private Text playerTwoCard;
        private Text stageLabel;
        private Text timerLabel;
        private Text scoreLabel;
        private Text playerOneName;
        private Text playerTwoName;
        private Text playerOneMeter;
        private Text playerTwoMeter;
        private Text playerOneMechanic;
        private Text playerTwoMechanic;
        private Image playerOneHealth;
        private Image playerTwoHealth;
        private Text gameMessage;
        private string playerOneDisplayName;
        private string playerTwoDisplayName;
        private string playerOnePowerName;
        private string playerTwoPowerName;

        private void Awake()
        {
            Application.targetFrameRate = 30;
            QualitySettings.vSyncCount = 0;
            QualitySettings.antiAliasing = 0;
            QualitySettings.shadowDistance = 0f;
            QualitySettings.pixelLightCount = 1;
            Application.backgroundLoadingPriority = ThreadPriority.Low;

            try
            {
                characterCount = MythicNative.CharacterCount;
                stageCount = MythicNative.StageCount;
                if (characterCount < 1 || stageCount < 1)
                {
                    throw new InvalidOperationException("The native roster or stage catalogue is empty.");
                }
            }
            catch (DllNotFoundException error)
            {
                Debug.LogError("Mythic Brawl native plugin is missing. Build it with scripts/build-unity-android-plugin.sh before running on Android. " + error.Message);
                enabled = false;
                return;
            }
            catch (EntryPointNotFoundException error)
            {
                Debug.LogError("Mythic Brawl native plugin does not expose the expected C ABI. Rebuild the plugin. " + error.Message);
                enabled = false;
                return;
            }

            EnsureEventSystem();
            BuildWorld();
            BuildInterface();
            RefreshSelection();
        }

        private void Update()
        {
            if (!matchActive) return;

            ushort input = (ushort)(MythicInput.HeldButtons | ReadKeyboard());
            simulationAccumulator = Mathf.Min(simulationAccumulator + Time.unscaledDeltaTime,
                SimulationStepSeconds * MaxCatchUpSteps);

            int steps = 0;
            while (simulationAccumulator >= SimulationStepSeconds && steps < MaxCatchUpSteps)
            {
                MythicNative.Step((ushort)input);
                simulationAccumulator -= SimulationStepSeconds;
                ++steps;
            }

            RefreshMatch();
        }

        private void OnApplicationFocus(bool hasFocus)
        {
            if (!hasFocus) MythicInput.Clear();
        }

        private void BuildWorld()
        {
            stageView = MythicStageView.Create(stageId);
            playerOneView = FighterAvatar.Create(playerOneCharacter,
                MythicNative.GetCharacter(playerOneCharacter));
            playerTwoView = FighterAvatar.Create(playerTwoCharacter,
                MythicNative.GetCharacter(playerTwoCharacter));
        }

        private void BuildInterface()
        {
            var canvasObject = new GameObject("Mythic UI", typeof(RectTransform), typeof(Canvas),
                typeof(CanvasScaler), typeof(GraphicRaycaster));
            Canvas canvas = canvasObject.GetComponent<Canvas>();
            canvas.renderMode = RenderMode.ScreenSpaceOverlay;
            CanvasScaler scaler = canvasObject.GetComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1920f, 1080f);
            scaler.matchWidthOrHeight = 0.5f;

            BuildSelectionPanel(canvas.transform);
            BuildHud(canvas.transform);
            BuildTouchControls(canvas.transform);
        }

        private void BuildSelectionPanel(Transform parent)
        {
            selectionPanel = CreatePanel(parent, "Fighter select", new Color(0.035f, 0.05f, 0.09f, 0.86f),
                new Vector2(0.13f, 0.46f), new Vector2(0.87f, 0.96f)).gameObject;
            CreateText(selectionPanel.transform, "Title", "MYTHIC BRAWL",
                new Vector2(0.18f, 0.83f), new Vector2(0.82f, 0.98f), 38, new Color(1f, 0.82f, 0.48f));
            CreateText(selectionPanel.transform, "Sub-title",
                "GODS OF THE ANVIL & THUNDER  |  ORIGINAL 2.5D FIGHTER",
                new Vector2(0.18f, 0.77f), new Vector2(0.82f, 0.85f), 17, Color.white);

            playerOneCard = CreateText(selectionPanel.transform, "Player one roster",
                string.Empty, new Vector2(0.08f, 0.23f), new Vector2(0.48f, 0.74f), 17, Color.white);
            playerTwoCard = CreateText(selectionPanel.transform, "Sparring roster",
                string.Empty, new Vector2(0.52f, 0.23f), new Vector2(0.92f, 0.74f), 17, Color.white);

            CreateButton(selectionPanel.transform, "P1  <  PREV",
                new Vector2(0.08f, 0.12f), new Vector2(0.25f, 0.22f),
                () => CycleCharacter(true, -1), 18);
            CreateButton(selectionPanel.transform, "NEXT  >",
                new Vector2(0.31f, 0.12f), new Vector2(0.48f, 0.22f),
                () => CycleCharacter(true, 1), 18);
            CreateButton(selectionPanel.transform, "CPU  <  PREV",
                new Vector2(0.52f, 0.12f), new Vector2(0.69f, 0.22f),
                () => CycleCharacter(false, -1), 18);
            CreateButton(selectionPanel.transform, "NEXT  >",
                new Vector2(0.73f, 0.12f), new Vector2(0.90f, 0.22f),
                () => CycleCharacter(false, 1), 18);

            stageLabel = CreateText(selectionPanel.transform, "Stage",
                string.Empty, new Vector2(0.14f, 0.015f), new Vector2(0.57f, 0.105f), 18, Color.white);
            CreateButton(selectionPanel.transform, "< STAGE",
                new Vector2(0.02f, 0.015f), new Vector2(0.14f, 0.105f),
                () => CycleStage(-1), 15);
            CreateButton(selectionPanel.transform, "STAGE >",
                new Vector2(0.57f, 0.015f), new Vector2(0.70f, 0.105f),
                () => CycleStage(1), 15);
            CreateButton(selectionPanel.transform, "START FIGHT",
                new Vector2(0.73f, 0.015f), new Vector2(0.98f, 0.105f),
                StartFight, 20, new Color(0.63f, 0.23f, 0.14f));
        }

        private void BuildHud(Transform parent)
        {
            matchHud = CreatePanel(parent, "Match HUD", new Color(0f, 0f, 0f, 0f),
                new Vector2(0f, 0.82f), new Vector2(1f, 1f)).gameObject;
            playerOneName = CreateText(matchHud.transform, "P1 name", string.Empty,
                new Vector2(0.04f, 0.70f), new Vector2(0.43f, 0.97f), 25, Color.white,
                TextAnchor.MiddleLeft);
            playerTwoName = CreateText(matchHud.transform, "P2 name", string.Empty,
                new Vector2(0.57f, 0.70f), new Vector2(0.96f, 0.97f), 25, Color.white,
                TextAnchor.MiddleRight);
            playerOneHealth = CreateHealthBar(matchHud.transform, new Vector2(0.04f, 0.45f),
                new Vector2(0.45f, 0.68f), new Color(0.9f, 0.29f, 0.22f));
            playerTwoHealth = CreateHealthBar(matchHud.transform, new Vector2(0.55f, 0.45f),
                new Vector2(0.96f, 0.68f), new Color(0.95f, 0.65f, 0.24f));
            timerLabel = CreateText(matchHud.transform, "Timer", "99",
                new Vector2(0.46f, 0.40f), new Vector2(0.54f, 0.76f), 28, Color.white);
            scoreLabel = CreateText(matchHud.transform, "Round score", string.Empty,
                new Vector2(0.46f, 0.18f), new Vector2(0.54f, 0.40f), 14, Color.white);
            playerOneMeter = CreateText(matchHud.transform, "P1 meter", string.Empty,
                new Vector2(0.04f, 0.12f), new Vector2(0.44f, 0.38f), 15,
                new Color(0.58f, 0.86f, 1f), TextAnchor.MiddleLeft);
            playerTwoMeter = CreateText(matchHud.transform, "P2 meter", string.Empty,
                new Vector2(0.56f, 0.12f), new Vector2(0.96f, 0.38f), 15,
                new Color(0.58f, 0.86f, 1f), TextAnchor.MiddleRight);
            playerOneMechanic = CreateText(matchHud.transform, "P1 power", string.Empty,
                new Vector2(0.04f, -0.07f), new Vector2(0.45f, 0.12f), 13, Color.white,
                TextAnchor.MiddleLeft);
            playerTwoMechanic = CreateText(matchHud.transform, "P2 power", string.Empty,
                new Vector2(0.55f, -0.07f), new Vector2(0.96f, 0.12f), 13, Color.white,
                TextAnchor.MiddleRight);
            gameMessage = CreateText(matchHud.transform, "State message", string.Empty,
                new Vector2(0.3f, -0.55f), new Vector2(0.7f, -0.08f), 22, Color.white);
            CreateButton(matchHud.transform, "ROSTER",
                new Vector2(0.45f, 0.015f), new Vector2(0.55f, 0.15f),
                ReturnToSelect, 13, new Color(0.19f, 0.23f, 0.3f, 0.95f));
            matchHud.SetActive(false);
        }

        private void BuildTouchControls(Transform parent)
        {
            touchControls = new GameObject("Touch controls", typeof(RectTransform));
            touchControls.transform.SetParent(parent, false);
            RectTransform root = touchControls.GetComponent<RectTransform>();
            Stretch(root, Vector2.zero, Vector2.one);

            CreateButton(touchControls.transform, "LEFT", new Vector2(0.025f, 0.075f),
                new Vector2(0.105f, 0.19f), null, 15, new Color(0.12f, 0.22f, 0.35f), Left);
            CreateButton(touchControls.transform, "RIGHT", new Vector2(0.145f, 0.075f),
                new Vector2(0.225f, 0.19f), null, 15, new Color(0.12f, 0.22f, 0.35f), Right);
            CreateButton(touchControls.transform, "UP", new Vector2(0.085f, 0.17f),
                new Vector2(0.165f, 0.285f), null, 15, new Color(0.12f, 0.22f, 0.35f), Up);
            CreateButton(touchControls.transform, "DOWN", new Vector2(0.085f, 0.005f),
                new Vector2(0.165f, 0.12f), null, 13, new Color(0.12f, 0.22f, 0.35f), Down);

            CreateButton(touchControls.transform, "L", new Vector2(0.70f, 0.14f),
                new Vector2(0.78f, 0.26f), null, 22, new Color(0.32f, 0.25f, 0.18f), Light);
            CreateButton(touchControls.transform, "M", new Vector2(0.80f, 0.22f),
                new Vector2(0.88f, 0.34f), null, 22, new Color(0.44f, 0.29f, 0.17f), Medium);
            CreateButton(touchControls.transform, "H", new Vector2(0.90f, 0.14f),
                new Vector2(0.98f, 0.26f), null, 22, new Color(0.56f, 0.25f, 0.17f), Heavy);
            CreateButton(touchControls.transform, "S", new Vector2(0.80f, 0.07f),
                new Vector2(0.88f, 0.19f), null, 22, new Color(0.30f, 0.25f, 0.48f), Special);
            CreateButton(touchControls.transform, "T", new Vector2(0.90f, 0.04f),
                new Vector2(0.98f, 0.14f), null, 18, new Color(0.38f, 0.28f, 0.2f), Throw);
            CreateButton(touchControls.transform, "B", new Vector2(0.70f, 0.04f),
                new Vector2(0.78f, 0.14f), null, 18, new Color(0.18f, 0.38f, 0.43f), Block);
            touchControls.SetActive(false);
        }

        private void CycleCharacter(bool playerOne, int direction)
        {
            if (playerOne)
                playerOneCharacter = Wrap(playerOneCharacter + direction, characterCount);
            else
                playerTwoCharacter = Wrap(playerTwoCharacter + direction, characterCount);
            RefreshSelection();
        }

        private void CycleStage(int direction)
        {
            stageId = Wrap(stageId + direction, stageCount);
            if (stageView != null)
            {
                stageView.gameObject.SetActive(false);
                Destroy(stageView.gameObject);
            }
            stageView = MythicStageView.Create(stageId);
            RefreshSelection();
        }

        private void RefreshSelection()
        {
            playerOneCard.text = FormatCharacterCard(playerOneCharacter);
            playerTwoCard.text = FormatCharacterCard(playerTwoCharacter);
            NativeStageInfo stage = MythicNative.GetStage(stageId);
            stageLabel.text = "ARENA  |  " + MythicNative.ReadString(stage.Name) +
                              "\n" + MythicNative.ReadString(stage.Subtitle);

            ReplaceAvatar(ref playerOneView, playerOneCharacter);
            ReplaceAvatar(ref playerTwoView, playerTwoCharacter);
            playerOneView.transform.position = new Vector3(-2f, 0f, 0f);
            playerTwoView.transform.position = new Vector3(2f, 0f, 0f);
            playerOneDisplayName = MythicNative.ReadString(
                MythicNative.GetCharacter(playerOneCharacter).Name);
            playerTwoDisplayName = MythicNative.ReadString(
                MythicNative.GetCharacter(playerTwoCharacter).Name);
            playerOnePowerName = MythicNative.ReadString(
                MythicNative.GetCharacter(playerOneCharacter).MechanicName);
            playerTwoPowerName = MythicNative.ReadString(
                MythicNative.GetCharacter(playerTwoCharacter).MechanicName);
        }

        private string FormatCharacterCard(int characterId)
        {
            NativeCharacterInfo character = MythicNative.GetCharacter(characterId);
            var text = new StringBuilder();
            text.Append(MythicNative.ReadString(character.Name)).Append(" — ")
                .AppendLine(MythicNative.ReadString(character.Title));
            text.Append(MythicNative.ReadString(character.Tradition)).Append("  |  ")
                .AppendLine(MythicNative.ReadString(character.Archetype));
            text.Append("POWER  ").AppendLine(MythicNative.ReadString(character.MechanicName));
            text.Append("HP ").Append(character.MaxHealth / 100).Append("   WALK ")
                .Append(character.WalkForwardSpeed).AppendLine();
            text.AppendLine("TECHNIQUES");
            int[] slots = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
            foreach (int slot in slots)
            {
                NativeMoveInfo move = MythicNative.GetMove(characterId, slot);
                text.Append(MythicNative.ReadString(move.Name));
                if (move.MeterCost > 0) text.Append("  [").Append(move.MeterCost).Append("]");
                text.Append("   ");
                if (slot == 4 || slot == 9) text.AppendLine();
            }
            return text.ToString();
        }

        private void ReplaceAvatar(ref FighterAvatar avatar, int characterId)
        {
            if (avatar != null)
            {
                avatar.gameObject.SetActive(false);
                Destroy(avatar.gameObject);
            }
            avatar = FighterAvatar.Create(characterId, MythicNative.GetCharacter(characterId));
        }

        private void StartFight()
        {
            MythicNative.InitializeMatch(playerOneCharacter, playerTwoCharacter, stageId,
                unchecked((uint)DateTime.UtcNow.Ticks));
            matchActive = true;
            simulationAccumulator = 0f;
            selectionPanel.SetActive(false);
            matchHud.SetActive(true);
            touchControls.SetActive(true);
            MythicInput.Clear();
            RefreshMatch();
        }

        private void ReturnToSelect()
        {
            matchActive = false;
            MythicInput.Clear();
            matchHud.SetActive(false);
            touchControls.SetActive(false);
            selectionPanel.SetActive(true);
            RefreshSelection();
        }

        private void RefreshMatch()
        {
            NativePlayerSnapshot first = MythicNative.GetPlayer(0);
            NativePlayerSnapshot second = MythicNative.GetPlayer(1);
            NativeMatchSnapshot match = MythicNative.GetMatch();

            playerOneView.Apply(first);
            playerTwoView.Apply(second);
            playerOneName.text = playerOneDisplayName;
            playerTwoName.text = "CPU  |  " + playerTwoDisplayName;
            playerOneHealth.fillAmount = first.MaxHp > 0
                ? Mathf.Clamp01((float)first.Hp / first.MaxHp) : 0f;
            playerTwoHealth.fillAmount = second.MaxHp > 0
                ? Mathf.Clamp01((float)second.Hp / second.MaxHp) : 0f;
            playerOneMeter.text = FormatMeter(first.Meter) + "   " +
                playerOnePowerName + ": " + first.MechanicValue;
            playerTwoMeter.text = FormatMeter(second.Meter) + "   " +
                playerTwoPowerName + ": " + second.MechanicValue;
            playerOneMechanic.text = first.ComboCount > 1 ? first.ComboCount + " HIT COMBO" : string.Empty;
            playerTwoMechanic.text = second.ComboCount > 1 ? second.ComboCount + " HIT COMBO" : string.Empty;
            timerLabel.text = match.TimerSeconds.ToString("00");
            scoreLabel.text = match.PlayerOneWins + "  -  " + match.PlayerTwoWins;

            if (match.Phase == 1)
                gameMessage.text = string.Empty;
            else if (match.Phase == 2)
                gameMessage.text = "ROUND OVER";
            else if (match.Phase == 3)
                gameMessage.text = "MATCH COMPLETE";
            else
                gameMessage.text = "READY";
        }

        private static string FormatMeter(int meter)
        {
            return "ASE  " + meter + " / 300";
        }

        private static ushort ReadKeyboard()
        {
            ushort input = 0;
            if (Input.GetKey(KeyCode.UpArrow)) input |= Up;
            if (Input.GetKey(KeyCode.DownArrow)) input |= Down;
            if (Input.GetKey(KeyCode.LeftArrow)) input |= Left;
            if (Input.GetKey(KeyCode.RightArrow)) input |= Right;
            if (Input.GetKey(KeyCode.Z)) input |= Light;
            if (Input.GetKey(KeyCode.X)) input |= Medium;
            if (Input.GetKey(KeyCode.C)) input |= Heavy;
            if (Input.GetKey(KeyCode.V)) input |= Special;
            if (Input.GetKey(KeyCode.F)) input |= Throw;
            if (Input.GetKey(KeyCode.G)) input |= Block;
            return input;
        }

        private Image CreateHealthBar(Transform parent, Vector2 min, Vector2 max, Color color)
        {
            Image background = CreatePanel(parent, "Health background",
                new Color(0.06f, 0.07f, 0.09f, 0.92f), min, max);
            Image fill = CreatePanel(background.transform, "Health fill", color,
                Vector2.zero, Vector2.one);
            fill.type = Image.Type.Filled;
            fill.fillMethod = Image.FillMethod.Horizontal;
            fill.fillOrigin = (min.x > 0.5f) ? (int)Image.OriginHorizontal.Right : (int)Image.OriginHorizontal.Left;
            fill.fillAmount = 1f;
            return fill;
        }

        private Button CreateButton(Transform parent, string label, Vector2 min, Vector2 max,
            Action onClick, int fontSize, Color? color = null, ushort heldMask = 0)
        {
            Image image = CreatePanel(parent, "Button_" + label,
                color ?? new Color(0.19f, 0.23f, 0.3f, 0.95f), min, max);
            Button button = image.gameObject.AddComponent<Button>();
            button.targetGraphic = image;
            Text text = CreateText(image.transform, "Label", label, Vector2.zero, Vector2.one,
                fontSize, Color.white);
            text.raycastTarget = false;
            if (heldMask != 0)
            {
                image.gameObject.AddComponent<HoldInputButton>().ButtonMask = heldMask;
            }
            else if (onClick != null)
            {
                button.onClick.AddListener(() => onClick());
            }
            return button;
        }

        private Image CreatePanel(Transform parent, string name, Color color, Vector2 min, Vector2 max)
        {
            var panel = new GameObject(name, typeof(RectTransform), typeof(Image));
            panel.transform.SetParent(parent, false);
            RectTransform rect = panel.GetComponent<RectTransform>();
            rect.anchorMin = min;
            rect.anchorMax = max;
            rect.offsetMin = Vector2.zero;
            rect.offsetMax = Vector2.zero;
            Image image = panel.GetComponent<Image>();
            image.color = color;
            return image;
        }

        private Text CreateText(Transform parent, string name, string content, Vector2 min,
            Vector2 max, int fontSize, Color color, TextAnchor alignment = TextAnchor.MiddleCenter)
        {
            var label = new GameObject(name, typeof(RectTransform), typeof(Text));
            label.transform.SetParent(parent, false);
            RectTransform rect = label.GetComponent<RectTransform>();
            rect.anchorMin = min;
            rect.anchorMax = max;
            rect.offsetMin = new Vector2(8f, 4f);
            rect.offsetMax = new Vector2(-8f, -4f);
            Text text = label.GetComponent<Text>();
            text.font = Resources.GetBuiltinResource<Font>("LegacyRuntime.ttf");
            text.text = content;
            text.fontSize = fontSize;
            text.color = color;
            text.alignment = alignment;
            text.horizontalOverflow = HorizontalWrapMode.Wrap;
            text.verticalOverflow = VerticalWrapMode.Overflow;
            text.raycastTarget = false;
            return text;
        }

        private static void Stretch(RectTransform rect, Vector2 min, Vector2 max)
        {
            rect.anchorMin = min;
            rect.anchorMax = max;
            rect.offsetMin = Vector2.zero;
            rect.offsetMax = Vector2.zero;
        }

        private static void EnsureEventSystem()
        {
            if (EventSystem.current != null) return;
            var eventSystem = new GameObject("Event System", typeof(EventSystem),
                typeof(StandaloneInputModule));
            DontDestroyOnLoad(eventSystem);
        }

        private static int Wrap(int value, int count)
        {
            return (value % count + count) % count;
        }
    }
}
