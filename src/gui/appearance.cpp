#include "appearance.h"

#include <QAbstractButton>
#include <QElapsedTimer>
#include <QEvent>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QIcon>
#include <QLabel>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>
#include <QShortcut>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>

namespace gnome::appearance {
namespace {

constexpr auto ink = "#17211e";
constexpr auto citron = "#d2f57a";
constexpr auto darkPreference = "appearance/dark";
constexpr auto motionPreference = "appearance/reducedMotion";

// Paint once at high resolution so the mark also works in the Windows taskbar.
QIcon monogram() {
    QPixmap pixmap(192, 192);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(4, 4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(citron));
    painter.drawRoundedRect(QRectF(0, 0, 48, 48), 14, 14);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(ink), 5, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(QRectF(10, 10, 28, 28), 40 * 16, 320 * 16);
    painter.drawLine(QPointF(22, 24), QPointF(40.4, 24));
    painter.end();
    return QIcon(pixmap);
}

QIcon mode_icon(bool dark) {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(4, 4);
    if (dark) {
        painter.setPen(QPen(QColor(citron), 1.4, Qt::SolidLine, Qt::RoundCap));
        painter.translate(8, 8);
        painter.drawEllipse(QPointF(0, 0), 3, 3);
        for (int i = 0; i < 8; ++i) {
            painter.drawLine(QPointF(0, 5.6), QPointF(0, 7));
            painter.rotate(45);
        }
    } else {
        QPainterPath moon, cutout;
        moon.addEllipse(QRectF(1, 1, 14, 14));
        cutout.addEllipse(QRectF(5, -2, 13, 13));
        painter.fillPath(moon.subtracted(cutout), QColor(ink));
    }
    painter.end();
    return QIcon(pixmap);
}

QSettings preferences() {
    return QSettings(QSettings::IniFormat, QSettings::UserScope, "GnomeAssembler", "Desktop");
}

bool readFlag(const char* key) {
    // INI files can return strings. QVariant::toBool also accepts arbitrary
    // nonempty text, which would turn a damaged entry into an opt-in.
    const auto value = preferences().value(key).toString().trimmed();
    return value == QStringLiteral("1") ||
           value.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0;
}

// Decorative motion mirrors the existing indeterminate widget's visibility.
// No output, progress values or worker messages are sampled here.
class Contours final : public QAbstractButton {
public:
    explicit Contours(QWidget* parent) : QAbstractButton(parent) {
        setObjectName("ambientContours");
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
        setCursor(Qt::PointingHandCursor);
        setCheckable(true);
        setFocusPolicy(Qt::StrongFocus);
        setText("Reduce motion");
        setAccessibleName(text());
        setAccessibleDescription("Keep the decorative sidebar artwork still.");
        setMinimumHeight(40);
        auto* shortcut = new QShortcut(QKeySequence("Ctrl+Shift+M"), this);
        connect(shortcut, &QShortcut::activated, this, &QAbstractButton::click);
        setChecked(readFlag(motionPreference));
        connect(this, &QAbstractButton::toggled, this, [this](bool reduced) {
            preferences().setValue(motionPreference, reduced);
            sync();
        });
        timer_.setInterval(40);
        connect(&timer_, &QTimer::timeout, this, [this] { update(); });
        sync();
    }

    QSize sizeHint() const override { return QSize(180, 160); }

    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::Show || event->type() == QEvent::Hide) {
            active_ = event->type() == QEvent::Show;
            sync();
        }
        return false;
    }

    void showEvent(QShowEvent* event) override {
        QAbstractButton::showEvent(event);
        sync();
    }

    void hideEvent(QHideEvent* event) override {
        timer_.stop();
        QAbstractButton::hideEvent(event);
    }

