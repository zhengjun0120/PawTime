#pragma once
#include <QtWidgets>
namespace UiKit {
QLabel *label(QString text, QString style = "");
QPushButton *button(QString text, QString style = "");
QVBoxLayout *card(QLayout *parent);
QHBoxLayout *row(QBoxLayout *parent);
void apply();
QPixmap mascot();
} // namespace UiKit
