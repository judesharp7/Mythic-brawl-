using System;
using System.Runtime.InteropServices;

namespace MythicBrawl.Unity
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct NativePlayerSnapshot
    {
        public int CharacterId;
        public int PosXMilli;
        public int PosYMilli;
        public int Facing;
        public int StateId;
        public int Hp;
        public int MaxHp;
        public int Meter;
        public int ComboCount;
        public int MechanicValue;
        public int MechanicTimer;
        public int MechanicMode;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeMatchSnapshot
    {
        public uint Frame;
        public uint RoundNumber;
        public int Phase;
        public int TimerSeconds;
        public int PlayerOneWins;
        public int PlayerTwoWins;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeCharacterInfo
    {
        public IntPtr Name;
        public IntPtr Title;
        public IntPtr Tradition;
        public IntPtr Archetype;
        public IntPtr MechanicName;
        public int MaxHealth;
        public int WalkForwardSpeed;
        public int WalkBackwardSpeed;
        public uint PrimaryRgb;
        public uint AccentRgb;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeMoveInfo
    {
        public IntPtr Name;
        public int StartupFrames;
        public int ActiveFrames;
        public int RecoveryFrames;
        public int Damage;
        public int ChipDamage;
        public int MeterCost;
        public int HitstunFrames;
        public int Height;
        public int StateId;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct NativeStageInfo
    {
        public IntPtr Name;
        public IntPtr Subtitle;
        public uint SkyTopRgb;
        public uint SkyBottomRgb;
        public uint GroundRgb;
        public uint AccentRgb;
    }

    internal static class MythicNative
    {
        private const string LibraryName = "mythic_unity";

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_init_match(byte playerOneCharacter,
            byte playerTwoCharacter, byte stage, uint seed);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_step(ushort playerOneButtons);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_get_player(uint playerIndex,
            out NativePlayerSnapshot snapshot);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_get_match(out NativeMatchSnapshot snapshot);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_get_character(byte characterId,
            out NativeCharacterInfo info);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_get_move(byte characterId, byte moveSlot,
            out NativeMoveInfo info);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern int mythic_unity_get_stage(byte stageId, out NativeStageInfo info);

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern uint mythic_unity_character_count();

        [DllImport(LibraryName, CallingConvention = CallingConvention.Cdecl)]
        private static extern uint mythic_unity_stage_count();

        public static int CharacterCount => checked((int)mythic_unity_character_count());
        public static int StageCount => checked((int)mythic_unity_stage_count());

        public static void InitializeMatch(int playerOne, int playerTwo, int stage, uint seed)
        {
            Require(mythic_unity_init_match((byte)playerOne, (byte)playerTwo, (byte)stage, seed),
                "initialize match");
        }

        public static void Step(ushort buttons)
        {
            Require(mythic_unity_step(buttons), "step simulation");
        }

        public static NativePlayerSnapshot GetPlayer(int index)
        {
            Require(mythic_unity_get_player((uint)index, out NativePlayerSnapshot snapshot),
                "read player state");
            return snapshot;
        }

        public static NativeMatchSnapshot GetMatch()
        {
            Require(mythic_unity_get_match(out NativeMatchSnapshot snapshot), "read match state");
            return snapshot;
        }

        public static NativeCharacterInfo GetCharacter(int id)
        {
            Require(mythic_unity_get_character((byte)id, out NativeCharacterInfo info),
                "read character data");
            return info;
        }

        public static NativeMoveInfo GetMove(int characterId, int slot)
        {
            Require(mythic_unity_get_move((byte)characterId, (byte)slot, out NativeMoveInfo info),
                "read move data");
            return info;
        }

        public static NativeStageInfo GetStage(int id)
        {
            Require(mythic_unity_get_stage((byte)id, out NativeStageInfo info), "read stage data");
            return info;
        }

        public static string ReadString(IntPtr value)
        {
            return Marshal.PtrToStringAnsi(value) ?? string.Empty;
        }

        public static UnityEngine.Color ToColor(uint rgb, float alpha = 1f)
        {
            return new UnityEngine.Color(
                ((rgb >> 16) & 0xFF) / 255f,
                ((rgb >> 8) & 0xFF) / 255f,
                (rgb & 0xFF) / 255f,
                alpha);
        }

        private static void Require(int result, string operation)
        {
            if (result != 1)
            {
                throw new InvalidOperationException("Native Mythic Brawl API failed to " + operation + ".");
            }
        }
    }
}
