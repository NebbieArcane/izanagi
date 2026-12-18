#include "special_proc_catalog_dialog.hpp"

#include "app_i18n.hpp"

#include "eleutheria/special_proc_catalog.hpp"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QVBoxLayout>

namespace {

constexpr const char* kExtraProcsKey = "specials/extraProcs";

QSettings appSettings() {
  return QSettings(QStringLiteral("NebbieArcane"), QStringLiteral("Izanagi"));
}

}  // namespace

QStringList loadExtraSpecialProcList() {
  QSettings settings = appSettings();
  QStringList names;
  for(const QString& raw : settings.value(QString::fromUtf8(kExtraProcsKey)).toStringList()) {
    const QString name = raw.trimmed();
    if(!name.isEmpty() && !names.contains(name, Qt::CaseSensitive)) {
      names << name;
    }
  }
  return names;
}

QSet<QString> loadExtraSpecialProcs() {
  const QStringList names = loadExtraSpecialProcList();
  return QSet<QString>(names.begin(), names.end());
}

void saveExtraSpecialProcs(const QStringList& names) {
  QSettings settings = appSettings();
  settings.setValue(QString::fromUtf8(kExtraProcsKey), names);
}

SpecialProcCatalogDialog::SpecialProcCatalogDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle(appTr("specials.title"));
  setMinimumSize(460, 380);

  auto* root = new QVBoxLayout(this);
  auto* intro = new QLabel(appTr("specials.intro"), this);
  intro->setWordWrap(true);
  root->addWidget(intro);

  list_ = new QListWidget(this);
  list_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  for(const QString& name : loadExtraSpecialProcList()) {
    list_->addItem(name);
  }
  root->addWidget(list_, 1);

  auto* row = new QHBoxLayout();
  name_edit_ = new QLineEdit(this);
  name_edit_->setPlaceholderText(appTr("specials.placeholder"));
  auto* add_btn = new QPushButton(appTr("specials.add"), this);
  auto* remove_btn = new QPushButton(appTr("specials.remove"), this);
  add_btn->setAutoDefault(false);
  remove_btn->setAutoDefault(false);
  row->addWidget(name_edit_, 1);
  row->addWidget(add_btn);
  row->addWidget(remove_btn);
  root->addLayout(row);

  status_ = new QLabel(this);
  root->addWidget(status_);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
  root->addWidget(buttons);

  connect(add_btn, &QPushButton::clicked, this, &SpecialProcCatalogDialog::addName);
  connect(remove_btn, &QPushButton::clicked, this, &SpecialProcCatalogDialog::removeSelected);
  connect(name_edit_, &QLineEdit::returnPressed, this, &SpecialProcCatalogDialog::addName);
  connect(buttons, &QDialogButtonBox::accepted, this, &SpecialProcCatalogDialog::acceptAndSave);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  updateStatus();
}

QStringList SpecialProcCatalogDialog::extraNames() const {
  QStringList names;
  for(int i = 0; i < list_->count(); ++i) {
    names << list_->item(i)->text();
  }
  return names;
}

void SpecialProcCatalogDialog::updateStatus() {
  const qsizetype baseline =
      static_cast<qsizetype>(eleutheria::embedded_special_procs().size());
  status_->setText(appTr("specials.count", QString::number(list_->count()),
                         QString::number(baseline)));
}

void SpecialProcCatalogDialog::addName() {
  const QString name = name_edit_->text().trimmed();
  if(name.isEmpty()) {
    return;
  }
  static const QRegularExpression valid(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*$"));
  if(!valid.match(name).hasMatch()) {
    QMessageBox::warning(this, appTr("specials.title"), appTr("specials.invalid_name"));
    return;
  }
  if(eleutheria::find_embedded_special_proc(name.toStdString()) != nullptr) {
    QMessageBox::information(this, appTr("specials.title"),
                             appTr("specials.in_baseline", name));
    name_edit_->clear();
    return;
  }
  for(int i = 0; i < list_->count(); ++i) {
    if(QString::compare(list_->item(i)->text(), name, Qt::CaseInsensitive) == 0) {
      list_->setCurrentRow(i);
      name_edit_->clear();
      return;
    }
  }
  list_->addItem(name);
  list_->setCurrentRow(list_->count() - 1);
  name_edit_->clear();
  updateStatus();
}

void SpecialProcCatalogDialog::removeSelected() {
  const auto items = list_->selectedItems();
  for(QListWidgetItem* item : items) {
    delete list_->takeItem(list_->row(item));
  }
  updateStatus();
}

void SpecialProcCatalogDialog::acceptAndSave() {
  saveExtraSpecialProcs(extraNames());
  saved_ = true;
  accept();
}
