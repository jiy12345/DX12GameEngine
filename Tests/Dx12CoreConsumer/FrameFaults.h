#pragma once

namespace FrameFaults
{
    inline bool signal = false;
    inline bool removed = false;
    inline bool pending = false;
    inline bool registration = false;
    inline bool acquire = false;
    inline unsigned resets = 0;
}
