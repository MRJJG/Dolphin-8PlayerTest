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

namespace EightPad {
class Pulses
{
  std::array<unsigned long long, 8> until{};
public:
  bool active(int port) const { return until.at(port) != 0; }

  template<class Send>
  void start(int port, unsigned long long now, Send send)
  {
    if (port < 0 || port >= 8 || active(port))
      return;
    until[port] = now + 350;
    send(port, true);
  }

  template<class Send>
  void update(unsigned long long now, const std::array<bool, 8>& available, Send send)
  {
    for (int port = 0; port < 8; ++port)
      if (active(port) && (!available[port] || now >= until[port]))
      {
        until[port] = 0;
        send(port, false);
      }
  }

  template<class Send>
  void stop(Send send) { update(0, {}, send); }
};
}
