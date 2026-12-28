#include "Core/HW/GCPadEmu.h"
#include <QElapsedTimer>
#include <QPushButton>
#include "DolphinQt/Settings.h"
#include "Core/Config/MainSettings.h"
#include "Core/HW/SI/SI_Device.h"
#include "Router.h"
#include "Core/HW/GCPad.h"
#include "InputCommon/ControlReference/ControlReference.h"
#include "InputCommon/ControllerInterface/ControllerInterface.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QHeaderView>
#include <QLabel>
#include <QShortcut>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace EightPad {
Pads ReadBridge();

static bool Enabled(int port)
{
  return port < 4 ?
    Config::Get(Config::GetInfoForSIDevice(port)) == SerialInterface::SIDEVICE_GC_CONTROLLER :
    Settings::GetQSettings().value(QStringLiteral("EightPad/Enabled%1").arg(port + 1), false).toBool();
}

static bool HasMotor(int port)
{
  const auto lock = ControllerEmu::EmulatedController::GetStateLock();
  auto* group = Pad::GetGroup(port, PadGroup::Rumble);
  return group && !group->controls.empty() && group->controls[0]->control_ref->BoundCount() > 0;
}

static void SendMotor(int port, bool on)
{
  if (!Pad::IsInitialized())
    return;
  if (on)
    Pad::Rumble(port, 0.65);
  else
    Pad::ResetRumble(port);
}
void Show(QWidget* parent)
{
  QDialog dialog(parent);
  dialog.setWindowTitle(QStringLiteral("8-Pad Lab | Input diagnostics"));
  dialog.resize(980, 520);
  auto* layout = new QVBoxLayout(&dialog);
  layout->addWidget(new QLabel(QStringLiteral(
    "Press 1-8 to route Dolphin Port 1 to a slot. Press 0 for configured ports.\n"
    "Diagnostics only. These slots do not change game controls.")));
  auto* target = new QComboBox;
  target->addItem(QStringLiteral("Configured ports + bridge"));
  for (int i = 1; i <= 8; ++i)
    target->addItem(QStringLiteral("Port 1 to P%1").arg(i));
  target->setCurrentIndex(0);
  layout->addWidget(target);
  for (int i = 0; i <= 8; ++i)
  {
    auto* key = new QShortcut(QKeySequence(QString::number(i)), &dialog);
    QObject::connect(key, &QShortcut::activated, &dialog, [target, i] { target->setCurrentIndex(i); });
  }
  auto* simulate = new QCheckBox(QStringLiteral("Simulate unused slots (alternating A/B and stick sweep)"));
  layout->addWidget(simulate);
  auto* table = new QTableWidget(8, 7);
  table->setHorizontalHeaderLabels({QStringLiteral("Player"), QStringLiteral("Source"),
    QStringLiteral("Buttons (hex)"), QStringLiteral("Stick X/Y"), QStringLiteral("C X/Y"),
    QStringLiteral("L/R"), QStringLiteral("Rumble")});
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  table->verticalHeader()->hide();
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  for (int i = 0; i < 8; ++i)
    for (int j = 0; j < 6; ++j)
      table->setItem(i, j, new QTableWidgetItem);
  layout->addWidget(table);
  layout->addWidget(new QLabel(QStringLiteral("A = 0100     B = 0200     Start = 1000     Stick center = 128 / 128")));
  layout->addWidget(new QLabel(QStringLiteral(
    "Rumble uses each row's saved Motor output, independent of input switching. "
    "Assign different devices for independent vibration.")));
  auto* stop = new QPushButton(QStringLiteral("Stop all test pulses"));
  stop->setAutoDefault(false);
  layout->addWidget(stop);
  Pulses pulses;
  QElapsedTimer elapsed;
  elapsed.start();
  auto now = [&] { return static_cast<unsigned long long>(elapsed.elapsed()); };
  std::array<QPushButton*, 8> buttons{};
  for (int i = 0; i < 8; ++i)
  {
    auto* button = buttons[i] = new QPushButton(QStringLiteral("Checking"));
    button->setAutoDefault(false);
    button->setEnabled(false);
    table->setCellWidget(i, 6, button);
    QObject::connect(button, &QPushButton::clicked, &dialog, [&, i] {
      if (dialog.isActiveWindow() && Pad::IsInitialized() && Enabled(i) && HasMotor(i))
        pulses.start(i, now(), SendMotor);
    });
  }
  QObject::connect(stop, &QPushButton::clicked, &dialog, [&] { pulses.stop(SendMotor); });
  QTimer timer;
  unsigned tick = 0;
  QObject::connect(&timer, &QTimer::timeout, &dialog, [&] {
    std::array<bool, 8> available{};
    for (int i = 0; i < 8; ++i)
    {
      const bool enabled = dialog.isActiveWindow() && Pad::IsInitialized() && Enabled(i);
      available[i] = enabled && HasMotor(i);
      buttons[i]->setEnabled(available[i] && !pulses.active(i));
      buttons[i]->setText(!enabled ? QStringLiteral("Off") :
        !available[i] ? QStringLiteral("No motor") :
        pulses.active(i) ? QStringLiteral("Pulsing") : QStringLiteral("Test P%1").arg(i + 1));
    }
    pulses.update(now(), available, SendMotor);
    const int selected = target->currentIndex() - 1;
    GCPadStatus local{};
    local.isConnected = false;
    auto physical = ReadBridge();
    std::array<bool, 8> configured{};
    if (Pad::IsInitialized() && dialog.isActiveWindow())
    {
      g_controller_interface.UpdateInput();
      const bool old = ControlReference::GetInputGate();
      ControlReference::SetInputGate(true);
      if (selected >= 0)
        local = Pad::GetStatus(0);
      for (int port = 0; port < 8; ++port)
      {
        if (port == selected || (port == 0 && selected >= 0))
          continue;
        if (Enabled(port))
        {
          configured[port] = true;
          physical[port] = Pad::GetStatus(port);
        }
      }
      ControlReference::SetInputGate(old);
    }
    const auto frame = Route(physical, local, selected, simulate->isChecked(), tick++);
    auto pair = [](int x, int y) { return QStringLiteral("%1 / %2").arg(x).arg(y); };
    for (int i = 0; i < 8; ++i)
    {
      const auto& g = frame[i];
      table->item(i, 0)->setText(QStringLiteral("P%1").arg(i + 1));
      table->item(i, 1)->setText(!g.isConnected ? QStringLiteral("Off") :
        i == selected ? QStringLiteral("Port 1") :
        configured[i] && physical[i].isConnected ? QStringLiteral("Mapped") :
        physical[i].isConnected ? QStringLiteral("Bridge") : QStringLiteral("Simulated"));
      table->item(i, 2)->setText(QStringLiteral("%1").arg(unsigned(g.button), 4, 16, QLatin1Char('0')).toUpper());
      table->item(i, 3)->setText(pair(g.stickX, g.stickY));
      table->item(i, 4)->setText(pair(g.substickX, g.substickY));
      table->item(i, 5)->setText(pair(g.triggerLeft, g.triggerRight));
    }
  });
  timer.start(33);
  dialog.exec();
  timer.stop();
  pulses.stop(SendMotor);
}
}
