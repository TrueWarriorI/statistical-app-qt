#include "estimationwidget.h"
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
#include <QRegularExpression>

EstimationWidget::EstimationWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void EstimationWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Distribution selection
    QGroupBox *selectionGroup = new QGroupBox("Estimator Selection", this);
    QHBoxLayout *selectionLayout = new QHBoxLayout(selectionGroup);

    selectionLayout->addWidget(new QLabel("Distribution:", this));
    distributionComboBox = new QComboBox(this);
    distributionComboBox->addItem("Normal");
    distributionComboBox->addItem("Weibull");
    distributionComboBox->addItem("Student's t");

    selectionLayout->addWidget(distributionComboBox);
    selectionLayout->addStretch();

    mainLayout->addWidget(selectionGroup);

    // Data input group
    QGroupBox *dataGroup = new QGroupBox("Data Input", this);
    QVBoxLayout *dataLayout = new QVBoxLayout(dataGroup);

    // Data table
    dataTable = new QTableWidget(0, 2, this);
    dataTable->setHorizontalHeaderLabels({"Value", "Censored"});
    dataTable->horizontalHeader()->setStretchLastSection(true);
    dataTable->setMinimumHeight(200);
    dataLayout->addWidget(dataTable);

    // Data control buttons
    QHBoxLayout *dataControlLayout = new QHBoxLayout();
    addPointButton = new QPushButton("Add Point", this);
    removePointButton = new QPushButton("Remove Selected", this);
    clearDataButton = new QPushButton("Clear All", this);
    loadFileButton = new QPushButton("Load from File", this);

    dataControlLayout->addWidget(addPointButton);
    dataControlLayout->addWidget(removePointButton);
    dataControlLayout->addWidget(clearDataButton);
    dataControlLayout->addWidget(loadFileButton);
    dataControlLayout->addStretch();

    dataLayout->addLayout(dataControlLayout);
    mainLayout->addWidget(dataGroup);

    // Initial guess group
    QGroupBox *guessGroup = new QGroupBox("Initial Parameter Guess (Optional)", this);
    QVBoxLayout *guessLayout = new QVBoxLayout(guessGroup);

    useInitialGuessCheckBox = new QCheckBox("Use custom initial guess", this);
    guessLayout->addWidget(useInitialGuessCheckBox);

    QFormLayout *guessFormLayout = new QFormLayout();
    initialParam1Edit = new QLineEdit("1.0", this);
    initialParam1Edit->setEnabled(false);
    guessFormLayout->addRow("Parameter 1:", initialParam1Edit);

    initialParam2Edit = new QLineEdit("1.0", this);
    initialParam2Edit->setEnabled(false);
    guessFormLayout->addRow("Parameter 2:", initialParam2Edit);

    initialParam3Edit = new QLineEdit("1.0", this);
    initialParam3Edit->setEnabled(false);
    guessFormLayout->addRow("Parameter 3:", initialParam3Edit);

    guessLayout->addLayout(guessFormLayout);
    mainLayout->addWidget(guessGroup);

    // Estimate button
    estimateButton = new QPushButton("Estimate Parameters", this);
    estimateButton->setMinimumHeight(40);
    QFont buttonFont = estimateButton->font();
    buttonFont.setPointSize(12);
    buttonFont.setBold(true);
    estimateButton->setFont(buttonFont);
    mainLayout->addWidget(estimateButton);

    // Results display
    QGroupBox *resultsGroup = new QGroupBox("Estimation Results", this);
    QVBoxLayout *resultsLayout = new QVBoxLayout(resultsGroup);

    resultsTextEdit = new QTextEdit(this);
    resultsTextEdit->setReadOnly(true);
    resultsLayout->addWidget(resultsTextEdit);

    QPushButton *saveResultsButton = new QPushButton("Save Results", this);
    resultsLayout->addWidget(saveResultsButton);

    mainLayout->addWidget(resultsGroup);

    setLayout(mainLayout);

    // Connect signals
    connect(distributionComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &EstimationWidget::onDistributionChanged);
    connect(addPointButton, &QPushButton::clicked,
            this, &EstimationWidget::onAddDataPoint);
    connect(removePointButton, &QPushButton::clicked,
            this, &EstimationWidget::onRemoveDataPoint);
    connect(clearDataButton, &QPushButton::clicked,
            this, &EstimationWidget::onClearData);
    connect(loadFileButton, &QPushButton::clicked,
            this, &EstimationWidget::onLoadFromFile);
    connect(estimateButton, &QPushButton::clicked,
            this, &EstimationWidget::onEstimate);
    connect(saveResultsButton, &QPushButton::clicked,
            this, &EstimationWidget::onSaveResults);
    connect(useInitialGuessCheckBox, &QCheckBox::toggled,
            [this](bool checked) {
                initialParam1Edit->setEnabled(checked);
                initialParam2Edit->setEnabled(checked);
                initialParam3Edit->setEnabled(checked);
            });

    // Initialize
    onDistributionChanged(0);

    // Add some sample data
    for (int i = 0; i < 5; ++i) {
        onAddDataPoint();
    }
}

