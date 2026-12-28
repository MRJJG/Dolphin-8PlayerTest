#pragma once
#include <array>
#include "InputCommon/GCPadStatus.h"

namespace EightPad {
using Pads = std::array<GCPadStatus, 8>;
inline Pads Route(const Pads& physical, const GCPadStatus& local, int selected,
                  bool simulate, unsigned tick)
{
  Pads result = physical;
  for (int i = 0; i < 8; ++i)
  {
    auto& g = result[i];
    if (selected == i)
      g = local;
    else if (simulate && !g.isConnected)
    {
      g = GCPadStatus{};
      const unsigned phase = (tick + 32u * static_cast<unsigned>(i)) % 256;
      g.stickX = static_cast<u8>(phase);
      g.stickY = static_cast<u8>(255 - phase);
      g.button = static_cast<u16>(phase < 128 ? PAD_BUTTON_A : PAD_BUTTON_B);
      g.analogA = phase < 128 ? 255 : 0;
      g.analogB = phase < 128 ? 0 : 255;
    }
    if (!g.isConnected)
    {
      g = GCPadStatus{};
      g.isConnected = false;
    }
  }
  return result;
}
}
