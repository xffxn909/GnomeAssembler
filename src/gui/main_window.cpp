#include "gnome_assembler/main_window.h"

#include "gnome_assembler/assembly_pipeline.h"
#include "gnome_assembler/blast_identification.h"
#include "gnome_assembler/cleaning_options.h"
#include "gnome_assembler/graph_pipeline.h"
#include "gnome_assembler/kmer_options.h"
#include "gnome_assembler/output_writer.h"

#include <QDir>
#include <QDesktopServices>
#include <QButtonGroup>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QIntValidator>
#include <QMessageBox>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QStringList>

#include <exception>

namespace gnome {

namespace {

QLineEdit* numeric_input(QWidget* parent, int minimum, int maximum, int value) {
    auto* input = new QLineEdit(parent);
    input->setObjectName("numericInput");
    input->setValidator(new QIntValidator(minimum, maximum, input));
    input->setText(QString::number(value));
    input->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return input;
}

QString validate_pipeline_paths(const QString& reads_path, const QString& output_prefix) {
    if (reads_path.trimmed().isEmpty()) {
        return "Select a FASTQ input file before starting the pipeline.";
    }
    const QFileInfo reads_info(reads_path);
    if (!reads_info.exists() || !reads_info.isFile()) {
        return "The selected FASTQ input file does not exist or is not a file.";
    }
    if (!reads_info.isReadable()) {
        return "The selected FASTQ input file cannot be read.";
    }

    if (output_prefix.trimmed().isEmpty()) {
        return "Choose an output folder or enter an output prefix before starting the pipeline.";
    }
    const QFileInfo output_info(output_prefix);
    const QDir output_directory = output_info.isDir() ? QDir(output_info.absoluteFilePath())
                                                       : output_info.dir();
    if (!output_directory.exists() && !QDir().mkpath(output_directory.absolutePath())) {
        return "The output folder could not be created.";
    }
    if (!QFileInfo(output_directory.absolutePath()).isWritable()) {
        return "The output folder is not writable.";
    }
    return {};
}

QWidget* path_row(QLineEdit*& field, QPushButton*& button, const QString& button_text, QWidget* parent) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    field = new QLineEdit(row);
    button = new QPushButton(button_text, row);
    button->setObjectName("secondaryButton");
    layout->addWidget(field, 1);
    layout->addWidget(button);
    return row;
}

QLabel* section_title(const QString& title, const QString& detail, QWidget* parent) {
    auto* block = new QLabel("<b>" + title + "</b><br><span>" + detail + "</span>", parent);
    block->setObjectName("sectionTitle");
    block->setTextFormat(Qt::RichText);
    return block;
}

QPushButton* navigation_button(const QString& text, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName("navigationButton");
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("GnomeAssembler - FASTQ Cleaning, Graph & Assembly");
    resize(1280, 820);
    setMinimumSize(980, 650);

    auto* content = new QWidget(this);
    content->setObjectName("appSurface");
    auto* shell = new QHBoxLayout(content);
    shell->setContentsMargins(18, 18, 18, 18);
    shell->setSpacing(18);

    auto* sidebar = new QFrame(content);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);
    auto* side_layout = new QVBoxLayout(sidebar);
    side_layout->setContentsMargins(18, 22, 18, 18);
    side_layout->setSpacing(8);
    auto* brand = new QLabel("<b>Gnome</b><span style='color:#4d8f8b'>Assembler</span>", sidebar);
    brand->setObjectName("brand");
    auto* brand_detail = new QLabel("GENOME ASSEMBLY WORKBENCH", sidebar);
    brand_detail->setObjectName("brandDetail");
    side_layout->addWidget(brand);
    side_layout->addWidget(brand_detail);
    side_layout->addSpacing(28);

    auto* overview_nav = navigation_button("Overview", sidebar);
    auto* cleaning_nav = navigation_button("Read Cleaning", sidebar);
    auto* graph_nav = navigation_button("De Bruijn Graph", sidebar);
    auto* assembly_nav = navigation_button("Assembly", sidebar);
    auto* identification_nav = navigation_button("Identification", sidebar);
    auto* recent_nav = navigation_button("Recent Runs", sidebar);
    auto* navigation = new QButtonGroup(sidebar);
    navigation->setExclusive(true);
    overview_nav->setChecked(true);
    for (QPushButton* button : {overview_nav, cleaning_nav, graph_nav, assembly_nav,
                                identification_nav, recent_nav}) {
        navigation->addButton(button);
        side_layout->addWidget(button);
    }
    side_layout->addStretch();
    auto* side_note = new QLabel("LOCAL PIPELINE\nReady for FASTQ input", sidebar);
    side_note->setObjectName("sideNote");
    side_note->setWordWrap(true);
    side_layout->addWidget(side_note);
    shell->addWidget(sidebar);

