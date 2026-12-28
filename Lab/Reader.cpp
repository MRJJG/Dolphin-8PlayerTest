#include "Router.h"
#include "bridge.h"
GCPadStatus translate(const mp7::Pad& p);

namespace EightPad {
Pads ReadBridge()
{
  Pads pads{};
  for (auto& p : pads)
    p.isConnected = false;
  HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, mp7::mapping);
  if (!map)
    return pads;
  HANDLE mutex = OpenMutexW(SYNCHRONIZE | MUTEX_MODIFY_STATE, FALSE, mp7::lockname);
  if (mutex)
  {
    auto* view = static_cast<const mp7::Frame*>(
        MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(mp7::Frame)));
    if (view)
    {
      mp7::Frame frame{};
      if (mp7::read_frame(mutex, view, frame))
        for (int i = 0; i < 8; ++i)
          pads[i] = translate(frame.pads[i]);
      UnmapViewOfFile(view);
    }
    CloseHandle(mutex);
  }
  CloseHandle(map);
  return pads;
}
}
