#pragma once

#include "mud_color_common.hpp"

#include <QMimeData>
#include <QTextEdit>

class MudColorTextEdit : public QTextEdit {
  Q_OBJECT

 public:
  explicit MudColorTextEdit(QWidget* parent = nullptr);

  QString storageText() const { return storage_; }
  void setStorageText(const QString& text);
  void setShowColorCodes(bool show);
  bool showColorCodes() const { return show_color_codes_; }
  void setMaxLineLength(int max_length);
  int maxLineLength() const { return max_line_length_; }
  void setSingleLineMode(bool single_line);
  bool isSingleLineMode() const { return single_line_mode_; }
  void setRequireTrailingNewline(bool required);
  bool requireTrailingNewline() const { return require_trailing_newline_; }
  void refreshTrailingNewlineToolTip();

  /** A capo automatico / giustifica (usa MudTextFormat + reflow_mud_text sullo storage). */
  void setAutoWrap(bool enabled);
  bool autoWrap() const { return auto_wrap_; }
  void reflowAll();

  void insertColorCode(const QString& code);
  void pastePlainText();
  bool normalizeMudAsciiText();

 signals:
  void storageTextChanged(const QString& text);

 protected:
  void paintEvent(QPaintEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  bool event(QEvent* event) override;
  void insertFromMimeData(const QMimeData* source) override;

 private slots:
  void onContentsChanged(int position, int charsRemoved, int charsAdded);
  void onFormatChanged();
  void onShowCodesChanged(bool show);

 private:
  void replaceSelectionWithStorageText(const QString& text);
  void insertStorageTextAtCursor(const QString& text);
  void rebuildDocument(int preferred_storage_cursor = -1);
  void updateRulerState();
  void paintNewlineGuides(QPainter& painter) const;
  QTextCharFormat formatForState(const MudDisplayColorState& state) const;
  QTextCharFormat formatForDisplayedChar(const MudDisplayColorState& state, QChar ch) const;
  MudDisplayColorState color_at_storage_position(int storage_pos) const;
  QString tooltipForStoragePosition(int storage_pos) const;
  void reflowCurrentParagraph();

  QString storage_;
  QString previous_display_;
  bool show_color_codes_ = false;
  bool single_line_mode_ = false;
  bool require_trailing_newline_ = false;
  int max_line_length_ = 0;
  bool ruler_exceeded_ = false;
  bool rebuilding_ = false;
  bool auto_wrap_ = false;
  bool justify_ = false;
  bool reflowing_ = false;
};

void configure_mud_text_field(MudColorTextEdit* field);
void configureMudDescriptionField(MudColorTextEdit* field);
void configureMudSingleLineField(MudColorTextEdit* field);
void configureMudOnOwnLineField(MudColorTextEdit* field, int min_height);
void syncMudParagraphTrailingNewlinePolicy(MudColorTextEdit* field);