    auto* main_column = new QWidget(content);
    main_column->setObjectName("mainWorkspace");
    main_column->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* main_layout = new QVBoxLayout(main_column);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->setSpacing(14);
    auto* header = new QFrame(main_column);
    header->setObjectName("topHeader");
    auto* header_layout = new QHBoxLayout(header);
    header_layout->setContentsMargins(24, 18, 24, 18);
    auto* heading = new QLabel("Assembly workspace", header);
    heading->setObjectName("heading");
    auto* status = new QFrame(header);
    status->setObjectName("statusPill");
    auto* status_layout = new QHBoxLayout(status);
    status_layout->setContentsMargins(12, 7, 12, 7);
    status_label_ = new QLabel("Ready to run", status);
    status_label_->setObjectName("statusLabel");
    status_layout->addWidget(status_label_);
    header_layout->addWidget(heading);
    header_layout->addStretch();
    header_layout->addWidget(status);
    main_layout->addWidget(header);

    workspace_scroll_ = new QScrollArea(main_column);
    workspace_scroll_->setWidgetResizable(true);
    workspace_scroll_->setFrameShape(QFrame::NoFrame);
    auto* workspace = new QWidget(workspace_scroll_);
    auto* workspace_layout = new QHBoxLayout(workspace);
    workspace_layout->setContentsMargins(2, 2, 2, 2);
    workspace_layout->setSpacing(14);
    auto* primary_column = new QWidget(workspace);
    auto* primary_layout = new QVBoxLayout(primary_column);
    primary_layout->setContentsMargins(0, 0, 0, 0);
    primary_layout->setSpacing(14);

    // ---- Input / Output ----
    input_section_ = new QGroupBox("Input & output", primary_column);
    input_section_->setObjectName("glassCard");
    auto* io_box = static_cast<QGroupBox*>(input_section_);
    auto* io_form = new QFormLayout(io_box);
    io_form->setContentsMargins(20, 24, 20, 18);
    io_form->setSpacing(12);
    QPushButton* reads_button = nullptr;
    QPushButton* output_button = nullptr;
    QWidget* reads_row = path_row(reads_path_, reads_button, "Browse FASTQ…", io_box);
    QWidget* output_row = path_row(output_prefix_, output_button, "Choose folder…", io_box);
    io_form->addRow("FASTQ input", reads_row);
    io_form->addRow("Output directory / prefix", output_row);
    reads_path_->setPlaceholderText("Select a .fastq or .fq reads file");
    output_prefix_->setPlaceholderText("Choose an output folder or enter a file prefix");
    output_prefix_->setToolTip(
        "An existing folder is accepted. Output files will be named inside it.");
    primary_layout->addWidget(io_box);

    auto* stages = new QFrame(primary_column);
    stages->setObjectName("stageCard");
    auto* stages_layout = new QHBoxLayout(stages);
    stages_layout->setContentsMargins(18, 14, 18, 14);
    const QStringList pipeline_steps{"1  Clean reads", "2  Build graph", "3  Assemble contigs", "4  Identify (optional)"};
    for (const QString& step : pipeline_steps) {
        auto* label = new QLabel(step, stages);
        label->setObjectName("pipelineStep");
        stages_layout->addWidget(label, 1);
    }
    primary_layout->addWidget(stages);

    // ---- Cleaning options ----
    cleaning_section_ = new QGroupBox("Read cleaning", primary_column);
    cleaning_section_->setObjectName("glassCard");
    auto* clean_box = static_cast<QGroupBox*>(cleaning_section_);
    auto* clean_form = new QFormLayout(clean_box);
    clean_form->setContentsMargins(20, 24, 20, 18);

    minimum_quality_ = numeric_input(clean_box, 0, 93, 20);
    minimum_quality_->setObjectName("minimumQualityInput");
    minimum_quality_->setToolTip("Trim low-quality bases from the 3' end.");
    clean_form->addRow("Minimum quality:", minimum_quality_);