    void resizeEvent(QResizeEvent* event) override {
        QAbstractButton::resizeEvent(event);
        sync();
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const double phase = timer_.isActive() ? elapsed_.elapsed() * 0.001 : 0.0;
        const int artHeight = height() - 40;
        if (artHeight >= 65) {
            painter.save();
            painter.translate(width() / 2.0, artHeight / 2.0);
            const double scale = qMin(width() / 220.0, artHeight / 215.0);
            painter.scale(scale, scale);
            QLinearGradient wash(-102, -85, 100, 90);
            wash.setColorAt(0, QColor("#48775b"));
            wash.setColorAt(.48, QColor(citron));
            wash.setColorAt(1, QColor("#548267"));
            painter.setPen(QPen(QBrush(wash), 0.95));
            for (int i = 0; i < 39; ++i) {
                painter.save();
                painter.rotate(-54 + i * 2.7 + phase * 25);
                const double offset = 11 * std::sin(phase * 1.4) * std::cos(i * .11);
                painter.drawRoundedRect(QRectF(-90, -48 - offset, 180, 96 + 2 * offset), 40, 40);
                painter.restore();
            }
            painter.restore();
        }
        // Show a persistent, keyboard-accessible preference even when idle.
        const QRectF row(1, height() - 39, width() - 2, 38);
        painter.setPen(hasFocus() ? QPen(QColor(citron), 2) : QPen(Qt::NoPen));
        painter.setBrush(QColor(underMouse() ? "#354b40" : "#24352e"));
        painter.drawRoundedRect(row, 9, 9);
        painter.setPen(QColor("#f2f5ed"));
        painter.drawText(row.adjusted(12, 0, -56, 0), Qt::AlignLeft | Qt::AlignVCenter, text());
        painter.setPen(Qt::NoPen);
        const QRectF track(row.right() - 46, row.center().y() - 10, 34, 20);
        painter.setBrush(QColor(isChecked() ? citron : "#9baea2"));
        painter.drawRoundedRect(track, 10, 10);
        painter.setBrush(QColor(ink));
        const double centerX = isChecked() ? track.right() - 10 : track.left() + 10;
        painter.drawEllipse(QPointF(centerX, track.center().y()), 7, 7);
    }

private:
    void sync() {
        setToolTip("Toggle reduced motion (Ctrl+Shift+M)");
        const bool animate = active_ && !isChecked() && isVisible() && height() >= 105;
        if (animate && !timer_.isActive()) {
            elapsed_.start();
            timer_.start();
        } else if (!animate) {
            timer_.stop();
        }
        update();
    }
    bool active_ = false;
    QTimer timer_;
    QElapsedTimer elapsed_;
};

QString stylesheet(bool dark) {
    QString css = QStringLiteral(R"qss(
        QMainWindow, #appSurface, #workspace, #workspaceScroll > QWidget {
            background: @canvas;
        }
        #appSurface, #appSurface QWidget {
            font-family: "Segoe UI";
            font-size: 13px;
            color: @text;
            selection-background-color: #d2f57a;
            selection-color: #17211e;
        }
        #appSurface #sidebar {
            background: #17211e;
            border-radius: 18px;
        }
        #appSurface #brand {
            font-size: 19px;
            color: #fffef5;
        }
        #appSurface #brandDetail {
            color: #b0c0b4;
            font-size: 10px;
            font-weight: 600;
            letter-spacing: 1.2px;
        }
        #appSurface #navigationButton {
            background: transparent;
            color: #dce6dd;
            font-size: 14px;
            text-align: left;
            padding: 10px 14px;
            border: 1px solid transparent;
            border-radius: 10px;
        }
        #appSurface #navigationButton:hover { background: #2c3e36; }
        #appSurface #navigationButton:checked {
            color: #152219;
            background: #d2f57a;
            font-weight: 600;
        }
        #appSurface #navigationButton:focus { border-color: #94b99e; }
        #appSurface #sideNote {
            color: #d6e3d8;
            background: #24352e;
            border: 1px solid #394d42;
            border-radius: 11px;
            padding: 13px;
            font-size: 12px;
        }
        #appSurface #topHeader { background: transparent; border: none; }
        #appSurface #heading {
            font: 30px "Georgia";
            color: @text;
        }
        #appSurface #statusPill {
            background: @tint;
            border-radius: 14px;
        }
        #appSurface #statusLabel, #appSurface #pipelineStep {
            color: @tintText;
            font-weight: 600;
            font-size: 12px;
        }
        #appSurface #logCard, #appSurface #runCard, #appSurface QGroupBox {
            border: 1px solid @border;
            border-radius: 14px;
            background: @surface;
        }
        #appSurface QGroupBox {
            font-size: 15px;
            font-weight: 600;
            color: @text;
            padding-top: 22px;
        }
        QGroupBox::title {
            subcontrol-origin: padding;
            subcontrol-position: top left;
            left: 20px;
            top: 10px;
            padding: 0;
        }
        #appSurface #sectionTitle { font-size: 14px; color: @text; }
        #appSurface #runStatus { color: @label; padding: 7px 0; }
        #appSurface #stageCard { background: @tint; border-radius: 11px; }
        #appSurface QLabel { color: @label; }
        #appSurface QLineEdit {
            background: @field;
            border: 1px solid @edge;
            min-height: 20px;
            border-radius: 7px;
            padding: 7px 9px;
        }
        #appSurface QLineEdit:focus { border-color: @focus; }
        #appSurface QPushButton, #appSurface QToolButton {
            background: @button;
            color: @text;
            border: 1px solid @edge;
            border-radius: 8px;
            padding: 8px 12px;
            font-weight: 600;
        }
        #appSurface QPushButton:hover, #appSurface QToolButton:hover { background: @hover; }
        #appSurface #primaryAction { color: @strongText; background: @strong; border-color: @strong; }
        #appSurface #primaryAction:focus { border-color: @strongText; }
        #appSurface #primaryAction:hover { background: @strongHover; }
        #appSurface QPushButton:focus, #appSurface QToolButton:focus { border-color: @focus; }
        #appSurface QPushButton:disabled, #appSurface #primaryAction:disabled {
            background: @button;
            color: @muted;
            border-color: @border;
        }
        #appSurface QPlainTextEdit {
            background: #17211e;
            color: #e4eee4;
            border: 1px solid #34463d;
            border-radius: 9px;
            padding: 8px;
            font: 12px "Consolas";
        }
        #appSurface QProgressBar {
            background: @button;
            border: 1px solid @edge;
            border-radius: 5px;
            height: 8px;
        }
        QProgressBar::chunk { background: @focus; border-radius: 4px; }
        QScrollArea { background: transparent; }
        QScrollBar:horizontal { height: 11px; margin: 2px 3px; background: transparent; }
        QScrollBar::handle:horizontal { background: @muted; border-radius: 3px; min-width: 34px; }
        QScrollBar::handle:horizontal:hover { background: @focus; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }
        QScrollBar:vertical { width: 10px; margin: 3px 1px; background: transparent; }
        QScrollBar::handle:vertical { background: @muted; border-radius: 4px; min-height: 34px; }
        QScrollBar::handle:vertical:hover { background: @focus; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
    )qss");

    const struct { const char* token; const char* light; const char* night; } palette[] = {
        {"@canvas",      "#f3f3eb", "#101613"},
        {"@surface",     "#fffefa", "#1c2521"},
        {"@text",        "#17211e", "#f2f5ed"},
        {"@label",       "#414e46", "#d0dcd3"},
        {"@border",      "#d8dbd0", "#35443c"},
        {"@tintText",    "#265337", "#c2e9b6"},
        {"@tint",        "#deebd9", "#293e31"},
        {"@field",       "#fbfcf8", "#141b18"},
        {"@edge",        "#c4cbc0", "#495d51"},
        {"@focus",       "#367653", "#bcdb82"},
        {"@button",      "#f1f4ed", "#2c3932"},
        {"@hover",       "#e2ebde", "#394d41"},
        {"@strongText",  "#ffffff", "#17211e"},
        {"@strongHover", "#385948", "#e2ff99"},
        {"@strong",      "#233c30", "#d2f57a"},
        {"@muted",       "#738073", "#92a095"}
    };
    for (const auto& color : palette) {
        css.replace(QLatin1String(color.token), QLatin1String(dark ? color.night : color.light));
    }
    return css;
}

} // namespace

