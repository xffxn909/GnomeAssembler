#pragma once

class QMainWindow;
class QVBoxLayout;
class QHBoxLayout;
class QWidget;
class QProgressBar;

namespace gnome::appearance {

void add_wordmark(QVBoxLayout& sidebar);
QWidget* ornament(QWidget* parent);
void install(QMainWindow& window, QHBoxLayout& header,
             QWidget& artwork, QProgressBar& indicator);

} // namespace gnome::appearance