    minimum_length_ = numeric_input(clean_box, 0, 1000000, 50);
    minimum_length_->setObjectName("minimumReadLengthInput");
    clean_form->addRow("Minimum read length:", minimum_length_);

    adapter_prefix_ = new QLineEdit(clean_box);
    adapter_prefix_->setPlaceholderText("Optional DNA sequence at the 5' end");
    clean_form->addRow("5' adapter:", adapter_prefix_);

    adapter_suffix_ = new QLineEdit(clean_box);
    adapter_suffix_->setPlaceholderText("Optional DNA sequence at the 3' end");
    clean_form->addRow("3' adapter:", adapter_suffix_);

    primary_layout->addWidget(clean_box);

    // ---- K-mer / Graph options ----
    graph_section_ = new QGroupBox("De Bruijn graph", primary_column);
    graph_section_->setObjectName("glassCard");
    auto* kmer_box = static_cast<QGroupBox*>(graph_section_);
    auto* kmer_form = new QFormLayout(kmer_box);
    kmer_form->setContentsMargins(20, 24, 20, 18);

    kmer_length_ = numeric_input(kmer_box, 2, 999, 21);
    kmer_length_->setToolTip("Length k of each k-mer. Use an odd number (e.g. 21, 31).");
    kmer_form->addRow("k-mer length:", kmer_length_);

    min_kmer_abundance_ = numeric_input(kmer_box, 1, 1000000, 2);
    min_kmer_abundance_->setToolTip(
        "Discard k-mers seen fewer than this many times (removes sequencing errors).");
    kmer_form->addRow("Min k-mer abundance:", min_kmer_abundance_);

    primary_layout->addWidget(kmer_box);

    assembly_section_ = new QGroupBox("Run pipeline", primary_column);
    assembly_section_->setObjectName("glassCard");
    auto* actions_layout = new QVBoxLayout(assembly_section_);
    actions_layout->setContentsMargins(20, 24, 20, 18);
    actions_layout->addWidget(section_title("Choose an operation", "Each action uses the configured production pipeline.", assembly_section_));
    auto* button_layout = new QHBoxLayout;
    clean_button_ = new QPushButton("Clean FASTQ", assembly_section_);
    clean_button_->setObjectName("secondaryAction");
    clean_button_->setDefault(true);
    graph_button_ = new QPushButton("Build Graph", assembly_section_);
    graph_button_->setObjectName("secondaryAction");
    graph_button_->setToolTip("Run cleaning then k-mer counting and graph construction.");
    assemble_button_ = new QPushButton("Assemble Contigs", assembly_section_);
    assemble_button_->setObjectName("primaryAction");
    assemble_button_->setToolTip("Run the shared pipeline and traverse a valid Eulerian graph into contigs.");
    button_layout->addWidget(clean_button_);
    button_layout->addWidget(graph_button_);
    button_layout->addWidget(assemble_button_);
    actions_layout->addLayout(button_layout);
    progress_bar_ = new QProgressBar(assembly_section_);
    progress_bar_->setRange(0, 0);
    progress_bar_->setVisible(false);
    actions_layout->addWidget(progress_bar_);
    primary_layout->addWidget(assembly_section_);
    primary_layout->addStretch();

    // ---- Optional BLAST+ identification ----
    auto* right_column = new QWidget(workspace);
    right_column->setFixedWidth(330);
    auto* right_layout = new QVBoxLayout(right_column);
    right_layout->setContentsMargins(0, 0, 0, 0);
    right_layout->setSpacing(14);
    auto* blast_box = new QGroupBox("Optional BLAST+ identification", right_column);
    blast_box->setObjectName("glassCard");
    auto* blast_form = new QFormLayout(blast_box);
    blast_form->setContentsMargins(20, 24, 20, 18);
    blast_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    QPushButton* blastn_button = nullptr;
    QPushButton* database_button = nullptr;
    auto* blastn_row = path_row(blastn_path_, blastn_button, "Browse…", blast_box);
    blastn_path_->setPlaceholderText("Path to blastn.exe (leave blank to skip identification)");
    blast_form->addRow("BLASTN executable", blastn_row);
    auto* database_row = path_row(blast_database_path_, database_button, "Browse…", blast_box);
    blast_database_path_->setPlaceholderText("Formatted database prefix (leave blank to skip identification)");
    blast_form->addRow("Database prefix", database_row);
    minimum_blast_identity_ = numeric_input(blast_box, 0, 100, 70);
    blast_form->addRow("Minimum identity (%)", minimum_blast_identity_);
    minimum_blast_coverage_ = numeric_input(blast_box, 0, 100, 50);
    blast_form->addRow("Query coverage (%)", minimum_blast_coverage_);
    right_layout->addWidget(blast_box);

