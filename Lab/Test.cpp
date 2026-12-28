#include "Router.h"
#include <cstdio>
int main()
{
  EightPad::Pads pads{};
  for (auto& pad : pads)
    pad.isConnected = false;
  GCPadStatus local{};
  local.button = PAD_BUTTON_START;
  for (int selected = 0; selected < 8; ++selected)
  {
    auto sim = EightPad::Route(pads, local, selected, true, 0);
    auto solo = EightPad::Route(pads, local, selected, false, 0);
    for (int i = 0; i < 8; ++i)
    {
      if (!sim[i].isConnected || solo[i].isConnected != (i == selected))
        return 1;
      if (i == selected ? sim[i].button != PAD_BUTTON_START :
          (sim[i].stickX != i * 32 || solo[i].button || solo[i].stickX != 128))
        return 2;
    }
  }
  for (int i = 0; i < 8; ++i)
  {
    pads[i].isConnected = true;
    pads[i].stickX = static_cast<u8>(i);
  }
  auto all = EightPad::Route(pads, local, -1, true, 50);
  for (int i = 0; i < 8; ++i)
    if (all[i].stickX != i) return 3;
  puts("PASS switching, isolation, neutral reset, simulation and physical priority");
}
