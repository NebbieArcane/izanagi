#include "area_panel.hpp"

#include "app_i18n.hpp"
#include "editors.hpp"
#include "exit_dialog.hpp"
#include "file_dialogs.hpp"
#include "line_limited_edit.hpp"
#include "mud_color_list_delegate.hpp"
#include "mud_color_widgets.hpp"
#include "special_proc_catalog_dialog.hpp"
#include "spin_box_wheel_guard.hpp"
#include "validation_report_ui.hpp"

#include "eleutheria/area_io.hpp"
#include "eleutheria/area_tools.hpp"
#include "eleutheria/world.hpp"

#include <QAction>
#include <QCheckBox>
#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QFileInfo>
#include <QFont>
#include <QKeySequence>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStringList>
#include <QTabWidget>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace {
// Indici delle schede del pannello area (ordine di addTab in buildUi).
constexpr int kTabZone = 0;
constexpr int kTabRooms = 1;
constexpr int kTabMobs = 2;
constexpr int kTabObjs = 3;
constexpr int kTabShops = 4;
constexpr int kTabSpecial = 5;
constexpr int kTabValidation = 6;
}  // namespace

AreaPanel::AreaPanel(const eleutheria::Catalog& catalog, eleutheria::Area area,
                     const QString& base_path, QWidget* parent)
    : QWidget(parent), catalog_(catalog), area_(std::move(area)), base_path_(base_path) {
  area_.dirty = false;
  buildUi();
  room_editor_->setArea(&area_);
  spe_editor_->setArea(&area_);
  spe_editor_->load(area_.specials);
  shop_editor_->setArea(&area_);
  shop_editor_->load(area_.shops);
  applyWorkspaceIndexToEditors();
  refreshLists();
  // La scheda Zone e' la prima: mostra subito i dati generali dell'area.
  if(zone_list_->count() > 0) {
    zone_list_->setCurrentRow(0);
  }
}

QString AreaPanel::folderName() const {
  return base_path_.isEmpty() ? QString() : QFileInfo(base_path_).fileName();
}

QString AreaPanel::displayName() const {
  QString name = QString::fromStdString(area_.meta.name);
  if(name.isEmpty()) {
    name = folderName();
  }
  if(name.isEmpty()) {
    name = QStringLiteral("Nuova area");
  }
  if(area_.dirty) {
    name += QStringLiteral(" *");
  }
  return name;
}

bool AreaPanel::isDirty() const {
  return area_.dirty;
}

