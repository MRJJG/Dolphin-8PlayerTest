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

# Extra host mappings are separate from the four SI device selectors.
function Replace-Checked([string]$Path, [string]$Before, [string]$After) {
  $text = Get-Content -LiteralPath $Path -Raw
  if ($text.IndexOf($Before) -lt 0 -or $text.IndexOf($Before) -ne $text.LastIndexOf($Before)) {
    throw "Expected a unique anchor in $Path for $Before"
  }
  Set-Content -LiteralPath $Path -Value $text.Replace($Before,$After) -Encoding utf8NoBOM
}
Replace-Checked 'upstream/Source/Core/Core/HW/GCPad.cpp' 'i < 4; ++i' 'i < 8; ++i'
Replace-Checked 'upstream/Source/Core/InputCommon/InputConfig.cpp' 'if (useProfile[n])' 'if (n < 4 && useProfile[n])'
$rows = @'
  for (int port = 4; port < 8; ++port)
  {
    const auto key = QStringLiteral("EightPad/Enabled%1").arg(port + 1);
    auto* label = new QLabel(tr("Port %1").arg(port + 1));
    auto* box = new QComboBox;
    box->addItem(tr("None"));
    box->addItem(tr("Standard Controller"));
    auto* button = new NonDefaultQPushButton(tr("Configure"));
    const bool enabled = Settings::GetQSettings().value(key, false).toBool();
    box->setCurrentIndex(enabled ? 1 : 0);
    button->setEnabled(enabled);
    connect(box, &QComboBox::currentIndexChanged, this, [button, key](int index) {
      button->setEnabled(index == 1);
      Settings::GetQSettings().setValue(key, index == 1);
    });
    connect(button, &QPushButton::clicked, this, [this, port] {
      auto* window = new MappingWindow(this, MappingWindow::Type::MAPPING_GCPAD, port);
      window->setAttribute(Qt::WA_DeleteOnClose, true);
      window->setWindowModality(Qt::WindowModality::WindowModal);
      window->show();
    });
    const int row = m_gc_layout->rowCount();
    m_gc_layout->addWidget(label, row, 0);
    m_gc_layout->addWidget(box, row, 1);
    m_gc_layout->addWidget(button, row, 2);
  }
  auto* note = new QLabel(QStringLiteral("Ports 5-8 are host inputs for 8-Pad Lab. Games still see four hardware ports."));
  note->setWordWrap(true);
  m_gc_layout->addWidget(note, m_gc_layout->rowCount(), 0, 1, 3);
  m_gc_box->setLayout(m_gc_layout);
'@
Replace-Checked "$qt/Config/GamecubeControllersWidget.cpp" '  m_gc_box->setLayout(m_gc_layout);' $rows
