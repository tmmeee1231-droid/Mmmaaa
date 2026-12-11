#pragma once
#include <cstdint>

namespace Off {
    constexpr uintptr_t Player_Transform = 0x30;
    constexpr uintptr_t Transform_Pos    = 0x50;
    constexpr uintptr_t Transform_Head   = 0x90;
    constexpr uintptr_t Player_Camera    = 0x28;
    constexpr uintptr_t Camera_Angles    = 0x30;

    constexpr uintptr_t List_Count = 0x18;
    constexpr uintptr_t List_Array = 0x10;
}