void AreaPanel::buildUi() {
  auto* root = new QVBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  // Barra comandi del pannello: agisce solo su QUESTA area.
  toolbar_ = new QToolBar(this);
  toolbar_->setObjectName(QStringLiteral("areaPanelToolbar"));
  toolbar_->setToolButtonStyle(Qt::ToolButtonTextOnly);
  toolbar_->addAction(QStringLiteral("Salva"), this, [this]() { save(); });
  toolbar_->addAction(QStringLiteral("Valida"), this, &AreaPanel::validate);
  toolbar_->addSeparator();
  toolbar_->addAction(QStringLiteral("+ Stanza"), this, &AreaPanel::addRoom);
  toolbar_->addAction(QStringLiteral("+ Mob"), this, &AreaPanel::addMob);
  toolbar_->addAction(QStringLiteral("+ Oggetto"), this, &AreaPanel::addObj);
  toolbar_->addAction(appTr("shop.toolbar_add"), this, &AreaPanel::addShop);
  toolbar_->addAction(QStringLiteral("Elimina"), this, &AreaPanel::deleteCurrent);
  toolbar_->addSeparator();
  toolbar_->addAction(QStringLiteral("Chiudi area"), this, &AreaPanel::closeRequested);

  // A destra: impaginazione dei testi (limite caratteri per riga e giustificazione).
  auto* spacer = new QWidget(toolbar_);
  spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  toolbar_->addWidget(spacer);
  auto* fmt_box = new QWidget(toolbar_);
  auto* fmt_layout = new QHBoxLayout(fmt_box);
  fmt_layout->setContentsMargins(6, 0, 6, 0);
  fmt_layout->setSpacing(6);
  fmt_layout->addWidget(new QLabel(QStringLiteral("Caratteri per riga:"), fmt_box));
  auto* width_spin = new QSpinBox(fmt_box);
  width_spin->setRange(0, 512);
  width_spin->setSpecialValueText(QStringLiteral("nessun limite"));
  installSpinBoxWheelGuard(width_spin);
  width_spin->setToolTip(QStringLiteral(
      "Limite caratteri per riga delle descrizioni. Scrivendo si va a capo da soli;\n"
      "cambiando il valore il testo che stai guardando viene reimpaginato.\n"
      "Per un nuovo paragrafo lascia una riga vuota (Invio due volte)."));
  auto* justify_box = new QCheckBox(QStringLiteral("Giustifica"), fmt_box);
  justify_box->setToolTip(QStringLiteral(
      "Riempie le righe di spazi fino al limite (tranne l'ultima di ogni paragrafo)."));
  fmt_layout->addWidget(width_spin);
  fmt_layout->addWidget(justify_box);
  toolbar_->addWidget(fmt_box);
  auto sync = [width_spin, justify_box]() {
    const auto& fmt = MudTextFormat::instance();
    const QSignalBlocker b1(width_spin);
    const QSignalBlocker b2(justify_box);
    width_spin->setValue(fmt.maxLength());
    justify_box->setChecked(fmt.justify());
    justify_box->setEnabled(fmt.maxLength() > 0);
  };
  sync();
  connect(&MudTextFormat::instance(), &MudTextFormat::changed, fmt_box, sync);
  connect(width_spin, qOverload<int>(&QSpinBox::valueChanged), fmt_box, [justify_box](int v) {
    MudTextFormat::instance().set(v, justify_box->isChecked());
  });
  connect(justify_box, &QCheckBox::toggled, fmt_box, [width_spin](bool on) {
    MudTextFormat::instance().set(width_spin->value(), on);
  });
  root->addWidget(toolbar_);

  tabs_ = new QTabWidget(this);
  root->addWidget(tabs_, 1);

  auto make_page = [&](QListWidget** list, QWidget* editor, bool colored_list) {
    auto* page = new QWidget(this);
    auto* split = new QSplitter(Qt::Horizontal, page);
    *list = new QListWidget(split);
    (*list)->setMinimumWidth(240);
    if(colored_list) {
      (*list)->setItemDelegate(new MudColorListDelegate(*list));
    }
    auto* right = new QWidget(split);
    auto* right_layout = new QVBoxLayout(right);
    right_layout->setContentsMargins(4, 4, 4, 4);
    right_layout->addWidget(editor);
    split->addWidget(*list);
    split->addWidget(right);
    split->setStretchFactor(1, 1);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(split);
    return page;
  };

  room_editor_ = new RoomEditor(catalog_, this);
  mob_editor_ = new MobEditor(catalog_, this);
  obj_editor_ = new ObjEditor(catalog_, this);
  zone_editor_ = new ZoneEditor(this);
  spe_editor_ = new SpeEditor(this);
  shop_editor_ = new ShopEditor(catalog_, this);

  connect(room_editor_, &RoomEditor::areaResetsChanged, this, [this]() {
    markDirty();
    if(current_room_) {
      area_.dirty_rooms.insert(*current_room_);
    }
    // I reset vivono nella zona: marca tutte le zone (di solito una)
    for(const auto& [num, _] : area_.zones) {
      area_.dirty_zones.insert(num);
    }
    if(current_zone_ && area_.zones.count(*current_zone_)) {
      zone_editor_->load(area_.zones.at(*current_zone_));
    }
  });
  connect(room_editor_, &RoomEditor::externalExitRequested, this,
          &AreaPanel::externalExitRequested);
  connect(room_editor_, &RoomEditor::navigateRequested, this, [this](QChar kind, qint64 vnum) {
    applyCurrentEditor();
    if(kind == QLatin1Char('R') && area_.rooms.count(vnum)) {
      current_room_ = vnum;
      tabs_->setCurrentIndex(kTabRooms);
      refreshLists();
      room_editor_->setArea(&area_);
      room_editor_->load(area_.rooms.at(vnum));
    } else if(kind == QLatin1Char('M') && area_.mobiles.count(vnum)) {
      current_mob_ = vnum;
      tabs_->setCurrentIndex(kTabMobs);
      refreshLists();
      mob_editor_->load(area_.mobiles.at(vnum));
    } else if(kind == QLatin1Char('O') && area_.objects.count(vnum)) {
      current_obj_ = vnum;
      tabs_->setCurrentIndex(kTabObjs);
      refreshLists();
      obj_editor_->load(area_.objects.at(vnum));
    }
  });

  // Ordine: Zone (dati generali dell'area) per prima, poi i contenuti.
  tabs_->addTab(make_page(&zone_list_, zone_editor_, false), QStringLiteral("Zone"));
  tabs_->addTab(make_page(&room_list_, room_editor_, true), QStringLiteral("Stanze"));
  tabs_->addTab(make_page(&mob_list_, mob_editor_, true), QStringLiteral("Mob"));
  tabs_->addTab(make_page(&obj_list_, obj_editor_, true), QStringLiteral("Oggetti"));
  tabs_->addTab(shop_editor_, appTr("tab.shops"));
  tabs_->addTab(spe_editor_, QStringLiteral("Special"));

  validation_tab_ = new QWidget(this);
  auto* validation_layout = new QVBoxLayout(validation_tab_);
  auto* validation_top = new QHBoxLayout;
  auto* validate_button = new QPushButton(appTr("menu.validate_area"), validation_tab_);
  validation_summary_ = new QLabel(appTr("validation.hint"), validation_tab_);
  validation_summary_->setWordWrap(true);
  validation_top->addWidget(validate_button);
  validation_top->addWidget(validation_summary_, 1);
  validation_layout->addLayout(validation_top);
  validation_list_ = new QListWidget(validation_tab_);
  validation_layout->addWidget(validation_list_, 1);
  tabs_->addTab(validation_tab_, appTr("tab.validation"));
  connect(validate_button, &QPushButton::clicked, this, &AreaPanel::validate);
  connect(validation_list_, &QListWidget::itemDoubleClicked, this,
          &AreaPanel::onValidationIssueActivated);

  connect(room_list_, &QListWidget::currentRowChanged, this, &AreaPanel::onRoomSelected);
  connect(mob_list_, &QListWidget::currentRowChanged, this, &AreaPanel::onMobSelected);
  connect(obj_list_, &QListWidget::currentRowChanged, this, &AreaPanel::onObjSelected);
  connect(zone_list_, &QListWidget::currentRowChanged, this, &AreaPanel::onZoneSelected);

  connect(room_editor_, &RoomEditor::edited, this, [this]() {
    markDirty();
    if(current_room_) {
      area_.dirty_rooms.insert(*current_room_);
    }
  });
  connect(mob_editor_, &MobEditor::edited, this, [this]() {
    markDirty();
    if(current_mob_) {
      area_.dirty_mobs.insert(*current_mob_);
    }
  });
  connect(obj_editor_, &ObjEditor::edited, this, [this]() {
    markDirty();
    if(current_obj_) {
      area_.dirty_objects.insert(*current_obj_);
    }
  });
  connect(zone_editor_, &ZoneEditor::edited, this, [this]() {
    markDirty();
    if(current_zone_) {
      area_.dirty_zones.insert(*current_zone_);
    }
  });
  connect(spe_editor_, &SpeEditor::edited, this, &AreaPanel::onSpeEdited);
  connect(shop_editor_, &ShopEditor::edited, this, &AreaPanel::onShopEdited);
}

