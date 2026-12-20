#include "../../src/gui/appearance.h"

#include <QAbstractButton>
#include <QApplication>
#include <QHBoxLayout>
#include <QMainWindow>
#include <QProgressBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QVBoxLayout>

#include <iostream>

// Exercise the presentation layer in isolation, with disposable preferences.
class Fixture : public QMainWindow {
public:
    Fixture() {
        // CTest selects the offscreen platform. Qt still needs an active
        // top-level window to dispatch window-scoped keyboard shortcuts.
        auto* surface = new QWidget;
        surface->setObjectName("appSurface");
        setCentralWidget(surface);
        auto* layout = new QVBoxLayout(surface);
        auto* header = new QHBoxLayout;
        layout->addLayout(header);
        auto* artwork = gnome::appearance::ornament(surface);
        layout->addWidget(artwork, 1);
        bar = new QProgressBar(surface);
        bar->setRange(0, 0);
        bar->hide();
        layout->addWidget(bar);
        gnome::appearance::install(*this, *header, *artwork, *bar);
        resize(420, 400);
        show();
        QApplication::processEvents();
    }

    QProgressBar* bar;
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, settings.path());

    // A damaged setting should fall back independently of its valid neighbor.
    QSettings stored(QSettings::IniFormat, QSettings::UserScope, "GnomeAssembler", "Desktop");
    stored.setValue("appearance/dark", "invalid");
    stored.setValue("appearance/reducedMotion", "not-set");
    stored.sync();
    if (stored.status() != QSettings::NoError) return 14;

    Fixture first;
    auto* theme = first.findChild<QToolButton*>("appearanceToggle");
    auto* motion = first.findChild<QAbstractButton*>("ambientContours");
    if (!theme || !motion || first.windowIcon().isNull()) {
        std::cerr << "Missing appearance controls or icon\n";
        return 2;
    }

    if (motion->text() != "Reduce motion" || motion->accessibleName() != motion->text()
        || motion->focusPolicy() != Qt::StrongFocus || theme->accessibleName() != theme->text()) {
        std::cerr << "Appearance controls lack accessible names or keyboard focus\n";
        return 8;
    }
    if (theme->text() != "Dark mode" || motion->isChecked()) {
        std::cerr << "Malformed preferences unexpectedly enabled appearance options\n";
        return 15;
    }
    const auto light = first.styleSheet();
    const auto width = theme->width();
    first.activateWindow();
    if (!QTest::qWaitForWindowActive(&first, 3000)) {
        std::cerr << "Appearance window did not become active\n";
        return 17;
    }
    const auto modifiers = Qt::ControlModifier | Qt::ShiftModifier;
    QTest::keyClick(&first, Qt::Key_L, modifiers);
    QApplication::processEvents();
    if (first.styleSheet() == light || width != theme->width()
        || theme->accessibleName() != theme->text()) {
        std::cerr << "Theme shortcut check failed. Theme changed=" << (first.styleSheet() != light)
                  << ", width=" << width << " -> " << theme->width()
                  << ", accessible name matches=" << (theme->accessibleName() == theme->text()) << '\n';
        return 9;
    }
    QTest::keyClick(&first, Qt::Key_L, modifiers);
    if (first.styleSheet() != light) return 10;
    QTest::keyClick(&first, Qt::Key_M, modifiers);
    if (!motion->isChecked()) return 11;
    QTest::keyClick(&first, Qt::Key_M, modifiers);
    if (motion->isChecked()) return 12;
    theme->click();
    if (light == first.styleSheet() || first.styleSheet().contains('@')) {
        std::cerr << "Invalid theme switch\n";
        return 3;
    }

    auto changed = [motion] {
        const auto frame = motion->grab().toImage();
        QTest::qWait(180);
        return motion->grab().toImage() != frame;
    };
    if (changed()) {
        std::cerr << "Idle decoration should be still\n";
        return 13;
    }
    first.bar->show();
    QApplication::processEvents();
    if (!changed()) {
        std::cerr << "No motion in active decoration\n";
        return 4;
    }

    QTest::keyClick(motion, Qt::Key_Space);
    if (!motion->isChecked() || changed()) {
        std::cerr << "Reduced motion did not stop the animation\n";
        return 5;
    }
    Fixture second;
    auto* saved = second.findChild<QAbstractButton*>("ambientContours");
    if (second.styleSheet() != first.styleSheet() || !saved || !saved->isChecked()) {
        std::cerr << "Appearance settings were lost\n";
        return 6;
    }
    motion->click();
    first.bar->hide();
    QApplication::processEvents();
    if (changed()) {
        std::cerr << "Decoration continued moving while idle\n";
        return 7;
    }
    stored.setValue("appearance/dark", "  TRUE  ");
    stored.setValue("appearance/reducedMotion", "broken");
    stored.sync();
    Fixture third;
    auto* restored = third.findChild<QAbstractButton*>("ambientContours");
    if (third.styleSheet() != first.styleSheet() || !restored || restored->isChecked()) {
        std::cerr << "Valid and malformed preferences were not handled independently\n";
        return 16;
    }
    return 0;
}