void EstimationWidget::onDistributionChanged(int index)
{
    updateParameterInputs();
}

void EstimationWidget::updateParameterInputs()
{
    // Update initial guess labels based on distribution
    // This could be expanded to show different parameter names
}

void EstimationWidget::onAddDataPoint()
{
    int row = dataTable->rowCount();
    dataTable->insertRow(row);

    // Add default value
    QTableWidgetItem *valueItem = new QTableWidgetItem("0.0");
    dataTable->setItem(row, 0, valueItem);

    // Add checkbox for censored status
    QCheckBox *censoredCheckBox = new QCheckBox();
    dataTable->setCellWidget(row, 1, censoredCheckBox);
}

void EstimationWidget::onRemoveDataPoint()
{
    int currentRow = dataTable->currentRow();
    if (currentRow >= 0) {
        dataTable->removeRow(currentRow);
    }
}

void EstimationWidget::onClearData()
{
    dataTable->setRowCount(0);
}

void EstimationWidget::onLoadFromFile()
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

        QStringList parts = line.split(QRegularExpression("[,\\s]+"));
        if (parts.isEmpty()) {
            continue;
        }

        bool ok;
        double value = parts[0].toDouble(&ok);
        if (!ok) {
            continue;
        }

        bool censored = false;
        if (parts.size() > 1) {
            censored = (parts[1].toLower() == "true" ||
                        parts[1].toLower() == "1" ||
                        parts[1].toLower() == "yes");
        }

        int row = dataTable->rowCount();
        dataTable->insertRow(row);

        QTableWidgetItem *valueItem = new QTableWidgetItem(QString::number(value));
        dataTable->setItem(row, 0, valueItem);

        QCheckBox *censoredCheckBox = new QCheckBox();
        censoredCheckBox->setChecked(censored);
        dataTable->setCellWidget(row, 1, censoredCheckBox);
    }

    file.close();

    QMessageBox::information(this, "Load Complete",
                             QString("Loaded %1 data points").arg(dataTable->rowCount()));
}

std::vector<DataPoint> EstimationWidget::getDataFromTable()
{
    std::vector<DataPoint> data;

    for (int i = 0; i < dataTable->rowCount(); ++i) {
        QTableWidgetItem *valueItem = dataTable->item(i, 0);
        if (!valueItem) {
            continue;
        }

        bool ok;
        double value = valueItem->text().toDouble(&ok);
        if (!ok) {
            continue;
        }

        bool censored = false;
        QCheckBox *checkBox = qobject_cast<QCheckBox*>(dataTable->cellWidget(i, 1));
        if (checkBox) {
            censored = checkBox->isChecked();
        }

        data.emplace_back(value, censored);
    }

    return data;
}