    auto* run_card = new QFrame(right_column);
    run_card->setObjectName("runCard");
    auto* run_layout = new QVBoxLayout(run_card);
    run_layout->setContentsMargins(20, 20, 20, 20);
    run_layout->addWidget(section_title("Run status", "Pipeline activity and output access.", run_card));
    run_status_label_ = new QLabel("Waiting for input and configuration.", run_card);
    run_status_label_->setObjectName("runStatus");
    run_status_label_->setWordWrap(true);
    run_layout->addWidget(run_status_label_);
    open_output_button_ = new QPushButton("Open Output Folder", run_card);
    open_output_button_->setObjectName("secondaryAction");
    open_output_button_->setToolTip("Open the folder containing contigs and assembly reports.");
    run_layout->addWidget(open_output_button_);
    right_layout->addWidget(run_card);
    right_layout->addStretch();
    workspace_layout->addWidget(primary_column, 1);
    workspace_layout->addWidget(right_column);
    workspace_scroll_->setWidget(workspace);
    main_layout->addWidget(workspace_scroll_, 1);

    // ---- Log ----
    auto* log_card = new QFrame(main_column);
    log_card->setObjectName("logCard");
    auto* log_layout = new QVBoxLayout(log_card);
    log_layout->setContentsMargins(18, 14, 18, 14);
    auto* log_header = new QHBoxLayout;
    log_header->addWidget(new QLabel("Execution logs", log_card));
    log_header->addStretch();
    clear_log_button_ = new QPushButton("Clear log", log_card);
    clear_log_button_->setObjectName("clearLogButton");
    log_header->addWidget(clear_log_button_);
    log_layout->addLayout(log_header);
    log_ = new QPlainTextEdit(log_card);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(1000);
    log_->setFixedHeight(135);
    log_layout->addWidget(log_);
    main_layout->addWidget(log_card);

    // The workspace is a sibling of the navigation panel in the application shell.
    // Adding it with stretch keeps the sidebar fixed at the left while the complete
    // workspace consumes the remaining window width.
    shell->addWidget(main_column, 1);
    setCentralWidget(content);

