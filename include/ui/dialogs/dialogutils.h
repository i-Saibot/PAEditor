#pragma once


class QLabel;
class QPushButton;
class QString;
class QWidget;

namespace ui
{

QLabel* makeLabel(const QString& text, const char* objectName, QWidget* parent);
QLabel* makeErrorLabel(QWidget* parent);
QPushButton* makeButton(const char* key, const char* objectName, QWidget* parent);
QWidget* makeSeparator(QWidget* parent);
void setError(QLabel* label, const QString& text);
void setStyleName(QWidget* widget, const char* objectName);

}