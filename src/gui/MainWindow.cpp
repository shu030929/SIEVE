
#include "gui/MainWindow.hpp"

#include <QStatusBar>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QDir>
#include <QColor>
#include <QBrush>
#include <QCloseEvent>

#include <QtConcurrent/QtConcurrent>

#include <memory>
#include <filesystem>
#include <exception>

#include "core/ScanEngine.hpp"
#include "models/Repository.hpp"
#include "git/GitManager.hpp"

#include "scanners/PasswordScanner.hpp"
#include "scanners/SecretScanner.hpp"
#include "scanners/ConfigScanner.hpp"
#include "scanners/EntropyScanner.hpp"

namespace
{
    QString severityColor(Severity severity)
    {
        switch (severity)
        {
            case Severity::CRITICAL:
                return "#F87171";

            case Severity::HIGH:
                return "#FB923C";

            case Severity::MEDIUM:
                return "#FBBF24";

            case Severity::LOW:
                return "#94A3B8";
        }

        return "#FFFFFF";
    }

    QFrame* createStatCard(
        const QString& title,
        QLabel*& valueLabel,
        const QString& color
    )
    {
        auto* card = new QFrame();

        card->setObjectName("statCard");

        auto* layout = new QVBoxLayout(card);

        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(6);

        auto* titleLabel = new QLabel(title);

        titleLabel->setObjectName("muted");

        valueLabel = new QLabel("--");

        valueLabel->setStyleSheet(
            QString(
                "font-size: 25px;"
                "font-weight: 600;"
                "color: %1;"
            ).arg(color)
        );

        layout->addWidget(titleLabel);
        layout->addWidget(valueLabel);

        return card;
    }

    QString countText(std::size_t value)
    {
        return QString::number(
            static_cast<qulonglong>(value)
        );
    }
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    watcher =
        new QFutureWatcher<GuiScanOutcome>(this);

    setupUI();
    applyStyle();

    connect(
        browseButton,
        &QPushButton::clicked,
        this,
        &MainWindow::browseDirectory
    );

    connect(
        scanButton,
        &QPushButton::clicked,
        this,
        &MainWindow::startScan
    );

    connect(
        watcher,
        &QFutureWatcher<GuiScanOutcome>::finished,
        this,
        &MainWindow::finishScan
    );

    connect(
        findingsTable,
        &QTableWidget::itemSelectionChanged,
        this,
        &MainWindow::showFindingDetails
    );
}

MainWindow::~MainWindow()
{
    watcher->waitForFinished();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (watcher->isRunning())
    {
        QMessageBox::information(
            this,
            "SIEVE",
            "A security scan is still running."
        );

        event->ignore();
        return;
    }

    QMainWindow::closeEvent(event);
}