    setStyleSheet(R"(
        QMainWindow, #appSurface { background: #eaf1f3; color: #244049; font-family: "Segoe UI", sans-serif; }
        #sidebar, #topHeader, #glassCard, #stageCard, #runCard, #logCard { background: rgba(255, 255, 255, 220); border: 1px solid rgba(103, 139, 146, 92); border-radius: 14px; }
        #sidebar { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #294f57, stop:1 #1e3942); border-color: #244851; }
        #brand { font-size: 22px; color: #f5fbfb; } #brandDetail { color: #b7d5d4; font-size: 9px; letter-spacing: 1.2px; }
        #topHeader { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #f9fdfd, stop:1 #e8f3f2); border-color: #bcd8d5; } #heading { font-size: 23px; font-weight: 600; color: #203e47; } #sectionTitle span { font-size: 11px; font-weight: 400; color: #71868e; }
        #sectionTitle { font-size: 14px; color: #264952; } #statusPill { background: #e2f2f0; border: 1px solid #afd5d0; border-radius: 12px; } #statusLabel { color: #337570; font-weight: 600; }
        #navigationButton { text-align: left; border: none; border-radius: 8px; padding: 10px 12px; color: #c6dcdd; font-size: 13px; } #navigationButton:hover { background: rgba(137, 190, 185, 52); color: #ffffff; } #navigationButton:checked { background: #69a9a4; color: #ffffff; font-weight: 600; }
        #sideNote { background: rgba(255, 255, 255, 22); color: #d1e4e3; border: 1px solid rgba(220, 243, 241, 42); border-radius: 10px; padding: 12px; font-size: 10px; }
        QGroupBox { font-weight: 600; color: #254954; background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 rgba(255,255,255,244), stop:1 rgba(240,248,247,230)); border: 1px solid rgba(95, 142, 146, 125); border-radius: 14px; padding-top: 22px; } QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 20px; top: 8px; padding: 0; }
        QLabel { color: #47616a; } QLineEdit { background: rgba(255,255,255,235); border: 1px solid #c8d9dc; border-radius: 7px; padding: 7px 9px; min-height: 20px; } QLineEdit:focus { border: 1px solid #5eaaa3; }
        QPushButton { border-radius: 7px; padding: 8px 12px; font-weight: 600; } #secondaryButton, #secondaryAction, #clearLogButton { background: #f3f8f8; color: #396b6c; border: 1px solid #bdd7d5; } #secondaryButton:hover, #secondaryAction:hover, #clearLogButton:hover { background: #e0efed; }
        #primaryAction { background: #4d8f8b; color: white; border: 1px solid #417d7a; } #primaryAction:hover { background: #3f7d7a; } QPushButton:disabled { background: #e5ebeb; color: #91a0a3; border-color: #d5dddd; }
        #stageCard { background: #e8f4f2; border-color: #b9d9d5; } #pipelineStep { color: #397b78; font-size: 11px; font-weight: 600; } #runCard { background: #f0f8f7; border-color: #bddbd7; } #runStatus { color: #58727a; padding: 7px 0; }
        QPlainTextEdit { background: #1f343b; color: #d9eeee; border: 1px solid #355159; border-radius: 8px; padding: 8px; font-family: Consolas, monospace; font-size: 11px; } QProgressBar { border: 1px solid #b8d4d1; border-radius: 5px; background: #eff6f5; height: 8px; } QProgressBar::chunk { background: #59a39d; border-radius: 4px; }
        QScrollArea { background: transparent; } QScrollBar:vertical { width: 10px; margin: 3px 1px; background: #e1ebed; border-radius: 5px; } QScrollBar::handle:vertical { background: #91b4b4; border-radius: 4px; min-height: 34px; } QScrollBar::handle:vertical:hover { background: #5f9794; } QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; } QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
    )");

    // ---- Connections ----
    connect(reads_button, &QPushButton::clicked,
            this, [this] { choose_reads_file(); });
    connect(output_button, &QPushButton::clicked,
            this, [this] { choose_output_folder(); });
    connect(blastn_button, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, "Select blastn executable", {},
                                                           "Executables (*.exe);;All files (*)");
        if (!path.isEmpty()) blastn_path_->setText(path);
    });
    connect(database_button, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, "Select BLAST database file or prefix", {},
                                                           "BLAST database files (*.ndb *.nin *.nhr *.nsq);;All files (*)");
        if (!path.isEmpty()) {
            QString prefix = path;
            for (const QString& suffix : {QStringLiteral(".ndb"), QStringLiteral(".nin"),
                                          QStringLiteral(".nhr"), QStringLiteral(".nsq")}) {
                if (prefix.endsWith(suffix, Qt::CaseInsensitive)) {
                    prefix.chop(suffix.size());
                    break;
                }
            }
            blast_database_path_->setText(prefix);
        }
    });
    connect(clean_button_, &QPushButton::clicked,
            this, [this] { run_cleaning(); });
    connect(graph_button_, &QPushButton::clicked,
            this, [this] { run_graph_pipeline(); });
    connect(assemble_button_, &QPushButton::clicked,
            this, [this] { run_assembly_pipeline(); });
    connect(open_output_button_, &QPushButton::clicked,
            this, [this] { open_output_folder(); });
    connect(clear_log_button_, &QPushButton::clicked, log_, &QPlainTextEdit::clear);
    connect(overview_nav, &QPushButton::clicked, this, [this] { navigate_to(input_section_); });
    connect(cleaning_nav, &QPushButton::clicked, this, [this] { navigate_to(cleaning_section_); });
    connect(graph_nav, &QPushButton::clicked, this, [this] { navigate_to(graph_section_); });
    connect(assembly_nav, &QPushButton::clicked, this, [this] { navigate_to(assembly_section_); });
    connect(identification_nav, &QPushButton::clicked, this, [this, blast_box] { navigate_to(blast_box); });
    connect(recent_nav, &QPushButton::clicked, this, [this] { log_->setFocus(); });
}

void MainWindow::navigate_to(QWidget* section) {
    workspace_scroll_->ensureWidgetVisible(section, 18, 18);
    section->setFocus(Qt::OtherFocusReason);
}

MainWindow::~MainWindow() {
    if (worker_thread_ && worker_thread_->isRunning()) {
        worker_thread_->quit();
        worker_thread_->wait();
    }
}

// ---------------------------------------------------------------------------
// File picker helpers
// ---------------------------------------------------------------------------

