#include "regressionwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QHeaderView>
#include <QInputDialog>
#include <QRegularExpression>
#include <cmath>
#include <random>

RegressionWidget::RegressionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void RegressionWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Data input group
    QGroupBox *dataGroup = new QGroupBox("Data Points (X, Y)", this);
    QVBoxLayout *dataLayout = new QVBoxLayout(dataGroup);

    // Data table
    dataTable = new QTableWidget(0, 2, this);
    dataTable->setHorizontalHeaderLabels({"X", "Y"});
    dataTable->horizontalHeader()->setStretchLastSection(true);
    dataTable->setMinimumHeight(250);
    dataLayout->addWidget(dataTable);

    // Data control buttons
    QHBoxLayout *dataControlLayout = new QHBoxLayout();
    addPointButton = new QPushButton("Add Point", this);
    removePointButton = new QPushButton("Remove Selected", this);
    clearDataButton = new QPushButton("Clear All", this);
    loadFileButton = new QPushButton("Load from File", this);
    generateSampleButton = new QPushButton("Generate Sample Data", this);

    dataControlLayout->addWidget(addPointButton);
    dataControlLayout->addWidget(removePointButton);
    dataControlLayout->addWidget(clearDataButton);
    dataControlLayout->addWidget(loadFileButton);
    dataControlLayout->addWidget(generateSampleButton);

    dataLayout->addLayout(dataControlLayout);
    mainLayout->addWidget(dataGroup);

    // Regression settings group
    QGroupBox *settingsGroup = new QGroupBox("Regression Settings", this);
    QHBoxLayout *settingsLayout = new QHBoxLayout(settingsGroup);

    settingsLayout->addWidget(new QLabel("Polynomial Degree:", this));
    degreeSpinBox = new QSpinBox(this);
    degreeSpinBox->setMinimum(1);
    degreeSpinBox->setMaximum(10);
    degreeSpinBox->setValue(2);
    settingsLayout->addWidget(degreeSpinBox);

    settingsLayout->addStretch();

    fitButton = new QPushButton("Fit Polynomial", this);
    fitButton->setMinimumHeight(40);
    QFont buttonFont = fitButton->font();
    buttonFont.setPointSize(12);
    buttonFont.setBold(true);
    fitButton->setFont(buttonFont);
    settingsLayout->addWidget(fitButton);

    mainLayout->addWidget(settingsGroup);

    // Results display
    QGroupBox *resultsGroup = new QGroupBox("Regression Results", this);
    QVBoxLayout *resultsLayout = new QVBoxLayout(resultsGroup);

    resultsTextEdit = new QTextEdit(this);
    resultsTextEdit->setReadOnly(true);
    resultsLayout->addWidget(resultsTextEdit);

    QPushButton *saveResultsButton = new QPushButton("Save Results", this);
    resultsLayout->addWidget(saveResultsButton);

    mainLayout->addWidget(resultsGroup);

    setLayout(mainLayout);

    // Connect signals
    connect(addPointButton, &QPushButton::clicked,
            this, &RegressionWidget::onAddDataPoint);
    connect(removePointButton, &QPushButton::clicked,
            this, &RegressionWidget::onRemoveDataPoint);
    connect(clearDataButton, &QPushButton::clicked,
            this, &RegressionWidget::onClearData);
    connect(loadFileButton, &QPushButton::clicked,
            this, &RegressionWidget::onLoadFromFile);
    connect(generateSampleButton, &QPushButton::clicked,
            this, &RegressionWidget::onGenerateSampleData);
    connect(fitButton, &QPushButton::clicked,
            this, &RegressionWidget::onFitRegression);
    connect(saveResultsButton, &QPushButton::clicked,
            this, &RegressionWidget::onSaveResults);

    // Add some initial points
    for (int i = 0; i < 5; ++i) {
        onAddDataPoint();
    }
}

void RegressionWidget::onAddDataPoint()
{
    int row = dataTable->rowCount();
    dataTable->insertRow(row);

    QTableWidgetItem *xItem = new QTableWidgetItem("0.0");
    QTableWidgetItem *yItem = new QTableWidgetItem("0.0");

    dataTable->setItem(row, 0, xItem);
    dataTable->setItem(row, 1, yItem);
}

void RegressionWidget::onRemoveDataPoint()
{
    int currentRow = dataTable->currentRow();
    if (currentRow >= 0) {
        dataTable->removeRow(currentRow);
    }
}

void RegressionWidget::onClearData()
{
    dataTable->setRowCount(0);
}

void RegressionWidget::onLoadFromFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Load Data File",
        "",
        "Text Files (*.txt);;CSV Files (*.csv);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "File Error",
            "Could not open file: " + file.errorString());
        return;
    }

    dataTable->setRowCount(0);

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("#")) {
            continue;
        }

        QStringList parts = line.split(QRegularExpression("[,\\s\\t]+"));
        if (parts.size() < 2) {
            continue;
        }

        bool okX, okY;
        double x = parts[0].toDouble(&okX);
        double y = parts[1].toDouble(&okY);

        if (!okX || !okY) {
            continue;
        }

        int row = dataTable->rowCount();
        dataTable->insertRow(row);

        dataTable->setItem(row, 0, new QTableWidgetItem(QString::number(x)));
        dataTable->setItem(row, 1, new QTableWidgetItem(QString::number(y)));
    }

    file.close();

    QMessageBox::information(this, "Load Complete",
        QString("Loaded %1 data points").arg(dataTable->rowCount()));
}