void MainWindow::setupUI()
{
    setWindowTitle("SIEVE - Repository Scanner");

    resize(1120, 860);
    setMinimumSize(820, 680);

    auto* central = new QWidget(this);

    setCentralWidget(central);

    auto* root = new QVBoxLayout(central);

    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    // Header
    auto* header = new QHBoxLayout();

    auto* logo = new QLabel("S I E V E");

    logo->setObjectName("logo");

    auto* version = new QLabel("v0.1.0");

    version->setObjectName("muted");

    header->addWidget(logo);
    header->addStretch();
    header->addWidget(version);

    root->addLayout(header);

    auto* title = new QLabel(
        "Repository Scanner"
    );

    title->setObjectName("pageTitle");

    root->addWidget(title);

    auto* subtitle = new QLabel(
        "Inspect your code before you commit."
    );

    subtitle->setObjectName("muted");

    root->addWidget(subtitle);

    // Repository selection
    auto* pathLayout = new QHBoxLayout();

    pathEdit = new QLineEdit();

    pathEdit->setPlaceholderText(
        "Select a repository directory..."
    );

    browseButton = new QPushButton("Browse");

    pathLayout->addWidget(pathEdit, 1);
    pathLayout->addWidget(browseButton);

    root->addLayout(pathLayout);

    // Scan controls
    auto* controls = new QHBoxLayout();

    modeBox = new QComboBox();

    modeBox->addItem("Full Directory Scan");
    modeBox->addItem("Git Staged Scan");

    scanButton = new QPushButton("Run Scan");

    scanButton->setObjectName("primaryButton");

    controls->addWidget(modeBox, 1);
    controls->addWidget(scanButton);

    root->addLayout(controls);

    // Progress indicator
    progressBar = new QProgressBar();

    progressBar->setRange(0, 0);
    progressBar->setTextVisible(false);
    progressBar->setFixedHeight(5);
    progressBar->hide();

    root->addWidget(progressBar);

    // Scan statistics
    auto* stats = new QGridLayout();

    stats->setSpacing(10);

    stats->addWidget(
        createStatCard(
            "FILES SCANNED",
            filesLabel,
            "#F1F5F9"
        ), 0, 0
    );

    stats->addWidget(
        createStatCard(
            "TOTAL FINDINGS",
            findingsLabel,
            "#F1F5F9"
        ), 0, 1
    );

    stats->addWidget(
        createStatCard(
            "SCAN TIME",
            timeLabel,
            "#F1F5F9"
        ), 0, 2
    );

    stats->addWidget(
        createStatCard(
            "STATUS",
            statusLabel,
            "#94A3B8"
        ), 0, 3
    );

    stats->addWidget(
        createStatCard(
            "CRITICAL",
            criticalLabel,
            "#F87171"
        ), 1, 0
    );

    stats->addWidget(
        createStatCard(
            "HIGH",
            highLabel,
            "#FB923C"
        ), 1, 1
    );

    stats->addWidget(
        createStatCard(
            "MEDIUM",
            mediumLabel,
            "#FBBF24"
        ), 1, 2
    );

    stats->addWidget(
        createStatCard(
            "LOW",
            lowLabel,
            "#94A3B8"
        ), 1, 3
    );

    root->addLayout(stats);

    // Findings table
    auto* findingsTitle =
        new QLabel("Security Findings");

    findingsTitle->setObjectName("sectionTitle");

    root->addWidget(findingsTitle);

    findingsTable = new QTableWidget();

    findingsTable->setColumnCount(4);

    findingsTable->setHorizontalHeaderLabels({
        "Severity",
        "Rule ID",
        "File",
        "Line"
    });

    findingsTable->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    findingsTable->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    findingsTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    findingsTable->setShowGrid(false);
    findingsTable->setAlternatingRowColors(true);

    findingsTable->verticalHeader()->hide();

    findingsTable->verticalHeader()
        ->setDefaultSectionSize(36);

    auto* tableHeader =
        findingsTable->horizontalHeader();

    tableHeader->setSectionResizeMode(
        0, QHeaderView::ResizeToContents
    );

    tableHeader->setSectionResizeMode(
        1, QHeaderView::ResizeToContents
    );

    tableHeader->setSectionResizeMode(
        2, QHeaderView::Stretch
    );

    tableHeader->setSectionResizeMode(
        3, QHeaderView::ResizeToContents
    );

    root->addWidget(findingsTable, 1);

    // Finding details
    auto* detailTitle =
        new QLabel("Finding Details");

    detailTitle->setObjectName("sectionTitle");

    root->addWidget(detailTitle);

    detailView = new QPlainTextEdit();

    detailView->setReadOnly(true);

    detailView->setPlaceholderText(
        "Select a finding to view its details."
    );

    detailView->setFixedHeight(130);

    root->addWidget(detailView);

    auto* footer = new QLabel(
        "LOCAL-FIRST  /  MODULAR SECURITY SCANNER"
    );

    footer->setObjectName("muted");

    root->addWidget(footer);

    statusLabel->setText("READY");
}

void MainWindow::browseDirectory()
{
    const QString directory =
        QFileDialog::getExistingDirectory(
            this,
            "Select Repository",
            QDir::homePath()
        );

    if (!directory.isEmpty())
    {
        pathEdit->setText(directory);
    }
}

void MainWindow::setScanning(bool scanning)
{
    scanButton->setEnabled(!scanning);
    browseButton->setEnabled(!scanning);
    pathEdit->setEnabled(!scanning);
    modeBox->setEnabled(!scanning);

    progressBar->setVisible(scanning);

    scanButton->setText(
        scanning ? "Scanning..." : "Run Scan"
    );
}