void EstimationWidget::onEstimate()
{
    // Get data from table
    std::vector<DataPoint> data = getDataFromTable();

    if (data.empty()) {
        QMessageBox::warning(this, "No Data",
                             "Please add data points before estimating parameters");
        return;
    }

    // Create appropriate estimator
    int index = distributionComboBox->currentIndex();

    try {
        switch (index) {
        case 0: { // Normal
            auto estimator = std::make_unique<NormalEstimator>();
            if (useInitialGuessCheckBox->isChecked()) {
                double mean = initialParam1Edit->text().toDouble();
                double stddev = initialParam2Edit->text().toDouble();
                estimator->setInitialGuess(mean, stddev);
            }
            currentEstimator = std::move(estimator);
            break;
        }
        case 1: { // Weibull
            auto estimator = std::make_unique<WeibullEstimator>();
            if (useInitialGuessCheckBox->isChecked()) {
                double shape = initialParam1Edit->text().toDouble();
                double scale = initialParam2Edit->text().toDouble();
                estimator->setInitialGuess(shape, scale);
            }
            currentEstimator = std::move(estimator);
            break;
        }
        case 2: { // t-Distribution
            auto estimator = std::make_unique<TDistributionEstimator>();
            if (useInitialGuessCheckBox->isChecked()) {
                double df = initialParam1Edit->text().toDouble();
                double loc = initialParam2Edit->text().toDouble();
                double scale = initialParam3Edit->text().toDouble();
                estimator->setInitialGuess(df, loc, scale);
            }
            currentEstimator = std::move(estimator);
            break;
        }
        }

        // Perform estimation
        estimateButton->setEnabled(false);
        estimateButton->setText("Estimating...");

        EstimationResult result = currentEstimator->estimate(data);

        estimateButton->setEnabled(true);
        estimateButton->setText("Estimate Parameters");

        // Display results
        displayResults(result);

        if (result.converged) {
            emit estimationCompleted();
        }
    }
    catch (const std::exception& e) {
        estimateButton->setEnabled(true);
        estimateButton->setText("Estimate Parameters");
        QMessageBox::critical(this, "Estimation Error", e.what());
    }
}

void EstimationWidget::displayResults(const EstimationResult& result)
{
    resultsTextEdit->clear();

    QString text;
    text += "=== Parameter Estimation Results ===\n\n";
    text += QString("Distribution: %1\n").arg(distributionComboBox->currentText());
    text += QString("Status: %1\n").arg(result.converged ? "CONVERGED" : "NOT CONVERGED");
    text += QString("Message: %1\n\n").arg(QString::fromStdString(result.message));

    text += "Estimated Parameters:\n";
    for (size_t i = 0; i < result.parameters.size(); ++i) {
        text += QString("  %1 = %2\n")
        .arg(QString::fromStdString(result.parameterNames[i]))
            .arg(result.parameters[i], 0, 'g', 10);
    }

    text += QString("\nLog-Likelihood: %1\n").arg(result.logLikelihood, 0, 'g', 10);
    text += QString("Iterations: %1\n").arg(result.iterations);

    if (!result.confidenceIntervals.empty()) {
        text += "\n95% Confidence Intervals:\n";
        for (size_t i = 0; i < result.confidenceIntervals.size(); ++i) {
            text += QString("  %1: [%2, %3]\n")
            .arg(QString::fromStdString(result.parameterNames[i]))
                .arg(result.confidenceIntervals[i].first, 0, 'g', 10)
                .arg(result.confidenceIntervals[i].second, 0, 'g', 10);
        }
    }

    resultsTextEdit->setPlainText(text);
}

void EstimationWidget::onSaveResults()
{
    if (resultsTextEdit->toPlainText().isEmpty()) {
        QMessageBox::information(this, "No Results",
                                 "No estimation results to save");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Save Estimation Results",
        "",
        "Text Files (*.txt);;All Files (*)");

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
    out << resultsTextEdit->toPlainText();
    file.close();

    QMessageBox::information(this, "Save Complete",
                             "Results saved successfully");
}

QString EstimationWidget::getResultsText() const
{
    return "=== Parameter Estimation ===\n" + resultsTextEdit->toPlainText();
}

void EstimationWidget::clear()
{
    resultsTextEdit->clear();
    dataTable->setRowCount(0);
}
