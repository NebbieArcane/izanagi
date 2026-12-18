#include "mud_color_dialogs.hpp"

#include "app_i18n.hpp"
#include "mud_color_common.hpp"

#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

namespace {

QString formatStandardCode(int color) {
  return QStringLiteral("$c%1").arg(color, 4, 10, QLatin1Char('0'));
}

}  // namespace

MudColorLegendDialog::MudColorLegendDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle(appTr("color.legend_title"));
  resize(520, 520);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(new QLabel(appTr("color.legend_intro")));

  auto* list = new QListWidget;
  for(int color = 1; color <= 15; ++color) {
    const QString label =
        QStringLiteral("%1 / %2 — %3")
            .arg(formatStandardCode(color))
            .arg(QStringLiteral("$$c%1").arg(color, 4, 10, QLatin1Char('0')))
            .arg(QString::fromStdString(eleutheria::mud_color_code_name(color)));
    auto* item = new QListWidgetItem(label);
    item->setForeground(mud_foreground_color(color, false));
    list->addItem(item);
  }

  auto* advanced = new QListWidgetItem(appTr("color.advanced"));
  advanced->setFlags(Qt::ItemIsEnabled);
  list->addItem(advanced);

  layout->addWidget(list, 1);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
  layout->addWidget(buttons);
}

MudColorInsertDialog::MudColorInsertDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle(appTr("color.insert_title"));
  resize(420, 420);

  auto* layout = new QVBoxLayout(this);
  layout->addWidget(new QLabel(appTr("color.insert_intro")));

  auto* list = new QListWidget;
  for(int color = 1; color <= 15; ++color) {
    const QString code = formatStandardCode(color);
    auto* item = new QListWidgetItem(
        QStringLiteral("%1 — %2")
            .arg(code)
            .arg(QString::fromStdString(eleutheria::mud_color_code_name(color))));
    item->setData(Qt::UserRole, code);
    item->setForeground(mud_foreground_color(color, false));
    list->addItem(item);
  }
  layout->addWidget(list, 1);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  connect(buttons, &QDialogButtonBox::accepted, this, [this, list]() {
    const auto* item = list->currentItem();
    if(!item) {
      return;
    }
    selected_code_ = item->data(Qt::UserRole).toString();
    accept();
  });
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  layout->addWidget(buttons);

  if(list->count() > 0) {
    list->setCurrentRow(0);
  }
  connect(list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
    selected_code_ = item->data(Qt::UserRole).toString();
    accept();
  });
}
