#include "mud_color_common.hpp"

#include <QSettings>

MudColorUi& MudColorUi::instance() {
  static MudColorUi* inst = new MudColorUi();
  return *inst;
}

MudColorUi::MudColorUi() {
  QSettings settings(QStringLiteral("NebbieArcane"), QStringLiteral("Izanagi"));
  show_color_codes_ = settings.value(QStringLiteral("ui/showColorCodes"), false).toBool();
}

void MudColorUi::setShowColorCodes(bool show) {
  if(show == show_color_codes_) {
    return;
  }
  show_color_codes_ = show;
  QSettings settings(QStringLiteral("NebbieArcane"), QStringLiteral("Izanagi"));
  settings.setValue(QStringLiteral("ui/showColorCodes"), show_color_codes_);
  emit showColorCodesChanged(show_color_codes_);
}
