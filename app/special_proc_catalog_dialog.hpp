#pragma once

#include <QDialog>
#include <QSet>
#include <QString>
#include <QStringList>

class QLineEdit;
class QListWidget;
class QLabel;

/** Nomi extra di special proc (WIP / non ancora nel Server), salvati in QSettings. */
QSet<QString> loadExtraSpecialProcs();
QStringList loadExtraSpecialProcList();
void saveExtraSpecialProcs(const QStringList& names);

/**
 * Dialog semplice per modificare la lista extra di special proc.
 * Chiave QSettings (NebbieArcane/Izanagi): specials/extraProcs.
 */
class SpecialProcCatalogDialog : public QDialog {
  Q_OBJECT
 public:
  explicit SpecialProcCatalogDialog(QWidget* parent = nullptr);

  /** True se l'utente ha confermato e la lista e' stata salvata. */
  bool saved() const { return saved_; }
  QStringList extraNames() const;

 private slots:
  void addName();
  void removeSelected();
  void acceptAndSave();

 private:
  void updateStatus();

  QListWidget* list_ = nullptr;
  QLineEdit* name_edit_ = nullptr;
  QLabel* status_ = nullptr;
  bool saved_ = false;
};