void AreaPanel::setWorkspaceIndex(eleutheria::WorkspaceEntityIndex* index, bool ready) {
  workspace_index_ = index;
  workspace_index_ready_ = ready && index != nullptr;
  applyWorkspaceIndexToEditors();
}

void AreaPanel::setMaxLineLength(int max_length) {
  room_editor_->setMaxLineLength(max_length);
  mob_editor_->setMaxLineLength(max_length);
  obj_editor_->setMaxLineLength(max_length);
}

void AreaPanel::applyWorkspaceIndexToEditors() {
  const QString folder = folderName();
  if(workspace_index_ready_) {
    workspace_index_->overlay_area(area_, folder.toStdString());
  }
  const eleutheria::WorkspaceEntityIndex* idx =
      workspace_index_ready_ ? workspace_index_ : nullptr;
  room_editor_->setWorkspaceIndex(idx, folder);
  spe_editor_->setWorkspaceIndex(idx, folder);
  spe_editor_->setArea(&area_);
  shop_editor_->setWorkspaceIndex(idx, folder);
  shop_editor_->setArea(&area_);
}

QString AreaPanel::countsText() const {
  return QStringLiteral("%1 — Stanze: %2   Mob: %3   Oggetti: %4   Zone: %5   Shop: %6   Spe: %7")
      .arg(displayName())
      .arg(area_.rooms.size())
      .arg(area_.mobiles.size())
      .arg(area_.objects.size())
      .arg(area_.zones.size())
      .arg(area_.shops.size())
      .arg(area_.specials.size());
}

MudColorTextEdit* AreaPanel::focusedMudField() const {
  if(auto* f = room_editor_->focusedMudField()) {
    return f;
  }
  if(auto* f = mob_editor_->focusedMudField()) {
    return f;
  }
  if(auto* f = obj_editor_->focusedMudField()) {
    return f;
  }
  return shop_editor_->focusedMudField();
}

