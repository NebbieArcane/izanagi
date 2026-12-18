#pragma once

#include <QString>

enum class AppLanguage {
  Italian = 0,
  English = 1,
};

AppLanguage currentAppLanguage();
void setAppLanguage(AppLanguage language);
void loadSavedAppLanguage();
void saveAppLanguage();

AppLanguage parseLanguageCode(const QString& code);
QString languageCode(AppLanguage language);

QString appTr(const char* key);
QString appTr(const char* key, const QString& arg1);
QString appTr(const char* key, const QString& arg1, const QString& arg2);
QString appTr(const char* key, const QString& arg1, const QString& arg2, const QString& arg3);

QString izanagiWindowTitle();
QString izanagiAboutText();
QString githubReleaseRepo();
QString applicationVersionLabel();
