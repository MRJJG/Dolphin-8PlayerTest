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
  EightPad::Pulses pulses;
  std::array<bool, 8> ready{}, motors{};
  ready.fill(true);
  int calls = 0;
  auto send = [&](int index, bool on) { motors.at(index) = on; ++calls; };
  pulses.start(-1, 0, send);
  pulses.start(8, 0, send);
  for (int i = 0; i < 8; ++i)
  {
    pulses.start(i, 100, send);
    pulses.start(i, 120, send);
    pulses.update(449, ready, send);
    for (int j = 0; j < 8; ++j)
      if (motors[j] != (j == i)) return 4;
    pulses.update(450, ready, send);
    if (motors[i]) return 5;
  }
  if (calls != 16) return 6;
  for (int i = 0; i < 8; ++i) pulses.start(i, 1000, send);
  ready[7] = false;
  pulses.update(1001, ready, send);
  for (int i = 0; i < 8; ++i)
    if (motors[i] != (i != 7)) return 7;
  pulses.stop(send);
  pulses.stop(send);
  if (calls != 32) return 8;
  for (bool on : motors) if (on) return 9;
  puts("PASS eight motor routes, overlap, timeout, disconnect and stop");
  puts("PASS switching, isolation, neutral reset, simulation and physical priority");
}
