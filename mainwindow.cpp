#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "distributionwidget.h"
#include "estimationwidget.h"
#include "regressionwidget.h"
#include "chartwidget.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QFileDialog>
#include <QTextStream>
#include <QVBoxLayout>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("StatMathApp - Statistical Analysis Tool");
    resize(1200, 800);

    setupUI();
    setupMenuBar();
    connectSignals();

    statusBar()->showMessage("Ready", 3000);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupUI()
{
    // Create central widget and layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // Create tab widget
    tabWidget = new QTabWidget(this);

    // Create widgets for each tab
    distributionWidget = new DistributionWidget(this);
    estimationWidget = new EstimationWidget(this);
    regressionWidget = new RegressionWidget(this);
    chartWidget = new ChartWidget(this);

    // Add tabs
    tabWidget->addTab(distributionWidget, "Distribution Functions");
    tabWidget->addTab(estimationWidget, "Parameter Estimation");
    tabWidget->addTab(regressionWidget, "Polynomial Regression");
    tabWidget->addTab(chartWidget, "Visualization");

    mainLayout->addWidget(tabWidget);
    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);
}

void MainWindow::setupMenuBar()
{
    // File menu
    QMenu *fileMenu = menuBar()->addMenu("&File");

    QAction *exportAction = new QAction("&Export Results...", this);
    exportAction->setShortcut(QKeySequence::Save);
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExportResults);
    fileMenu->addAction(exportAction);

    fileMenu->addSeparator();

    QAction *exitAction = new QAction("E&xit", this);
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
    fileMenu->addAction(exitAction);

    // Edit menu
    QMenu *editMenu = menuBar()->addMenu("&Edit");

    QAction *clearAction = new QAction("&Clear All", this);
    clearAction->setShortcut(QKeySequence("Ctrl+L"));
    connect(clearAction, &QAction::triggered, this, &MainWindow::onClearAll);
    editMenu->addAction(clearAction);

    // Help menu
    QMenu *helpMenu = menuBar()->addMenu("&Help");

    QAction *aboutAction = new QAction("&About", this);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAboutTriggered);
    helpMenu->addAction(aboutAction);

    QAction *aboutQtAction = new QAction("About &Qt", this);
    connect(aboutQtAction, &QAction::triggered, qApp, &QApplication::aboutQt);
    helpMenu->addAction(aboutQtAction);
}

void MainWindow::connectSignals()
{
    // Connect distribution widget to chart widget
    connect(distributionWidget, &DistributionWidget::plotRequested,
            chartWidget, &ChartWidget::plotDistribution);

    // Connect regression widget to chart widget
    connect(regressionWidget, &RegressionWidget::regressionCompleted,
            chartWidget, &ChartWidget::plotRegression);

    // Connect estimation widget signals
    connect(estimationWidget, &EstimationWidget::estimationCompleted,
            this, [this]() {
                statusBar()->showMessage("Parameter estimation completed", 3000);
            });
}

void MainWindow::onAboutTriggered()
{
    QMessageBox::about(this, "About StatMathApp",
                       "<h2>StatMathApp v1.0</h2>"
                       "<p>Statistical Analysis Tool</p>"
                       "<p>Features:</p>"
                       "<ul>"
                       "<li>Statistical Distribution Functions (CDF, PDF, Quantile)</li>"
                       "<li>Parameter Estimation (MLE with Nelder-Mead)</li>"
                       "<li>Polynomial Regression (Least Squares)</li>"
                       "<li>Data Visualization</li>"
                       "</ul>"
                       "<p>Built with Qt and Boost libraries</p>"
                       "<p>© 2025 StatMath Team</p>");
}

void MainWindow::onExportResults()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export Results",
        "",
        "Text Files (*.txt);;CSV Files (*.csv);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export Error",
                             "Could not open file for writing: " + file.errorString());
        return;
    }

    QTextStream out(&file);
    out << "StatMathApp - Exported Results\n";
    out << "==============================\n\n";

    // Export data from each widget
    out << distributionWidget->getResultsText();
    out << "\n\n";
    out << estimationWidget->getResultsText();
    out << "\n\n";
    out << regressionWidget->getResultsText();

    file.close();

    statusBar()->showMessage("Results exported to " + fileName, 3000);
    QMessageBox::information(this, "Export Successful",
                             "Results have been exported successfully.");
}

void MainWindow::onClearAll()
{
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Clear All",
        "Are you sure you want to clear all data and results?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        distributionWidget->clear();
        estimationWidget->clear();
        regressionWidget->clear();
        chartWidget->clear();

        statusBar()->showMessage("All data cleared", 3000);
    }
}