void MainWindow::startScan()
{
    const QString path = pathEdit->text();

    if (path.trimmed().isEmpty())
    {
        QMessageBox::warning(
            this,
            "SIEVE",
            "Please select a repository directory."
        );

        return;
    }

    const bool stagedMode =
        modeBox->currentIndex() == 1;

    currentResult = ScanResult();

    findingsTable->clearContents();
    findingsTable->setRowCount(0);

    detailView->clear();

    filesLabel->setText("--");
    findingsLabel->setText("--");
    timeLabel->setText("--");

    criticalLabel->setText("--");
    highLabel->setText("--");
    mediumLabel->setText("--");
    lowLabel->setText("--");

    statusLabel->setText("SCANNING");

    statusLabel->setStyleSheet(
        "color: #60A5FA;"
        "font-size: 20px;"
        "font-weight: 600;"
    );

    setScanning(true);

    auto future = QtConcurrent::run(
        [path, stagedMode]() -> GuiScanOutcome
        {
            GuiScanOutcome outcome;

            try
            {
                ScanEngine engine;

                engine.addScanner(
                    std::make_unique<PasswordScanner>()
                );

                engine.addScanner(
                    std::make_unique<SecretScanner>()
                );

                engine.addScanner(
                    std::make_unique<ConfigScanner>()
                );

                engine.addScanner(
                    std::make_unique<EntropyScanner>(3.8)
                );

                std::filesystem::path targetPath =
                    path.toStdString();

                if (stagedMode)
                {
                    GitManager gitManager(targetPath);

                    outcome.result =
                        engine.runStaged(gitManager);
                }
                else
                {
                    Repository repository(targetPath);

                    outcome.result =
                        engine.run(repository);
                }
            }
            catch (const std::exception& e)
            {
                outcome.error =
                    QString::fromUtf8(e.what());
            }
            catch (...)
            {
                outcome.error =
                    "An unexpected error occurred.";
            }

            return outcome;
        }
    );

    watcher->setFuture(future);
}

void MainWindow::finishScan()
{
    const auto outcome = watcher->result();

    setScanning(false);

    if (!outcome.error.isEmpty())
    {
        statusLabel->setText("ERROR");

        statusLabel->setStyleSheet(
            "color: #F87171;"
            "font-size: 20px;"
            "font-weight: 600;"
        );

        QMessageBox::critical(
            this,
            "Scan Error",
            outcome.error
        );

        return;
    }

    currentResult = outcome.result;

    displayResult(currentResult);
}

void MainWindow::displayResult(
    const ScanResult& result
)
{
    filesLabel->setText(
        countText(result.getScannedFiles())
    );

    findingsLabel->setText(
        countText(result.getTotalFindings())
    );

    timeLabel->setText(
        QString::number(
            result.getElapsedTimeMs(),
            'f',
            1
        ) + " ms"
    );

    const auto critical =
        result.getSeverityCount(
            Severity::CRITICAL
        );

    const auto high =
        result.getSeverityCount(
            Severity::HIGH
        );

    const auto medium =
        result.getSeverityCount(
            Severity::MEDIUM
        );

    const auto low =
        result.getSeverityCount(
            Severity::LOW
        );

    criticalLabel->setText(countText(critical));
    highLabel->setText(countText(high));
    mediumLabel->setText(countText(medium));
    lowLabel->setText(countText(low));

    QString status;
    QString color;

    const bool stagedMode =
        modeBox->currentIndex() == 1;

    if (stagedMode &&
        result.getSkippedFiles() > 0)
    {
        status = "INCOMPLETE";
        color = "#FBBF24";
    }
    else if (critical > 0 || high > 0)
    {
        status = "FAILED";
        color = "#F87171";
    }
    else if (medium > 0 || low > 0 ||
             result.getSkippedFiles() > 0)
    {
        status = "WARNING";
        color = "#FBBF24";
    }
    else
    {
        status = "PASSED";
        color = "#6EE7B7";
    }

    statusLabel->setText(status);

    statusLabel->setStyleSheet(
        QString(
            "font-size: 18px;"
            "font-weight: 600;"
            "color: %1;"
        ).arg(color)
    );

    const auto& findings = result.getFindings();

    findingsTable->setRowCount(
        static_cast<int>(findings.size())
    );

    for (std::size_t i = 0;
         i < findings.size();
         ++i)
    {
        const auto& finding = findings[i];

        int row = static_cast<int>(i);

        auto* severityItem = new QTableWidgetItem(
            QString::fromStdString(
                finding.getSeverityString()
            )
        );

        severityItem->setForeground(
            QBrush(
                QColor(
                    severityColor(
                        finding.getSeverity()
                    )
                )
            )
        );

        findingsTable->setItem(
            row, 0, severityItem
        );

        findingsTable->setItem(
            row,
            1,
            new QTableWidgetItem(
                QString::fromStdString(
                    finding.getRuleId()
                )
            )
        );

        findingsTable->setItem(
            row,
            2,
            new QTableWidgetItem(
                QString::fromStdString(
                    finding.getFilePath()
                )
            )
        );

        findingsTable->setItem(
            row,
            3,
            new QTableWidgetItem(
                finding.getLineNumber() == 0
                    ? QString("-")
                    : countText(
                        finding.getLineNumber()
                    )
            )
        );
    }

    if (!findings.empty())
    {
        findingsTable->selectRow(0);
    }
    else
    {
        detailView->setPlainText(
            "No security findings detected "
            "by the current scanning rules."
        );
    }

    statusBar()->showMessage(
        QString("Scan completed | Skipped: %1")
            .arg(
                countText(
                    result.getSkippedFiles()
                )
            )
    );
}

