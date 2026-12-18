#pragma once

#include "eleutheria/world.hpp"

#include <QString>

class QWidget;

QString validationCategoryTitle(const std::string& kind);
QString editorValidationLogPath();

QString formatValidationReport(const eleutheria::ValidationReport& report,
                               const QString& context = {}, const QString& area_path = {});

QString saveValidationReportToLog(const eleutheria::ValidationReport& report,
                                  const QString& log_path, const QString& context = {},
                                  const QString& area_path = {});

void showValidationReportDialog(QWidget* parent, const eleutheria::ValidationReport& report,
                                const QString& window_title, const QString& context = {},
                                const QString& area_path = {}, const QString& log_path = {});
