#pragma once

#include <QMainWindow>

class QLineEdit;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QProgressBar;
class QScrollArea;
class QSpinBox;
class QThread;

namespace gnome {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    void choose_reads_file();
    void choose_output_folder();
    void open_output_folder();
    void run_cleaning();
    void run_graph_pipeline();
    void run_assembly_pipeline();
    void set_running(bool running);
    void pipeline_finished(const QString& summary, const QString& error);
    void navigate_to(QWidget* section);

    // --- Shared inputs ---
    QLineEdit* reads_path_ = nullptr;
    QLineEdit* output_prefix_ = nullptr;
    QLineEdit* adapter_prefix_ = nullptr;
    QLineEdit* adapter_suffix_ = nullptr;
    QSpinBox* minimum_quality_ = nullptr;
    QSpinBox* minimum_length_ = nullptr;

    // --- Milestone 2 k-mer inputs ---
    QSpinBox* kmer_length_ = nullptr;
    QSpinBox* min_kmer_abundance_ = nullptr;

    // --- Optional local BLAST+ identification ---
    QLineEdit* blastn_path_ = nullptr;
    QLineEdit* blast_database_path_ = nullptr;
    QSpinBox* minimum_blast_identity_ = nullptr;
    QSpinBox* minimum_blast_coverage_ = nullptr;

    // --- Action controls ---
    QPushButton* clean_button_ = nullptr;
    QPushButton* graph_button_ = nullptr;
    QPushButton* assemble_button_ = nullptr;
    QPushButton* open_output_button_ = nullptr;
    QPushButton* clear_log_button_ = nullptr;
    QProgressBar* progress_bar_ = nullptr;
    QPlainTextEdit* log_ = nullptr;
    QLabel* status_label_ = nullptr;
    QLabel* run_status_label_ = nullptr;
    QScrollArea* workspace_scroll_ = nullptr;
    QWidget* input_section_ = nullptr;
    QWidget* cleaning_section_ = nullptr;
    QWidget* graph_section_ = nullptr;
    QWidget* assembly_section_ = nullptr;

    // --- Background thread (owned, nullable) ---
    QThread* worker_thread_ = nullptr;
};

} // namespace gnome