void MainWindow::choose_reads_file() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Select FASTQ file", {},
        "FASTQ files (*.fastq *.fq *.txt);;All files (*)");
    if (!path.isEmpty()) {
        reads_path_->setText(path);
        if (output_prefix_->text().isEmpty()) {
            const QFileInfo input_file(path);
            output_prefix_->setText(
                QDir(input_file.absolutePath()).filePath("GnomeAssemblerResults/cleaned_reads"));
        }
    }
}

void MainWindow::choose_output_folder() {
    const QString folder = QFileDialog::getExistingDirectory(this, "Select output folder");
    if (!folder.isEmpty()) output_prefix_->setText(folder);
}

void MainWindow::open_output_folder() {
    const QString configured = output_prefix_->text();
    if (configured.isEmpty()) {
        QMessageBox::information(this, "No output location", "Choose an output folder or prefix first.");
        return;
    }
    QFileInfo output_info(configured);
    const QString folder = output_info.isDir() ? output_info.absoluteFilePath()
                                                : output_info.absolutePath();
    if (!QDir(folder).exists()) {
        QMessageBox::information(this, "Output folder unavailable", "The selected output folder does not exist yet.");
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

// ---------------------------------------------------------------------------
// Worker thread management
// ---------------------------------------------------------------------------

void MainWindow::set_running(bool running) {
    clean_button_->setEnabled(!running);
    graph_button_->setEnabled(!running);
    assemble_button_->setEnabled(!running);
    progress_bar_->setVisible(running);
    status_label_->setText(running ? "Pipeline running" : "Ready to run");
    run_status_label_->setText(running ? "Processing with the configured local pipeline…" :
                                          "Waiting for input and configuration.");
}

void MainWindow::pipeline_finished(const QString& summary, const QString& error) {
    set_running(false);
    log_->setPlainText(summary);
    if (error.isEmpty()) {
        log_->appendPlainText("\nFinished successfully.");
        status_label_->setText("Run completed");
        run_status_label_->setText("Pipeline completed. Review logs or open the output folder.");
    } else {
        log_->appendPlainText("\nError: " + error);
        QMessageBox::warning(this, "Pipeline could not finish", error);
        status_label_->setText("Run needs attention");
        run_status_label_->setText("The pipeline reported an error. Review the execution log.");
    }

    if (worker_thread_) {
        worker_thread_->quit();
        worker_thread_->wait();
        worker_thread_->deleteLater();
        worker_thread_ = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Run cleaning (off-thread)
// ---------------------------------------------------------------------------

void MainWindow::run_cleaning() {
    CleaningOptions options;
    options.reads_path           = reads_path_->text().toStdString();
    options.output_prefix        = output_prefix_->text().toStdString();
    options.minimum_quality      = minimum_quality_->text().toInt();
    options.minimum_read_length  = static_cast<std::size_t>(minimum_length_->text().toInt());
    options.adapter_prefix       = adapter_prefix_->text().toStdString();
    options.adapter_suffix       = adapter_suffix_->text().toStdString();

    const QString path_error = validate_pipeline_paths(reads_path_->text(), output_prefix_->text());
    if (!path_error.isEmpty()) {
        QMessageBox::warning(this, "Invalid input or output location", path_error);
        return;
    }

    log_->clear();
    log_->appendPlainText("Cleaning FASTQ reads\u2026");
    set_running(true);

    worker_thread_ = new QThread(this);
    // Capture options by value; post result back to the GUI thread via queued connection.
    QThread* thread = worker_thread_;
    MainWindow* self = this;
    connect(thread, &QThread::started, [options, self, thread]() {
        QString summary;
        QString error;
        try {
            const PipelineResult result = run_cleaning_to_files(options);
            summary = QString::fromStdString(result.summary);
            error = QString::fromStdString(result.error);
        } catch (const std::exception& exception) {
            error = QString("Unexpected error while cleaning reads: %1").arg(exception.what());
        } catch (...) {
            error = "Unexpected non-standard error while cleaning reads.";
        }
        QMetaObject::invokeMethod(self, [self, summary, error]() {
            self->pipeline_finished(summary, error);
        }, Qt::QueuedConnection);
        thread->quit();
    });
    worker_thread_->start();
}

// ---------------------------------------------------------------------------
// Run graph pipeline (off-thread)
// ---------------------------------------------------------------------------

void MainWindow::run_graph_pipeline() {
    GraphPipelineOptions options;
    options.cleaning.reads_path          = reads_path_->text().toStdString();
    options.cleaning.output_prefix       = output_prefix_->text().toStdString();
    options.cleaning.minimum_quality     = minimum_quality_->text().toInt();
    options.cleaning.minimum_read_length = static_cast<std::size_t>(minimum_length_->text().toInt());
    options.cleaning.adapter_prefix      = adapter_prefix_->text().toStdString();
    options.cleaning.adapter_suffix      = adapter_suffix_->text().toStdString();
    options.kmer.kmer_length             = kmer_length_->text().toInt();
    options.kmer.min_kmer_abundance      = static_cast<uint32_t>(min_kmer_abundance_->text().toInt());
    options.output_prefix                = options.cleaning.output_prefix;
    const QString path_error = validate_pipeline_paths(reads_path_->text(), output_prefix_->text());
    if (!path_error.isEmpty()) {
        QMessageBox::warning(this, "Invalid input or output location", path_error);
        return;
    }

    log_->clear();
    log_->appendPlainText("Building de Bruijn graph\u2026");
    set_running(true);

    worker_thread_ = new QThread(this);
    QThread* thread = worker_thread_;
    MainWindow* self = this;
    connect(thread, &QThread::started, [options, self, thread]() {
        QString summary;
        QString error;
        try {
            const GraphPipelineResult result = gnome::run_graph_pipeline(options);
            summary = QString::fromStdString(result.summary);
            error = QString::fromStdString(result.error);
        } catch (const std::exception& exception) {
            error = QString("Unexpected error while building the graph: %1").arg(exception.what());
        } catch (...) {
            error = "Unexpected non-standard error while building the graph.";
        }
        QMetaObject::invokeMethod(self, [self, summary, error]() {
            self->pipeline_finished(summary, error);
        }, Qt::QueuedConnection);
        thread->quit();
    });
    worker_thread_->start();
}

// ---------------------------------------------------------------------------
// Run assembly pipeline (off-thread)
// ---------------------------------------------------------------------------

void MainWindow::run_assembly_pipeline() {
    GraphPipelineOptions options;
    options.cleaning.reads_path          = reads_path_->text().toStdString();
    options.cleaning.output_prefix       = output_prefix_->text().toStdString();
    options.cleaning.minimum_quality     = minimum_quality_->text().toInt();
    options.cleaning.minimum_read_length = static_cast<std::size_t>(minimum_length_->text().toInt());
    options.cleaning.adapter_prefix      = adapter_prefix_->text().toStdString();
    options.cleaning.adapter_suffix      = adapter_suffix_->text().toStdString();
    options.kmer.kmer_length             = kmer_length_->text().toInt();
    options.kmer.min_kmer_abundance      = static_cast<uint32_t>(min_kmer_abundance_->text().toInt());
    options.output_prefix                = options.cleaning.output_prefix;
    BlastOptions blast_options;
    blast_options.executable_path = blastn_path_->text().toStdString();
    blast_options.database_path = blast_database_path_->text().toStdString();
    blast_options.minimum_identity = minimum_blast_identity_->text().toInt();
    blast_options.minimum_query_coverage = minimum_blast_coverage_->text().toInt();

    const QString path_error = validate_pipeline_paths(reads_path_->text(), output_prefix_->text());
    if (!path_error.isEmpty()) {
        QMessageBox::warning(this, "Invalid input or output location", path_error);
        return;
    }

    log_->clear();
    log_->appendPlainText("Assembling contigs with Eulerian traversal…");
    set_running(true);

    worker_thread_ = new QThread(this);
    QThread* thread = worker_thread_;
    MainWindow* self = this;
    connect(thread, &QThread::started, [options, blast_options, self, thread]() {
        QString summary;
        QString error;
        try {
            const AssemblyPipelineResult result = gnome::run_assembly_pipeline(options, blast_options);
            summary = QString::fromStdString(result.summary);
            error = QString::fromStdString(result.error);
        } catch (const std::exception& exception) {
            error = QString("Unexpected error while assembling contigs: %1").arg(exception.what());
        } catch (...) {
            error = "Unexpected non-standard error while assembling contigs.";
        }
        QMetaObject::invokeMethod(self, [self, summary, error]() {
            self->pipeline_finished(summary, error);
        }, Qt::QueuedConnection);
        thread->quit();
    });
    worker_thread_->start();
}

} // namespace gnome