void AreaPanel::refreshLists() {
  const QSignalBlocker block_rooms(room_list_);
  const QSignalBlocker block_mobs(mob_list_);
  const QSignalBlocker block_objs(obj_list_);
  const QSignalBlocker block_zones(zone_list_);

  const QFont mono(QStringLiteral("Menlo"), 11);
  for(auto* list : {room_list_, mob_list_, obj_list_, zone_list_}) {
    list->setFont(mono);
    list->setUniformItemSizes(true);
    list->clear();
  }

  for(const auto& [vnum, room] : area_.rooms) {
    auto* item = new QListWidgetItem;
    setMudListItemData(item, static_cast<long>(vnum), room.name);
    item->setToolTip(QString::fromStdString(eleutheria::strip_mud_colors(room.name)));
    room_list_->addItem(item);
  }
  for(const auto& [vnum, mob] : area_.mobiles) {
    auto* item = new QListWidgetItem;
    const std::string label =
        mob.short_descr.empty() ? mob.name : mob.short_descr;
    setMudListItemData(item, static_cast<long>(vnum), label);
    mob_list_->addItem(item);
  }
  for(const auto& [vnum, obj] : area_.objects) {
    auto* item = new QListWidgetItem;
    const std::string label =
        obj.short_description.empty() ? obj.name : obj.short_description;
    setMudListItemData(item, static_cast<long>(vnum), label);
    obj_list_->addItem(item);
  }
  for(const auto& [num, zone] : area_.zones) {
    auto* item = new QListWidgetItem(QString::fromStdString(eleutheria::zone_list_label(zone)));
    item->setData(Qt::UserRole, num);
    zone_list_->addItem(item);
  }

  auto select_by_id = [](QListWidget* list, qint64 id) {
    for(int i = 0; i < list->count(); ++i) {
      if(list->item(i)->data(Qt::UserRole).toLongLong() == id) {
        list->setCurrentRow(i);
        return;
      }
    }
  };
  if(current_room_) {
    select_by_id(room_list_, *current_room_);
  }
  if(current_mob_) {
    select_by_id(mob_list_, *current_mob_);
  }
  if(current_obj_) {
    select_by_id(obj_list_, *current_obj_);
  }
  if(current_zone_) {
    select_by_id(zone_list_, *current_zone_);
  }
  emit titleChanged();
}

void AreaPanel::markDirty() {
  // Sempre: area_.dirty puo' essere gia' stato messo da apply_exit senza aggiornare il titolo.
  area_.dirty = true;
  emit titleChanged();
}

bool AreaPanel::save() {
  applyCurrentEditor();
  refreshLists();
  if(base_path_.isEmpty()) {
    return saveAs();
  }
  try {
    eleutheria::save_area(area_, base_path_.toStdString());
    area_.dirty = false;
    emit titleChanged();
    emit statusMessage(QStringLiteral("Area salvata: %1").arg(displayName()), 3000);
    return true;
  } catch(const std::exception& e) {
    QMessageBox::critical(this, QStringLiteral("Errore salvataggio"), QString::fromUtf8(e.what()));
    return false;
  }
}

bool AreaPanel::saveAs() {
  const QString suggested = QString::fromStdString(area_.meta.name);
  const QString start = base_path_.isEmpty() ? QString() : QFileInfo(base_path_).absolutePath();
  const QString path = eleutheria_ui::chooseSaveFile(
      this, QStringLiteral("Salva area come"), QStringLiteral("Area (*.ele)"), start,
      (suggested.isEmpty() ? QStringLiteral("area") : suggested) + QStringLiteral(".ele"));
  if(path.isEmpty()) {
    return false;
  }
  QString base = path;
  if(base.endsWith(QStringLiteral(".ele"), Qt::CaseInsensitive)) {
    base.chop(4);
  }
  base_path_ = base;
  return save();
}

