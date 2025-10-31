#pragma once

#include <intrin.h>

// Reads the value of a debug register (DR0, DR1, DR2, DR3, DR6, DR7)
inline ULONG_PTR ReadDebugRegister(int index)
{
    switch (index)
    {
    case 0: return __readdr(0);
    case 1: return __readdr(1);
    case 2: return __readdr(2);
    case 3: return __readdr(3);
    case 6: return __readdr(6);
    case 7: return __readdr(7);
    default: return 0;
    }
}

// Checks if any hardware breakpoints are enabled in DR7
inline BOOLEAN CheckHardwareBreakpoints()
{
    ULONG_PTR dr7 = ReadDebugRegister(7);
    // Check the Local and Global enable flags (bits 0, 2, 4, 6 and 1, 3, 5, 7)
    // If any of these are set, a breakpoint is active.
    if (dr7 & 0xFF)
    {
        return TRUE;
    }
    return FALSE;
}