void RegressionWidget::onGenerateSampleData()
{
    bool ok;
    int numPoints = QInputDialog::getInt(
        this,
        "Generate Sample Data",
        "Number of points:",
        20, 5, 1000, 1, &ok);

    if (!ok) {
        return;
    }

    dataTable->setRowCount(0);

    // Generate sample data with some noise
    // y = 2 + 3x - 0.5x^2 + noise
    std::random_device rd;
    std::mt19937 gen(rd());
    std::normal_distribution<> noise(0.0, 2.0);

    for (int i = 0; i < numPoints; ++i) {
        double x = -5.0 + (10.0 * i) / (numPoints - 1);
        double y = 2.0 + 3.0 * x - 0.5 * x * x + noise(gen);

        int row = dataTable->rowCount();
        dataTable->insertRow(row);

        dataTable->setItem(row, 0, new QTableWidgetItem(QString::number(x, 'f', 2)));
        dataTable->setItem(row, 1, new QTableWidgetItem(QString::number(y, 'f', 2)));
    }

    QMessageBox::information(this, "Sample Data Generated",
        QString("Generated %1 data points following y = 2 + 3x - 0.5x² + noise")
        .arg(numPoints));
}

std::vector<Point> RegressionWidget::getDataFromTable()
{
    std::vector<Point> data;

    for (int i = 0; i < dataTable->rowCount(); ++i) {
        QTableWidgetItem *xItem = dataTable->item(i, 0);
        QTableWidgetItem *yItem = dataTable->item(i, 1);

        if (!xItem || !yItem) {
            continue;
        }

        bool okX, okY;
        double x = xItem->text().toDouble(&okX);
        double y = yItem->text().toDouble(&okY);

        if (okX && okY) {
            data.emplace_back(x, y);
        }
    }

    return data;
}

void RegressionWidget::onFitRegression()
{
    std::vector<Point> data = getDataFromTable();

    if (data.empty()) {
        QMessageBox::warning(this, "No Data",
            "Please add data points before fitting");
        return;
    }

    int degree = degreeSpinBox->value();

    if (data.size() < static_cast<size_t>(degree + 1)) {
        QMessageBox::warning(this, "Insufficient Data",
            QString("Need at least %1 points for degree %2 polynomial")
            .arg(degree + 1).arg(degree));
        return;
    }

    try {
        fitButton->setEnabled(false);
        fitButton->setText("Fitting...");

        PolynomialRegression regression;
        RegressionResult result = regression.fit(data, degree);

        fitButton->setEnabled(true);
        fitButton->setText("Fit Polynomial");

        if (result.success) {
            lastResult = result;
            lastData = data;
            displayResults(result);
            emit regressionCompleted(data, result);
        } else {
            QMessageBox::critical(this, "Regression Error",
                QString::fromStdString(result.message));
        }
    }
    catch (const std::exception& e) {
        fitButton->setEnabled(true);
        fitButton->setText("Fit Polynomial");
        QMessageBox::critical(this, "Regression Error", e.what());
    }
}

void RegressionWidget::displayResults(const RegressionResult& result)
{
    resultsTextEdit->clear();

    QString text;
    text += "=== Polynomial Regression Results ===\n\n";
    text += QString("Degree: %1\n").arg(result.degree);
    text += QString("Status: %1\n\n").arg(result.success ? "SUCCESS" : "FAILED");

    text += "Equation:\n";
    text += QString("  %1\n\n").arg(QString::fromStdString(result.getEquation()));

    text += "Coefficients:\n";
    for (size_t i = 0; i < result.coefficients.size(); ++i) {
        text += QString("  a%1 = %2\n")
            .arg(i)
            .arg(result.coefficients[i], 0, 'g', 10);
    }

    text += QString("\nR² (R-squared): %1\n").arg(result.rSquared, 0, 'f', 6);
    text += QString("Adjusted R²: %1\n").arg(result.adjustedRSquared, 0, 'f', 6);
    text += QString("Residual Standard Error: %1\n").arg(result.residualStandardError, 0, 'g', 10);

    // Add some predictions as examples
    if (!lastData.empty() && result.success) {
        text += "\nSample Predictions:\n";
        for (size_t i = 0; i < std::min(size_t(5), lastData.size()); ++i) {
            double x = lastData[i].x;
            double yActual = lastData[i].y;
            double yPred = result.predict(x);
            double residual = yActual - yPred;

            text += QString("  x=%1: y_actual=%2, y_pred=%3, residual=%4\n")
                        .arg(x, 0, 'f', 3)
                        .arg(yActual, 0, 'f', 3)
                        .arg(yPred, 0, 'f', 3)
                        .arg(residual, 0, 'f', 3);
        }
    }

    resultsTextEdit->setPlainText(text);
}

void RegressionWidget::onSaveResults()
{
    if (resultsTextEdit->toPlainText().isEmpty()) {
        QMessageBox::information(this, "No Results",
                                 "No regression results to save");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Save Regression Results",
        "",
        "Text Files (*.txt);;CSV Files (*.csv);;All Files (*)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "File Error",
                             "Could not save file: " + file.errorString());
        return;
    }

    QTextStream out(&file);

    // Write results
    out << resultsTextEdit->toPlainText();

    // Optionally write data points
    out << "\n\n=== Data Points ===\n";
    out << "X,Y,Predicted,Residual\n";

    for (const auto& point : lastData) {
        double yPred = lastResult.predict(point.x);
        double residual = point.y - yPred;
        out << point.x << "," << point.y << "," << yPred << "," << residual << "\n";
    }

    file.close();

    QMessageBox::information(this, "Save Complete",
                             "Results saved successfully");
}

QString RegressionWidget::getResultsText() const
{
    return "=== Polynomial Regression ===\n" + resultsTextEdit->toPlainText();
}

void RegressionWidget::clear()
{
    resultsTextEdit->clear();
    dataTable->setRowCount(0);
    lastData.clear();
}