bool AreaPanel::maybeSave() {
  applyCurrentEditor();
  if(!area_.dirty) {
    return true;
  }
  const auto ans = QMessageBox::question(
      this, QStringLiteral("Salvare?"),
      QStringLiteral("L'area \"%1\" ha modifiche non salvate. Salvare?")
          .arg(QString::fromStdString(area_.meta.name)),
      QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
  if(ans == QMessageBox::Cancel) {
    return false;
  }
  if(ans == QMessageBox::Save) {
    return save();
  }
  return true;
}

void AreaPanel::validate() {
  applyCurrentEditor();
  applyWorkspaceIndexToEditors();
  const auto* idx = workspace_index_ready_ ? workspace_index_ : nullptr;
  eleutheria::ValidationOptions options;
  options.max_line_length = MudTextFormat::instance().maxLength();
  for(const QString& name : loadExtraSpecialProcList()) {
    options.known_special_procs.insert(name.toStdString());
  }
  // Baseline Server (embedded) + lista extra QSettings: nomi assenti -> warning.
  const eleutheria::ValidationReport report =
      eleutheria::validate_area_report(area_, idx, options);
  showValidation(report);
}

void AreaPanel::showValidation(const eleutheria::ValidationReport& report) {
  validation_issues_ = report.issues;
  validation_list_->clear();

  if(validation_issues_.empty()) {
    validation_list_->addItem(appTr("validation.none"));
    validation_summary_->setText(appTr("validation.none"));
  } else {
    std::map<std::string, std::vector<std::size_t>> indices_by_kind;
    for(std::size_t i = 0; i < validation_issues_.size(); ++i) {
      indices_by_kind[validation_issues_[i].kind].push_back(i);
    }

    auto* summary = new QListWidgetItem(
        appTr("validation.summary_list",
              QString::number(static_cast<qulonglong>(report.error_count())),
              QString::number(static_cast<qulonglong>(report.warning_count())),
              QString::number(static_cast<qulonglong>(report.info_count()))));
    summary->setFlags(Qt::NoItemFlags);
    validation_list_->addItem(summary);
    validation_summary_->setText(summary->text());

    std::vector<std::string> kinds;
    kinds.reserve(indices_by_kind.size());
    for(const auto& [kind, _] : indices_by_kind) {
      kinds.push_back(kind);
    }
    const auto kind_key = [](const std::string& kind) {
      static const char* order[] = {"english_text", "room", "mob", "obj",
                                    "zone",         "shop", "spe", "reset"};
      for(int i = 0; i < static_cast<int>(sizeof(order) / sizeof(order[0])); ++i) {
        if(kind == order[i]) {
          return i;
        }
      }
      return 1000;
    };
    std::sort(kinds.begin(), kinds.end(), [&](const std::string& a, const std::string& b) {
      const int ka = kind_key(a);
      const int kb = kind_key(b);
      if(ka != kb) {
        return ka < kb;
      }
      return a < b;
    });

    for(const std::string& kind : kinds) {
      const auto& indices = indices_by_kind[kind];
      auto* header = new QListWidgetItem(
          QStringLiteral("— %1 (%2) —")
              .arg(validationCategoryTitle(kind))
              .arg(static_cast<qlonglong>(indices.size())));
      header->setFlags(Qt::NoItemFlags);
      QFont header_font = header->font();
      header_font.setBold(true);
      header->setFont(header_font);
      validation_list_->addItem(header);

      for(std::size_t i : indices) {
        const auto& issue = validation_issues_[i];
        const char* level =
            issue.severity == eleutheria::ValidationIssue::Severity::Error   ? "ERRORE"
            : issue.severity == eleutheria::ValidationIssue::Severity::Warning ? "AVVISO"
                                                                               : "INFO";
        QString text = QStringLiteral("[%1] %2")
                           .arg(QString::fromUtf8(level), QString::fromStdString(issue.message));
        if(issue.vnum >= 0) {
          text += QStringLiteral(" (#%1)").arg(issue.vnum);
        }
        auto* item = new QListWidgetItem(text, validation_list_);
        item->setData(Qt::UserRole, static_cast<qlonglong>(i));
        if(issue.severity == eleutheria::ValidationIssue::Severity::Error) {
          item->setForeground(Qt::red);
        } else if(issue.severity == eleutheria::ValidationIssue::Severity::Warning) {
          item->setForeground(QColor(180, 120, 0));
        } else {
          item->setForeground(QColor(90, 90, 90));
        }
      }
    }
  }

  tabs_->setCurrentWidget(validation_tab_);

  showValidationReportDialog(this, report, appTr("validation.title"),
                             appTr("validation.report_context"), base_path_,
                             editorValidationLogPath());

  if(report.ok()) {
    if(report.warning_count() + report.info_count() > 0) {
      emit statusMessage(
          appTr("validation.status_ok_warn",
                QString::number(
                    static_cast<qulonglong>(report.warning_count() + report.info_count()))),
          5000);
    } else {
      emit statusMessage(appTr("validation.status_ok"), 4000);
    }
  } else {
    emit statusMessage(
        appTr("validation.status_errors",
              QString::number(static_cast<qulonglong>(report.error_count()))),
        6000);
  }
}

void AreaPanel::onValidationIssueActivated(QListWidgetItem* item) {
  if(item == nullptr) {
    return;
  }
  const int index = static_cast<int>(item->data(Qt::UserRole).toLongLong());
  if(index < 0 || index >= static_cast<int>(validation_issues_.size())) {
    return;
  }
  navigateToIssue(validation_issues_[static_cast<std::size_t>(index)]);
}

void AreaPanel::navigateToIssue(const eleutheria::ValidationIssue& issue) {
  applyCurrentEditor();
  if(issue.kind == "room") {
    if(!selectRoomByVnum(issue.vnum)) {
      tabs_->setCurrentIndex(kTabRooms);
    }
    return;
  }
  if(issue.kind == "mob") {
    if(!selectMobByVnum(issue.vnum)) {
      tabs_->setCurrentIndex(kTabMobs);
    }
    return;
  }
  if(issue.kind == "obj" || issue.kind == "object") {
    if(!selectObjByVnum(issue.vnum)) {
      tabs_->setCurrentIndex(kTabObjs);
    }
    return;
  }
  if(issue.kind == "zone" || issue.kind == "reset") {
    if(!selectZoneByNum(static_cast<int>(issue.vnum))) {
      tabs_->setCurrentIndex(kTabZone);
    }
    return;
  }
  if(issue.kind == "shop") {
    // issue.vnum = keeper del negozio (chiave della mappa shops).
    if(!selectShopByKeeper(issue.vnum)) {
      tabs_->setCurrentIndex(kTabShops);
    }
    return;
  }
  if(issue.kind == "spe" || issue.kind == "special") {
    tabs_->setCurrentIndex(kTabSpecial);
    return;
  }
}

bool AreaPanel::selectRoomByVnum(std::int64_t vnum) {
  if(!area_.rooms.count(vnum)) {
    return false;
  }
  current_room_ = vnum;
  tabs_->setCurrentIndex(kTabRooms);
  refreshLists();
  room_editor_->setArea(&area_);
  room_editor_->load(area_.rooms.at(vnum));
  return true;
}

bool AreaPanel::selectMobByVnum(std::int64_t vnum) {
  if(!area_.mobiles.count(vnum)) {
    return false;
  }
  current_mob_ = vnum;
  tabs_->setCurrentIndex(kTabMobs);
  refreshLists();
  mob_editor_->load(area_.mobiles.at(vnum));
  return true;
}

bool AreaPanel::selectObjByVnum(std::int64_t vnum) {
  if(!area_.objects.count(vnum)) {
    return false;
  }
  current_obj_ = vnum;
  tabs_->setCurrentIndex(kTabObjs);
  refreshLists();
  obj_editor_->load(area_.objects.at(vnum));
  return true;
}

bool AreaPanel::selectShopByKeeper(std::int64_t keeper) {
  if(!area_.shops.count(keeper)) {
    return false;
  }
  tabs_->setCurrentIndex(kTabShops);
  return shop_editor_->selectShop(keeper);
}

bool AreaPanel::selectZoneByNum(int zone_num) {
  if(!area_.zones.count(zone_num)) {
    return false;
  }
  current_zone_ = zone_num;
  tabs_->setCurrentIndex(kTabZone);
  refreshLists();
  zone_editor_->load(area_.zones.at(zone_num));
  return true;
}

void AreaPanel::applyCurrentEditor() {
  // Non chiamare refreshLists() qui: distruggerebbe gli item della lista
  // mentre e' ancora in corso currentRowChanged → crash.
  if(current_room_) {
    const eleutheria::Room* previous =
        area_.rooms.count(*current_room_) ? &area_.rooms.at(*current_room_) : nullptr;
    auto room = room_editor_->save(previous);
    if(room.vnum != *current_room_) {
      area_.rooms.erase(*current_room_);
      area_.dirty_rooms.erase(*current_room_);
      area_.dirty_rooms.insert(room.vnum);
      current_room_ = room.vnum;
    } else if(previous != nullptr) {
      eleutheria::preserve_flag_tokens(room, *previous);
    }
    area_.rooms[room.vnum] = room;
  }
  if(current_mob_) {
    const eleutheria::Mobile* previous =
        area_.mobiles.count(*current_mob_) ? &area_.mobiles.at(*current_mob_) : nullptr;
    auto mob = mob_editor_->save(previous);
    if(mob.vnum != *current_mob_) {
      area_.mobiles.erase(*current_mob_);
      area_.dirty_mobs.erase(*current_mob_);
      area_.dirty_mobs.insert(mob.vnum);
      current_mob_ = mob.vnum;
    } else if(previous != nullptr) {
      eleutheria::preserve_flag_tokens(mob, *previous);
    }
    area_.mobiles[mob.vnum] = mob;
  }
  if(current_obj_) {
    const eleutheria::GameObject* previous =
        area_.objects.count(*current_obj_) ? &area_.objects.at(*current_obj_) : nullptr;
    auto obj = obj_editor_->save(previous);
    if(obj.vnum != *current_obj_) {
      area_.objects.erase(*current_obj_);
      area_.dirty_objects.erase(*current_obj_);
      area_.dirty_objects.insert(obj.vnum);
      current_obj_ = obj.vnum;
    } else if(previous != nullptr) {
      eleutheria::preserve_flag_tokens(obj, *previous);
    }
    area_.objects[obj.vnum] = obj;
  }
  if(current_zone_) {
    auto zone = zone_editor_->save();
    if(zone.number != *current_zone_) {
      area_.zones.erase(*current_zone_);
      area_.dirty_zones.erase(*current_zone_);
      area_.dirty_zones.insert(zone.number);
      current_zone_ = zone.number;
    }
    area_.zones[zone.number] = zone;
  }
  area_.specials = spe_editor_->save();
  area_.shops = shop_editor_->save();
}

void AreaPanel::onShopEdited() {
  area_.shops = shop_editor_->save();
  area_.shops_dirty = true;
  markDirty();
}

void AreaPanel::addShop() {
  applyCurrentEditor();
  tabs_->setCurrentIndex(kTabShops);
  shop_editor_->addShop();
}

void AreaPanel::onSpeEdited() {
  area_.specials = spe_editor_->save();
  area_.specials_dirty = true;
  markDirty();
  emit titleChanged();
}

void AreaPanel::onRoomSelected() {
  if(room_list_->currentItem() == nullptr) {
    return;
  }
  const auto vnum = room_list_->currentItem()->data(Qt::UserRole).toLongLong();
  applyCurrentEditor();
  const auto it = area_.rooms.find(vnum);
  if(it == area_.rooms.end()) {
    return;
  }
  current_room_ = vnum;
  room_editor_->setArea(&area_);
  room_editor_->load(it->second);
}

void AreaPanel::onMobSelected() {
  if(mob_list_->currentItem() == nullptr) {
    return;
  }
  const auto vnum = mob_list_->currentItem()->data(Qt::UserRole).toLongLong();
  applyCurrentEditor();
  const auto it = area_.mobiles.find(vnum);
  if(it == area_.mobiles.end()) {
    return;
  }
  current_mob_ = vnum;
  mob_editor_->load(it->second);
}

void AreaPanel::onObjSelected() {
  if(obj_list_->currentItem() == nullptr) {
    return;
  }
  const auto vnum = obj_list_->currentItem()->data(Qt::UserRole).toLongLong();
  applyCurrentEditor();
  const auto it = area_.objects.find(vnum);
  if(it == area_.objects.end()) {
    return;
  }
  current_obj_ = vnum;
  obj_editor_->load(it->second);
}

void AreaPanel::onZoneSelected() {
  if(zone_list_->currentItem() == nullptr) {
    return;
  }
  const int num = zone_list_->currentItem()->data(Qt::UserRole).toInt();
  applyCurrentEditor();
  const auto it = area_.zones.find(num);
  if(it == area_.zones.end()) {
    return;
  }
  current_zone_ = num;
  zone_editor_->load(it->second);
}

void AreaPanel::addRoom() {
  applyCurrentEditor();
  const std::int64_t vnum = area_.rooms.empty() ? 1 : (area_.rooms.rbegin()->first + 1);
  eleutheria::Room room;
  room.vnum = vnum;
  room.name = "Nuova stanza";
  room.description = "Descrizione.\n";
  area_.rooms[vnum] = room;
  area_.dirty_rooms.insert(vnum);
  for(auto& [num, zone] : area_.zones) {
    if(vnum > zone.top) {
      zone.top = static_cast<int>(vnum);
      area_.dirty_zones.insert(num);
    }
  }
  current_room_ = vnum;
  markDirty();
  refreshLists();
  room_editor_->setArea(&area_);
  room_editor_->load(area_.rooms.at(vnum));
  tabs_->setCurrentIndex(kTabRooms);
}

void AreaPanel::addMob() {
  applyCurrentEditor();
  const std::int64_t vnum = area_.mobiles.empty() ? 1 : (area_.mobiles.rbegin()->first + 1);
  eleutheria::Mobile mob;
  mob.vnum = vnum;
  mob.name = "nuovo mob";
  mob.short_descr = "un nuovo mob";
  mob.long_descr = "Un nuovo mob e' qui.\n";
  mob.letter = 'A';
  mob.gold_exp_race_form = true;
  area_.mobiles[vnum] = mob;
  area_.dirty_mobs.insert(vnum);
  current_mob_ = vnum;
  markDirty();
  refreshLists();
  mob_editor_->load(area_.mobiles.at(vnum));
  tabs_->setCurrentIndex(kTabMobs);
}

void AreaPanel::addObj() {
  applyCurrentEditor();
  const std::int64_t vnum = area_.objects.empty() ? 1 : (area_.objects.rbegin()->first + 1);
  eleutheria::GameObject obj;
  obj.vnum = vnum;
  obj.name = "nuovo oggetto";
  obj.short_description = "un nuovo oggetto";
  obj.description = "Un nuovo oggetto e' qui.";
  obj.type_flag = 15;
  area_.objects[vnum] = obj;
  area_.dirty_objects.insert(vnum);
  current_obj_ = vnum;
  markDirty();
  refreshLists();
  obj_editor_->load(area_.objects.at(vnum));
  tabs_->setCurrentIndex(kTabObjs);
}

void AreaPanel::deleteCurrent() {
  const int tab = tabs_->currentIndex();
  if(tab == kTabRooms && current_room_) {
    area_.dirty_rooms.erase(*current_room_);
    area_.rooms.erase(*current_room_);
    current_room_.reset();
    room_editor_->clear();
  } else if(tab == kTabMobs && current_mob_) {
    area_.dirty_mobs.erase(*current_mob_);
    area_.mobiles.erase(*current_mob_);
    current_mob_.reset();
    mob_editor_->clear();
  } else if(tab == kTabObjs && current_obj_) {
    area_.dirty_objects.erase(*current_obj_);
    area_.objects.erase(*current_obj_);
    current_obj_.reset();
    obj_editor_->clear();
  } else if(tab == kTabShops) {
    shop_editor_->removeSelected();  // chiede conferma ed emette edited()
    return;
  } else if(tab == kTabZone && current_zone_) {
    area_.dirty_zones.erase(*current_zone_);
    area_.zones.erase(*current_zone_);
    current_zone_.reset();
    zone_editor_->clear();
  } else {
    return;
  }
  markDirty();
  refreshLists();
}

bool AreaPanel::applyExternalExit(std::int64_t room, int dir, const eleutheria::Exit& exit,
                                  int state) {
  applyCurrentEditor();
  if(!exit_ui::apply_exit(area_, room, dir, exit, static_cast<exit_ui::SpawnState>(state))) {
    return false;
  }
  if(current_room_ && *current_room_ == room && area_.rooms.count(room)) {
    room_editor_->setArea(&area_);
    room_editor_->load(area_.rooms.at(room));
  }
  if(current_zone_ && area_.zones.count(*current_zone_)) {
    zone_editor_->load(area_.zones.at(*current_zone_));
  }
  markDirty();
  emit titleChanged();
  return true;
}

// ---------------------------------------------------------------------------
// Strumenti (menu Strumenti)
// ---------------------------------------------------------------------------

void AreaPanel::reloadSelectedEditors() {
  // Dopo un'operazione che tocca direttamente area_: riallinea i moduli aperti, cosi' il
  // prossimo applyCurrentEditor() non riscrive i valori vecchi.
  if(current_room_ && area_.rooms.count(*current_room_)) {
    room_editor_->setArea(&area_);
    room_editor_->load(area_.rooms.at(*current_room_));
  }
  if(current_zone_ && area_.zones.count(*current_zone_)) {
    zone_editor_->load(area_.zones.at(*current_zone_));
  }
}

void AreaPanel::alignExitDescriptions() {
  applyCurrentEditor();
  const eleutheria::ExitAlignmentReport report =
      eleutheria::align_all_inbound_exit_descriptions(area_);
  if(report.exits_aligned > 0) {
    reloadSelectedEditors();
    markDirty();
  }

  const QString summary =
      appTr("tools.align_exits_result")
          .arg(QString::number(static_cast<qulonglong>(report.exits_checked)),
               QString::number(static_cast<qulonglong>(report.exits_aligned)),
               QString::number(static_cast<qulonglong>(report.exits_already_ok)),
               QString::number(static_cast<qulonglong>(report.exits_missing_destination)));
  emit statusMessage(summary, 6000);

  if(report.changes.empty()) {
    return;
  }
  QStringList lines;
  constexpr std::size_t kMaxLines = 300;
  for(std::size_t i = 0; i < report.changes.size() && i < kMaxLines; ++i) {
    const auto& c = report.changes[i];
    lines << QStringLiteral("#%1 -> #%2 (dir %3): \"%4\" => \"%5\"")
                 .arg(c.from_vnum)
                 .arg(c.to_vnum)
                 .arg(c.direction)
                 .arg(QString::fromStdString(c.old_description),
                      QString::fromStdString(c.new_description));
  }
  if(report.changes.size() > kMaxLines) {
    lines << QStringLiteral("...");
  }
  QMessageBox box(QMessageBox::Information, appTr("tools.align_exits_title"), summary, QMessageBox::Ok,
                  this);
  box.setDetailedText(lines.join(QLatin1Char('\n')));
  box.exec();
}

void AreaPanel::syncZoneResetComments() {
  applyCurrentEditor();
  const bool changed = eleutheria::sync_all_zone_reset_comments(area_);
  if(changed) {
    reloadSelectedEditors();
    markDirty();
  }
  emit statusMessage(changed ? appTr("tools.zone_comments_synced")
                             : appTr("tools.zone_comments_ok"),
                     5000);
}

void AreaPanel::normalizeCurrentRoomAscii() {
  if(!current_room_) {
    emit statusMessage(appTr("tools.need_room"), 4000);
    return;
  }
  const bool changed = room_editor_->normalizeMudAsciiAllFields();
  emit statusMessage(changed ? appTr("status.ascii_fixed") : appTr("status.ascii_unchanged"), 4000);
}
