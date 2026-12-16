using UnityEngine;
using UnityEngine.EventSystems;

namespace MythicBrawl.Unity
{
    public static class MythicInput
    {
        private static ushort heldButtons;

        public static ushort HeldButtons => heldButtons;

        public static void Set(ushort mask, bool held)
        {
            if (held) heldButtons |= mask;
            else heldButtons &= (ushort)~mask;
        }

        public static void Clear()
        {
            heldButtons = 0;
        }
    }

    public sealed class HoldInputButton : MonoBehaviour, IPointerDownHandler,
        IPointerUpHandler, IPointerExitHandler
    {
        public ushort ButtonMask;

        public void OnPointerDown(PointerEventData eventData)
        {
            MythicInput.Set(ButtonMask, true);
        }

        public void OnPointerUp(PointerEventData eventData)
        {
            MythicInput.Set(ButtonMask, false);
        }

        public void OnPointerExit(PointerEventData eventData)
        {
            MythicInput.Set(ButtonMask, false);
        }

        private void OnDisable()
        {
            MythicInput.Set(ButtonMask, false);
        }
    }
}
