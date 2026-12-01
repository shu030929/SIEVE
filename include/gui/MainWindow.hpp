
#pragma once

#include <QMainWindow>
#include <QFutureWatcher>
#include <QString>

#include "models/ScanResult.hpp"

class QLabel;
class QLineEdit;
class QPushButton;
class QComboBox;
class QTableWidget;
class QPlainTextEdit;
class QProgressBar;
class QCloseEvent;

struct GuiScanOutcome
{
    ScanResult result;
    QString error;
};

class MainWindow : public QMainWindow
{
private:
    QLineEdit* pathEdit;
    QComboBox* modeBox;

    QPushButton* browseButton;
    QPushButton* scanButton;

    QLabel* filesLabel;
    QLabel* findingsLabel;
    QLabel* timeLabel;
    QLabel* statusLabel;

    QLabel* criticalLabel;
    QLabel* highLabel;
    QLabel* mediumLabel;
    QLabel* lowLabel;

    QTableWidget* findingsTable;
    QPlainTextEdit* detailView;
    QProgressBar* progressBar;

    QFutureWatcher<GuiScanOutcome>* watcher;

    ScanResult currentResult;

    void setupUI();
    void applyStyle();

    void browseDirectory();
    void startScan();
    void finishScan();

    void displayResult(const ScanResult& result);
    void showFindingDetails();

    void setScanning(bool scanning);

protected:
    void closeEvent(QCloseEvent* event) override;

public:
    explicit MainWindow(QWidget* parent = nullptr);

    ~MainWindow() override;
};
