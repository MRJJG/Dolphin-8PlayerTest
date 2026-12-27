#define NOMINMAX
#include "bridge.h"
#include "InputCommon/GCPadStatus.h"
#include <cstdio>
#include <cstring>

GCPadStatus translate(const mp7::Pad& p)
{
  GCPadStatus g{};
  g.isConnected = p.connected == 1;
  if (!g.isConnected)
    return g;
  constexpr unsigned buttons[] = {PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y,
                                  PAD_TRIGGER_L, PAD_TRIGGER_R, PAD_TRIGGER_Z, PAD_BUTTON_START};
  for (unsigned i = 0; i < 8; ++i)
    if (p.buttons & (1u << i))
      g.button |= static_cast<u16>(buttons[i]);
  constexpr unsigned hat[] = {8, 10, 2, 6, 4, 5, 1, 9};
  if (p.pov < 36000)
    g.button |= static_cast<u16>(hat[((p.pov + 2250) / 4500) % 8]);
  auto axis = [](unsigned v, bool invert) -> u8 {
    if (v >= 31744 && v <= 33792)
      return 128;
    return static_cast<u8>((invert ? 65535u - v : v) >> 8);
  };
  g.stickX = axis(p.axis[0], false);
  g.stickY = axis(p.axis[1], true);
  g.substickX = axis(p.axis[3], false);
  g.substickY = axis(p.axis[4], true);
  g.triggerLeft = g.button & PAD_TRIGGER_L ? 255 : 0;
  g.triggerRight = g.button & PAD_TRIGGER_R ? 255 : 0;
  g.analogA = g.button & PAD_BUTTON_A ? 255 : 0;
  g.analogB = g.button & PAD_BUTTON_B ? 255 : 0;
  return g;
}
int main(int argc, char** argv)
{
  if (argc == 2 && !strcmp(argv[1], "--test"))
  {
    for (unsigned i = 0; i < 8; ++i)
    {
      mp7::Pad p{1, 1u << i, i * 4500, {0, 0, 0, 65535, 32768, 0}};
      auto g = translate(p);
      constexpr unsigned expected[] = {0x108,0x20a,0x402,0x806,0x44,0x25,0x11,0x1009};
      if (!g.isConnected || g.button != expected[i] || g.stickX || g.stickY != 255 ||
          g.substickX != 255 || g.substickY != 128)
        return 1;
      p.connected = 0;
      g = translate(p);
      if (g.isConnected || g.button || g.stickX != 128)
        return 2;
    }
    puts("PASS GCPadStatus mapping and disconnect");
    return 0;
  }
  HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, mp7::mapping);
  HANDLE mutex = OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, mp7::lockname);
  if (!map || !mutex)
    return 3;
  auto* view = static_cast<const mp7::Frame*>(MapViewOfFile(map,FILE_MAP_READ,0,0,sizeof(mp7::Frame)));
  mp7::Frame f{};
  if (!view || !mp7::read_frame(mutex, view, f))
    return 4;
  int i = 0;
  for (auto& p : f.pads)
  {
    auto g = translate(p);
    printf("P%d %s %04X X=%d Y=%d C=%d,%d\n", ++i, g.isConnected ? "on" : "off",
           unsigned(g.button), g.stickX, g.stickY, g.substickX, g.substickY);
  }
}

