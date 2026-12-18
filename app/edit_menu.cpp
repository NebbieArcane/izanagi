#include "edit_menu.hpp"

#include "app_i18n.hpp"
#include "mud_color_widgets.hpp"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QKeySequence>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QTextEdit>

namespace {

QWidget* findTextInputWidget(QWidget* start) {
  for(QWidget* widget = start; widget != nullptr; widget = widget->parentWidget()) {
    if(qobject_cast<QTextEdit*>(widget) != nullptr ||
       qobject_cast<QPlainTextEdit*>(widget) != nullptr ||
       qobject_cast<QLineEdit*>(widget) != nullptr) {
      return widget;
    }
    if(auto* combo = qobject_cast<QComboBox*>(widget)) {
      if(combo->isEditable() && combo->lineEdit() != nullptr) {
        return combo->lineEdit();
      }
    }
  }
  return nullptr;
}

template <typename Editor, typename Method>
void dispatchToEditor(Method method) {
  QWidget* widget = findTextInputWidget(QApplication::focusWidget());
  if(widget == nullptr) {
    return;
  }
  if(auto* editor = qobject_cast<Editor*>(widget)) {
    (editor->*method)();
  }
}

void undoFocusedText() {
  dispatchToEditor<QTextEdit>(&QTextEdit::undo);
  dispatchToEditor<QPlainTextEdit>(&QPlainTextEdit::undo);
  dispatchToEditor<QLineEdit>(&QLineEdit::undo);
}

void redoFocusedText() {
  dispatchToEditor<QTextEdit>(&QTextEdit::redo);
  dispatchToEditor<QPlainTextEdit>(&QPlainTextEdit::redo);
  dispatchToEditor<QLineEdit>(&QLineEdit::redo);
}

void cutFocusedText() {
  dispatchToEditor<QTextEdit>(&QTextEdit::cut);
  dispatchToEditor<QPlainTextEdit>(&QPlainTextEdit::cut);
  dispatchToEditor<QLineEdit>(&QLineEdit::cut);
}

void copyFocusedText() {
  QWidget* widget = findTextInputWidget(QApplication::focusWidget());
  if(widget == nullptr) {
    return;
  }
  if(auto* editor = qobject_cast<QTextEdit*>(widget)) {
    editor->copy();
  } else if(auto* editor = qobject_cast<QPlainTextEdit*>(widget)) {
    editor->copy();
  } else if(auto* editor = qobject_cast<QLineEdit*>(widget)) {
    editor->copy();
  }
}

void pastePlainTextIntoWidget(QWidget* widget) {
  if(widget == nullptr) {
    return;
  }
  if(auto* mud_field = qobject_cast<MudColorTextEdit*>(widget)) {
    mud_field->pastePlainText();
    return;
  }
  const QClipboard* clipboard = QApplication::clipboard();
  if(clipboard == nullptr) {
    return;
  }
  const QString text = clipboard->text();
  if(text.isEmpty()) {
    return;
  }
  if(auto* plain = qobject_cast<QPlainTextEdit*>(widget)) {
    plain->insertPlainText(text);
  } else if(auto* line = qobject_cast<QLineEdit*>(widget)) {
    line->insert(text);
  } else if(auto* rich = qobject_cast<QTextEdit*>(widget)) {
    rich->insertPlainText(text);
  }
}

void pastePlainTextFocused() {
  pastePlainTextIntoWidget(findTextInputWidget(QApplication::focusWidget()));
}

void selectAllFocusedText() {
  dispatchToEditor<QTextEdit>(&QTextEdit::selectAll);
  dispatchToEditor<QPlainTextEdit>(&QPlainTextEdit::selectAll);
  dispatchToEditor<QLineEdit>(&QLineEdit::selectAll);
}

}  // namespace

void addStandardEditMenu(QMenuBar* menu_bar) {
  if(menu_bar == nullptr) {
    return;
  }

  auto* edit_menu = menu_bar->addMenu(appTr("menu.edit"));

  auto* undo_action = edit_menu->addAction(appTr("menu.undo"));
  undo_action->setShortcut(QKeySequence::Undo);
  QObject::connect(undo_action, &QAction::triggered, undo_action, []() { undoFocusedText(); });

  auto* redo_action = edit_menu->addAction(appTr("menu.redo"));
  redo_action->setShortcut(QKeySequence::Redo);
  QObject::connect(redo_action, &QAction::triggered, redo_action, []() { redoFocusedText(); });

  edit_menu->addSeparator();

  auto* cut_action = edit_menu->addAction(appTr("menu.cut"));
  cut_action->setShortcut(QKeySequence::Cut);
  QObject::connect(cut_action, &QAction::triggered, cut_action, []() { cutFocusedText(); });

  auto* copy_action = edit_menu->addAction(appTr("menu.copy"));
  copy_action->setShortcut(QKeySequence::Copy);
  QObject::connect(copy_action, &QAction::triggered, copy_action, []() { copyFocusedText(); });

  auto* paste_action = edit_menu->addAction(appTr("menu.paste"));
  paste_action->setShortcut(QKeySequence::Paste);
  QObject::connect(paste_action, &QAction::triggered, paste_action,
                   []() { pastePlainTextFocused(); });

  auto* paste_plain_action = edit_menu->addAction(appTr("menu.paste_plain"));
  paste_plain_action->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_V));
  QObject::connect(paste_plain_action, &QAction::triggered, paste_plain_action,
                   []() { pastePlainTextFocused(); });

  edit_menu->addSeparator();

  auto* select_all_action = edit_menu->addAction(appTr("menu.select_all"));
  select_all_action->setShortcut(QKeySequence::SelectAll);
  QObject::connect(select_all_action, &QAction::triggered, select_all_action,
                   []() { selectAllFocusedText(); });
}