void add_wordmark(QVBoxLayout& sidebar) {
    auto* row = new QHBoxLayout;
    auto* mark = new QLabel;
    mark->setPixmap(monogram().pixmap(34, 34));
    auto* wordmark = new QLabel("<b>Gnome</b>Assembler");
    wordmark->setObjectName("brand");
    row->setSpacing(9);
    row->addWidget(mark);
    row->addWidget(wordmark, 1);
    sidebar.addLayout(row);
}

QWidget* ornament(QWidget* parent) {
    return new Contours(parent);
}

void install(QMainWindow& window, QHBoxLayout& header,
             QWidget& artwork, QProgressBar& indicator) {
    indicator.installEventFilter(&artwork);
    window.setWindowIcon(monogram());
    auto* toggle = new QToolButton;
    toggle->setObjectName("appearanceToggle");
    toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toggle->setCursor(Qt::PointingHandCursor);
    toggle->setFocusPolicy(Qt::StrongFocus);
    auto* shortcut = new QShortcut(QKeySequence("Ctrl+Shift+L"), toggle);
    QObject::connect(shortcut, &QShortcut::activated, toggle, &QToolButton::click);
    header.addSpacing(8);
    header.addWidget(toggle);

    const auto apply = [&window, toggle](bool dark) {
        window.setStyleSheet(stylesheet(dark));
        toggle->setIcon(mode_icon(dark));
        toggle->setText(dark ? "Light mode" : "Dark mode");
        toggle->setAccessibleName(toggle->text());
        toggle->setToolTip("Switch to " + toggle->text().toLower() + " (Ctrl+Shift+L)");
    };
    const bool dark = readFlag(darkPreference);
    apply(dark);
    // Reserve the wider caption so adjacent items stay in place on toggle.
    toggle->ensurePolished();
    const auto metrics = toggle->fontMetrics();
    const int larger = qMax(metrics.horizontalAdvance("Light mode"),
                            metrics.horizontalAdvance("Dark mode"));
    toggle->setMinimumWidth(toggle->sizeHint().width() + larger -
                            metrics.horizontalAdvance(toggle->text()) + 2);
    QObject::connect(toggle, &QToolButton::clicked, &window, [apply, enabled = dark]() mutable {
        enabled = !enabled;
        apply(enabled);
        preferences().setValue(darkPreference, enabled);
    });
}

} // namespace gnome::appearance
