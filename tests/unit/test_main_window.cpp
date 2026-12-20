#include "gnome_assembler/main_window.h"

#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

#include <iostream>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    QTemporaryDir settings;
    if (!settings.isValid()) {
        std::cerr << "Could not create temporary desktop preferences.\n";
        return 1;
    }
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, settings.path());
    gnome::MainWindow window;

    if (window.windowTitle() != "GnomeAssembler - FASTQ Cleaning, Graph & Assembly") {
        std::cerr << "The GUI window title is incorrect: "
                  << window.windowTitle().toStdString() << "\n";
        return 1;
    }

    bool has_clean_button = false;
    bool has_graph_button = false;
    bool has_assemble_button = false;
    bool has_open_output_button = false;
    for (const QPushButton* button : window.findChildren<QPushButton*>()) {
        if (button->text() == "Clean FASTQ") has_clean_button = true;
        if (button->text() == "Build Graph") has_graph_button = true;
        if (button->text() == "Assemble Contigs") has_assemble_button = true;
        if (button->text() == "Open Output Folder") has_open_output_button = true;
    }
    if (!has_clean_button) {
        std::cerr << "The GUI does not contain the Clean FASTQ button.\n";
        return 1;
    }
    if (!has_graph_button) {
        std::cerr << "The GUI does not contain the Build Graph button.\n";
        return 1;
    }
    if (!has_assemble_button) {
        std::cerr << "The GUI does not contain the Assemble Contigs button.\n";
        return 1;
    }
    if (!has_open_output_button) {
        std::cerr << "The GUI does not contain the Open Output Folder button.\n";
        return 1;
    }

    window.show();
    application.processEvents();
    const auto verify_typed_value = [&window](const char* object_name, const QString& input, int expected) {
        QLineEdit* editor = window.findChild<QLineEdit*>(object_name);
        if (!editor || editor->isReadOnly()) {
            std::cerr << "Missing editable numeric input: " << object_name << "\n";
            return false;
        }
        QTest::mouseClick(editor, Qt::LeftButton);
        QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClicks(editor, input);
        QTest::keyClick(editor, Qt::Key_Return);
        bool valid = false;
        const int actual = editor->text().toInt(&valid);
        if (!valid || actual != expected) {
            std::cerr << "Typing into numeric input did not set " << object_name << ".\n";
            return false;
        }
        return true;
    };
    if (!verify_typed_value("minimumQualityInput", "0", 0) ||
        !verify_typed_value("minimumReadLengthInput", "12", 12)) {
        return 1;
    }
    const QWidget* sidebar = window.findChild<QWidget*>("sidebar");
    const QWidget* workspace = window.findChild<QWidget*>("mainWorkspace");
    if (!sidebar || !workspace || sidebar->width() < 250 ||
        workspace->x() <= sidebar->x() || workspace->width() <= sidebar->width()) {
        std::cerr << "The sidebar and workspace are not laid out side by side.\n";
        return 1;
    }

    std::cout << "Qt cleaning/graph window constructed successfully.\n";
    return 0;
}