void MainWindow::showFindingDetails()
{
    const int row =
        findingsTable->currentRow();

    const auto& findings =
        currentResult.getFindings();

    if (row < 0 ||
        static_cast<std::size_t>(row)
            >= findings.size())
    {
        detailView->clear();
        return;
    }

    const auto& finding = findings[row];

    QString location =
        QString::fromStdString(
            finding.getFilePath()
        );

    if (finding.getLineNumber() > 0)
    {
        location += ":" +
            countText(
                finding.getLineNumber()
            );
    }

    QString details;

    details += QString("[%1] %2\n")
        .arg(
            QString::fromStdString(
                finding.getSeverityString()
            ),
            QString::fromStdString(
                finding.getRuleId()
            )
        );

    details += "Location: " + location + "\n\n";

    details += "Description\n";

    details += QString::fromStdString(
        finding.getDescription()
    );

    details += "\n\nRecommendation\n";

    details += QString::fromStdString(
        finding.getRecommendation()
    );

    detailView->setPlainText(details);
}

void MainWindow::applyStyle()
{
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #101114;
            color: #E2E8F0;
            font-family: "Helvetica Neue";
            font-size: 13px;
        }

        QLabel {
            background-color: transparent;
        }

        QLabel#logo {
            font-size: 26px;
            font-weight: 700;
            color: #6EE7B7;
        }

        QLabel#pageTitle {
            font-size: 25px;
            font-weight: 600;
        }

        QLabel#sectionTitle {
            font-size: 16px;
            font-weight: 600;
        }

        QLabel#muted {
            color: #8993A3;
            font-size: 12px;
        }

        QFrame#statCard {
            background-color: #1B1E23;
            border: 1px solid #2B3038;
            border-radius: 10px;
        }

        QLineEdit, QComboBox {
            background-color: #1B1E23;
            border: 1px solid #343A44;
            border-radius: 7px;
            padding: 11px;
            min-height: 18px;
        }

        QLineEdit:focus {
            border: 1px solid #6EE7B7;
        }

        QComboBox QAbstractItemView {
            background-color: #1B1E23;
            color: #E2E8F0;
            selection-background-color: #28483F;
        }

        QPushButton {
            background-color: #242831;
            border: 1px solid #343A44;
            border-radius: 7px;
            padding: 11px 22px;
            font-weight: 500;
        }

        QPushButton:hover {
            background-color: #313641;
        }

        QPushButton#primaryButton {
            background-color: #6EE7B7;
            color: #10251E;
            border: none;
            font-weight: 600;
        }

        QPushButton#primaryButton:hover {
            background-color: #A7F3D0;
        }

        QPushButton:disabled,
        QPushButton#primaryButton:disabled {
            background-color: #292D35;
            color: #747D8A;
        }

        QTableWidget {
            background-color: #1B1E23;
            alternate-background-color: #20232A;
            border: 1px solid #2B3038;
            border-radius: 8px;
            selection-background-color: #28483F;
            selection-color: #FFFFFF;
            outline: none;
        }

        QTableWidget::item {
            padding: 6px;
        }

        QHeaderView::section {
            background-color: #242831;
            color: #A8B0BE;
            border: none;
            padding: 10px;
            font-weight: 600;
        }

        QPlainTextEdit {
            background-color: #1B1E23;
            border: 1px solid #2B3038;
            border-radius: 8px;
            padding: 12px;
            color: #CBD5E1;
        }

        QProgressBar {
            background-color: #242831;
            border: none;
            border-radius: 2px;
        }

        QProgressBar::chunk {
            background-color: #6EE7B7;
        }

        QScrollBar:vertical {
            background: #15171B;
            width: 8px;
            margin: 0px;
        }

        QScrollBar::handle:vertical {
            background: #454C58;
            border-radius: 4px;
            min-height: 20px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )");
}
