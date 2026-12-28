$ErrorActionPreference = 'Stop'
$qt = 'upstream/Source/Core/DolphinQt'
$source = "$qt/MainWindow.cpp"
$original = Get-Content -LiteralPath $source -Raw
$anchor = '  setMenuBar(m_menu_bar);'
if (($original.Split([string[]]@($anchor), [StringSplitOptions]::None)).Count -ne 2) { throw 'Menu anchor changed' }
$hook = @'
  setMenuBar(m_menu_bar);
  auto* lab = m_menu_bar->addAction(QStringLiteral("8-Pad Lab"));
  connect(lab, &QAction::triggered, this, [this] {
    if (Core::GetState(m_system) == Core::State::Uninitialized)
      EightPad::Show(this);
    else
      QMessageBox::information(this, QStringLiteral("8-Pad Lab"),
                               QStringLiteral("Stop emulation before opening input diagnostics."));
  });
'@
$header = @'
#include <QAction>
#include <QMessageBox>
namespace EightPad { void Show(QWidget*); }
'@
$updated = $original.Replace($anchor,$hook)
Set-Content -LiteralPath $source -Value ($header + "`n" + $updated) -Encoding utf8NoBOM
Copy-Item Lab/Router.h,Lab/Lab.cpp,Lab/Reader.cpp,PadBridge/bridge.h -Destination $qt
$check = Get-Content PadBridge/PadCheck.cpp -Raw
$cut = $check.IndexOf('int main(')
if ($cut -lt 0) { throw 'PadCheck entry point changed' }
$translator = $check.Substring(0,$cut).Replace('#define NOMINMAX','')
Set-Content "$qt/Translate.cpp" $translator -Encoding utf8NoBOM
Add-Content "$qt/CMakeLists.txt" @'

target_sources(dolphin-emu PRIVATE Lab.cpp Reader.cpp Translate.cpp)
set_source_files_properties(Lab.cpp Reader.cpp Translate.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON SKIP_UNITY_BUILD_INCLUSION ON)
'@
