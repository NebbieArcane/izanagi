#include "validation_report_ui.hpp"

#include "app_i18n.hpp"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>
#include <map>
#include <vector>

namespace {

const char* kKindOrder[] = {"english_text", "room", "mob", "obj", "zone", "shop", "spe", "reset"};

int kindSortKey(const std::string& kind) {
  for(int i = 0; i < static_cast<int>(sizeof(kKindOrder) / sizeof(kKindOrder[0])); ++i) {
    if(kind == kKindOrder[i]) {
      return i;
    }
  }
  return 1000;
}

QString configDirectory() {
  QString base = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  if(base.isEmpty()) {
    base = QDir::homePath() + QStringLiteral("/.config/NebbieArcane");
  }
  QDir().mkpath(base);
  return base;
}

const char* severityLabel(eleutheria::ValidationIssue::Severity severity) {
  switch(severity) {
  case eleutheria::ValidationIssue::Severity::Error:
    return "ERR";
  case eleutheria::ValidationIssue::Severity::Warning:
    return "WARN";
  case eleutheria::ValidationIssue::Severity::Info:
    return "INFO";
  }
  return "WARN";
}

}  // namespace

QString validationCategoryTitle(const std::string& kind) {
  if(kind == "room") {
    return appTr("validation.kind.room");
  }
  if(kind == "mob") {
    return appTr("validation.kind.mob");
  }
  if(kind == "obj" || kind == "object") {
    return appTr("validation.kind.obj");
  }
  if(kind == "zone" || kind == "reset") {
    return appTr("validation.kind.zone");
  }
  if(kind == "shop") {
    return appTr("validation.kind.shop");
  }
  if(kind == "spe" || kind == "special") {
    return appTr("validation.kind.spe");
  }
  if(kind == "english_text") {
    return appTr("validation.kind.english");
  }
  if(kind.empty()) {
    return appTr("validation.kind.other");
  }
  return QString::fromStdString(kind);
}

QString editorValidationLogPath() {
  return configDirectory() + QStringLiteral("/izanagi-validation.log");
}

QString formatValidationReport(const eleutheria::ValidationReport& report, const QString& context,
                               const QString& area_path) {
  QStringList lines;
  if(!context.isEmpty()) {
    lines << context;
  }
  if(!area_path.isEmpty()) {
    lines << appTr("validation.area_path", area_path);
  }
  lines << appTr("validation.errors", QString::number(static_cast<qulonglong>(report.error_count())));
  lines << appTr("validation.warnings",
                 QString::number(static_cast<qulonglong>(report.warning_count())));
  lines << appTr("validation.infos", QString::number(static_cast<qulonglong>(report.info_count())));
  lines << QString();

  if(report.issues.empty()) {
    lines << appTr("validation.none");
    return lines.join(QLatin1Char('\n'));
  }

  std::map<std::string, std::vector<const eleutheria::ValidationIssue*>> by_kind;
  for(const auto& issue : report.issues) {
    by_kind[issue.kind].push_back(&issue);
  }
  std::vector<std::string> kinds;
  kinds.reserve(by_kind.size());
  for(const auto& [kind, _] : by_kind) {
    kinds.push_back(kind);
  }
  std::sort(kinds.begin(), kinds.end(), [](const std::string& a, const std::string& b) {
    const int ka = kindSortKey(a);
    const int kb = kindSortKey(b);
    if(ka != kb) {
      return ka < kb;
    }
    return a < b;
  });

  for(const std::string& kind : kinds) {
    const auto& group = by_kind[kind];
    lines << QStringLiteral("— %1 (%2) —")
                 .arg(validationCategoryTitle(kind))
                 .arg(static_cast<qlonglong>(group.size()));
    for(const eleutheria::ValidationIssue* issue : group) {
      QString line =
          QStringLiteral("[%1] %2")
              .arg(QString::fromUtf8(severityLabel(issue->severity)),
                   QString::fromStdString(issue->message));
      if(issue->vnum >= 0) {
        line += QStringLiteral(" (#%1)").arg(issue->vnum);
      }
      lines << line;
    }
    lines << QString();
  }
  return lines.join(QLatin1Char('\n'));
}

QString saveValidationReportToLog(const eleutheria::ValidationReport& report,
                                  const QString& log_path, const QString& context,
                                  const QString& area_path) {
  if(log_path.isEmpty()) {
    return {};
  }

  QFile file(log_path);
  if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
    return {};
  }

  QTextStream stream(&file);
  const QString timestamp =
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
  stream << "=== " << timestamp;
  if(!context.isEmpty()) {
    stream << " — " << context;
  }
  stream << " ===\n";
  stream << formatValidationReport(report, context, area_path) << "\n\n";
  return log_path;
}

void showValidationReportDialog(QWidget* parent, const eleutheria::ValidationReport& report,
                                const QString& window_title, const QString& context,
                                const QString& area_path, const QString& log_path) {
  const QString body = formatValidationReport(report, context, area_path);
  const QString saved_log = saveValidationReportToLog(report, log_path, context, area_path);

  QDialog dialog(parent);
  dialog.setWindowTitle(window_title);
  dialog.resize(820, 520);

  auto* layout = new QVBoxLayout(&dialog);
  QString summary =
      appTr("validation.summary", QString::number(static_cast<qulonglong>(report.error_count())),
            QString::number(static_cast<qulonglong>(report.warning_count())),
            QString::number(static_cast<qulonglong>(report.info_count())));
  if(!saved_log.isEmpty()) {
    summary += QLatin1Char('\n') + appTr("validation.log_saved", saved_log);
  }
  auto* summary_label = new QLabel(summary);
  summary_label->setWordWrap(true);
  summary_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(summary_label);

  auto* text = new QPlainTextEdit;
  text->setPlainText(body);
  text->setReadOnly(true);
  text->setLineWrapMode(QPlainTextEdit::NoWrap);
  text->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
  layout->addWidget(text, 1);

  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
  auto* copy_button =
      buttons->addButton(appTr("validation.copy_all"), QDialogButtonBox::ActionRole);
  layout->addWidget(buttons);

  QObject::connect(copy_button, &QPushButton::clicked, &dialog,
                   [body]() { QApplication::clipboard()->setText(body); });
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);

  dialog.exec();
}
