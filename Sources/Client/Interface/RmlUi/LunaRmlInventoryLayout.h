#pragma once

// Coordinates refer to the outside of the window, in screen pixels.
// The native 40x40 item sprites, input, and drop targets use these
// same offsets. RCSS has no independent slot coordinates to drift.
namespace LunaRmlInventory
{
    constexpr int Width = 310;
    constexpr int Height = 559;
    constexpr int SlotSize = 40;
    constexpr int BagCount = 30;
    constexpr int EquipCount = 11;
    constexpr int ShotCount = 3;
    constexpr int MaxPatCount = 5;

    struct Point { int x, y; };
    struct Box { int x, y, w, h; };
    constexpr bool Contains(Box box, int x, int y)
    {
        return x >= box.x && x < box.x + box.w &&
            y >= box.y && y < box.y + box.h;
    }
    constexpr bool Fits(int sw, int sh) { return sw >= Width && sh >= Height; }
    constexpr int Clamp(int value, int lo, int hi)
    {
        return value < lo ? lo : (value > hi ? hi : value);
    }
    constexpr Box SlotBox(Point p) { return {p.x, p.y, SlotSize, SlotSize}; }
    constexpr Box Frame(Point p) { return {p.x - 2, p.y - 2, SlotSize + 4, SlotSize + 4}; }

    // Use the game's existing slot order: face, helmet, armor, back,
    // gloves, boots, weapon, offhand, necklace, ring, earring.
    constexpr Point EquipPoint(int i)
    {
        constexpr Point cells[EquipCount] = {
            {1,0}, {2,0}, {2,1}, {3,0}, {1,2}, {2,2},
            {1,1}, {3,1}, {0,1}, {0,0}, {0,2}
        };
        return {19 + 58 * cells[i].x, 76 + 58 * cells[i].y};
    }
    constexpr Point ShotPoint(int i) { return {251, 76 + 58 * i}; }
    constexpr Point PatPoint(int i)
    {
        return i < 3 ? Point{55 + 80 * i, 90} : Point{95 + 80 * (i - 3), 174};
    }
    constexpr Point BagPoint(int i) { return {20 + 46 * (i % 6), 288 + 46 * (i / 6)}; }

    constexpr Box EquipRegion = {10, 70, 290, 178};
    constexpr Box BagRegion = {16, 284, 278, 232};
    constexpr Box Caption = {1, 1, 269, 35};
    constexpr Box CloseBox = {276, 7, 24, 24};
    constexpr Box EquipTab = {10, 39, 144, 28};
    constexpr Box TuningTab = {158, 39, 142, 28};
    constexpr Box MoneyBox = {10, 521, 171, 32};
    constexpr Box WeightBox = {186, 521, 114, 32};

    enum Action
    {
        Nothing, Drag, Close, Equipment, Tuning,
        BagEquip, BagUse, BagEtc, Pet, Money
    };
    constexpr Box BagTab(int i, bool pet)
    {
        if (pet)
        {
            constexpr Box tabs[] = {
                {10, 253, 71, 27}, {85, 253, 107, 27},
                {196, 253, 49, 27}, {249, 253, 51, 27}
            };
            return tabs[i];
        }
        constexpr Box tabs[] = {{10,253,86,27},{100,253,110,27},{214,253,86,27}};
        return tabs[i];
    }
    constexpr int Hit(int x, int y, bool tuning, bool pet)
    {
        if (Contains(CloseBox,x,y)) return Close;
        if (Contains(Caption,x,y)) return Drag;
        if (Contains(EquipTab,x,y)) return Equipment;
        if (Contains(TuningTab,x,y)) return Tuning;
        if (Contains(MoneyBox,x,y)) return Money;
        if (!tuning)
        {
            for (int i = 0; i < (pet ? 4 : 3); ++i)
                if (Contains(BagTab(i,pet),x,y)) return BagEquip + i;
        }
        return Nothing;
    }
}
