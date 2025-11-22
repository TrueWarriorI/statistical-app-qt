#include "distributionwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QGroupBox>
#include <cmath>

DistributionWidget::DistributionWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void DistributionWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Distribution selection
    QGroupBox *selectionGroup = new QGroupBox("Distribution Selection", this);
    QHBoxLayout *selectionLayout = new QHBoxLayout(selectionGroup);

    selectionLayout->addWidget(new QLabel("Distribution:", this));
    distributionComboBox = new QComboBox(this);
    distributionComboBox->addItem("Normal");
    distributionComboBox->addItem("Student's t");
    distributionComboBox->addItem("Chi-Squared");
    distributionComboBox->addItem("F");
    distributionComboBox->addItem("Weibull");
    distributionComboBox->addItem("Non-Central Chi-Squared");
    distributionComboBox->addItem("Non-Central F");
    distributionComboBox->addItem("Non-Central t");

    selectionLayout->addWidget(distributionComboBox);
    selectionLayout->addStretch();

    mainLayout->addWidget(selectionGroup);

    // Parameters group
    QGroupBox *parametersGroup = new QGroupBox("Distribution Parameters", this);
    QFormLayout *parametersLayout = new QFormLayout(parametersGroup);

    param1Label = new QLabel("Parameter 1:", this);
    param1Edit = new QLineEdit("0", this);
    parametersLayout->addRow(param1Label, param1Edit);

    param2Label = new QLabel("Parameter 2:", this);
    param2Edit = new QLineEdit("1", this);
    parametersLayout->addRow(param2Label, param2Edit);

    param3Label = new QLabel("Parameter 3:", this);
    param3Edit = new QLineEdit("0", this);
    parametersLayout->addRow(param3Label, param3Edit);

    mainLayout->addWidget(parametersGroup);

    // Calculation group
    QGroupBox *calcGroup = new QGroupBox("Calculations", this);
    QVBoxLayout *calcLayout = new QVBoxLayout(calcGroup);

    // CDF calculation
    QHBoxLayout *cdfLayout = new QHBoxLayout();
    cdfLayout->addWidget(new QLabel("x value:", this));
    xValueEdit = new QLineEdit("0", this);
    cdfLayout->addWidget(xValueEdit);
    calculateCDFButton = new QPushButton("Calculate CDF", this);
    cdfLayout->addWidget(calculateCDFButton);
    calculatePDFButton = new QPushButton("Calculate PDF", this);
    cdfLayout->addWidget(calculatePDFButton);
    calcLayout->addLayout(cdfLayout);

    // Quantile calculation
    QHBoxLayout *quantileLayout = new QHBoxLayout();
    quantileLayout->addWidget(new QLabel("p value (0-1):", this));
    pValueEdit = new QLineEdit("0.5", this);
    quantileLayout->addWidget(pValueEdit);
    calculateQuantileButton = new QPushButton("Calculate Quantile", this);
    quantileLayout->addWidget(calculateQuantileButton);
    calcLayout->addLayout(quantileLayout);

    // Plot button
    plotButton = new QPushButton("Plot Distribution", this);
    calcLayout->addWidget(plotButton);

    mainLayout->addWidget(calcGroup);

    // Results display
    QGroupBox *resultsGroup = new QGroupBox("Results", this);
    QVBoxLayout *resultsLayout = new QVBoxLayout(resultsGroup);

    resultsTextEdit = new QTextEdit(this);
    resultsTextEdit->setReadOnly(true);
    resultsLayout->addWidget(resultsTextEdit);

    mainLayout->addWidget(resultsGroup);

    setLayout(mainLayout);

    // Connect signals
    connect(distributionComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &DistributionWidget::onDistributionChanged);
    connect(calculateCDFButton, &QPushButton::clicked,
            this, &DistributionWidget::onCalculateCDF);
    connect(calculatePDFButton, &QPushButton::clicked,
            this, &DistributionWidget::onCalculatePDF);
    connect(calculateQuantileButton, &QPushButton::clicked,
            this, &DistributionWidget::onCalculateQuantile);
    connect(plotButton, &QPushButton::clicked,
            this, &DistributionWidget::onPlotDistribution);

    // Initialize with first distribution
    onDistributionChanged(0);
}

void DistributionWidget::onDistributionChanged(int index)
{
    updateParameterInputs();
}

void DistributionWidget::updateParameterInputs()
{
    int index = distributionComboBox->currentIndex();

    // Hide all parameters first
    param1Label->setVisible(true);
    param1Edit->setVisible(true);
    param2Label->setVisible(true);
    param2Edit->setVisible(true);
    param3Label->setVisible(false);
    param3Edit->setVisible(false);

    switch (index) {
    case 0: // Normal
        param1Label->setText("Mean (μ):");
        param2Label->setText("Std Dev (σ):");
        param1Edit->setText("0");
        param2Edit->setText("1");
        break;

    case 1: // Student's t
        param1Label->setText("Degrees of Freedom (ν):");
        param2Label->setVisible(false);
        param2Edit->setVisible(false);
        param1Edit->setText("5");
        break;

    case 2: // Chi-Squared
        param1Label->setText("Degrees of Freedom (k):");
        param2Label->setVisible(false);
        param2Edit->setVisible(false);
        param1Edit->setText("5");
        break;

    case 3: // F
        param1Label->setText("Numerator DF (d1):");
        param2Label->setText("Denominator DF (d2):");
        param1Edit->setText("5");
        param2Edit->setText("10");
        break;

    case 4: // Weibull
        param1Label->setText("Shape (α):");
        param2Label->setText("Scale (β):");
        param1Edit->setText("1.5");
        param2Edit->setText("1");
        break;

    case 5: // Non-Central Chi-Squared
        param1Label->setText("Degrees of Freedom (k):");
        param2Label->setText("Non-centrality (λ):");
        param1Edit->setText("5");
        param2Edit->setText("2");
        break;

    case 6: // Non-Central F
        param1Label->setText("Numerator DF (d1):");
        param2Label->setText("Denominator DF (d2):");
        param3Label->setText("Non-centrality (λ):");
        param3Label->setVisible(true);
        param3Edit->setVisible(true);
        param1Edit->setText("5");
        param2Edit->setText("10");
        param3Edit->setText("2");
        break;

    case 7: // Non-Central t
        param1Label->setText("Degrees of Freedom (ν):");
        param2Label->setText("Non-centrality (δ):");
        param1Edit->setText("5");
        param2Edit->setText("2");
        break;
    }
}

bool DistributionWidget::validateInputs()
{
    bool ok;

    param1Edit->text().toDouble(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Invalid Input",
                             "Parameter 1 must be a valid number");
        return false;
    }

    if (param2Edit->isVisible()) {
        param2Edit->text().toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Invalid Input",
                                 "Parameter 2 must be a valid number");
            return false;
        }
    }

    if (param3Edit->isVisible()) {
        param3Edit->text().toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Invalid Input",
                                 "Parameter 3 must be a valid number");
            return false;
        }
    }

    return true;
}

void DistributionWidget::createDistribution()
{
    if (!validateInputs()) {
        return;
    }

    int index = distributionComboBox->currentIndex();
    double param1 = param1Edit->text().toDouble();
    double param2 = param2Edit->text().toDouble();
    double param3 = param3Edit->text().toDouble();

    try {
        switch (index) {
        case 0: // Normal
            currentDistribution = std::make_unique<NormalDistribution>(param1, param2);
            break;
        case 1: // Student's t
            currentDistribution = std::make_unique<TDistribution>(param1);
            break;
        case 2: // Chi-Squared
            currentDistribution = std::make_unique<ChiSquaredDistribution>(param1);
            break;
        case 3: // F
            currentDistribution = std::make_unique<FDistribution>(param1, param2);
            break;
        case 4: // Weibull
            currentDistribution = std::make_unique<WeibullDistribution>(param1, param2);
            break;
        case 5: // Non-Central Chi-Squared
            currentDistribution = std::make_unique<NonCentralChiSquaredDistribution>(param1, param2);
            break;
        case 6: // Non-Central F
            currentDistribution = std::make_unique<NonCentralFDistribution>(param1, param2, param3);
            break;
        case 7: // Non-Central t
            currentDistribution = std::make_unique<NonCentralTDistribution>(param1, param2);
            break;
        }
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "Error", QString("Failed to create distribution: ") + e.what());
        currentDistribution.reset();
    }
}

void DistributionWidget::onCalculateCDF()
{
    createDistribution();
    if (!currentDistribution) return;

    bool ok;
    double x = xValueEdit->text().toDouble(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Invalid Input", "x value must be a valid number");
        return;
    }

    try {
        double result = currentDistribution->cdf(x);
        appendResult(QString("CDF(%1) = %2").arg(x).arg(result, 0, 'g', 10));
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "Calculation Error", e.what());
    }
}

void DistributionWidget::onCalculatePDF()
{
    createDistribution();
    if (!currentDistribution) return;

    bool ok;
    double x = xValueEdit->text().toDouble(&ok);
    if (!ok) {
        QMessageBox::warning(this, "Invalid Input", "x value must be a valid number");
        return;
    }

    try {
        double result = currentDistribution->pdf(x);
        appendResult(QString("PDF(%1) = %2").arg(x).arg(result, 0, 'g', 10));
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "Calculation Error", e.what());
    }
}

void DistributionWidget::onCalculateQuantile()
{
    createDistribution();
    if (!currentDistribution) return;

    bool ok;
    double p = pValueEdit->text().toDouble(&ok);
    if (!ok || p < 0 || p > 1) {
        QMessageBox::warning(this, "Invalid Input", "p value must be between 0 and 1");
        return;
    }

    try {
        double result = currentDistribution->quantile(p);
        appendResult(QString("Quantile(%1) = %2").arg(p).arg(result, 0, 'g', 10));
    }
    catch (const std::exception& e) {
        QMessageBox::critical(this, "Calculation Error", e.what());
    }
}

void DistributionWidget::onPlotDistribution()
{
    createDistribution();
    if (!currentDistribution) return;

    std::vector<double> params;
    params.push_back(param1Edit->text().toDouble());
    if (param2Edit->isVisible()) {
        params.push_back(param2Edit->text().toDouble());
    }
    if (param3Edit->isVisible()) {
        params.push_back(param3Edit->text().toDouble());
    }

    emit plotRequested(distributionComboBox->currentText(), params);
    appendResult("Plot request sent to Visualization tab");
}

void DistributionWidget::appendResult(const QString& text)
{
    resultsTextEdit->append(text);
}

QString DistributionWidget::getResultsText() const
{
    return "=== Distribution Calculations ===\n" + resultsTextEdit->toPlainText();
}

void DistributionWidget::clear()
{
    resultsTextEdit->clear();
    xValueEdit->setText("0");
    pValueEdit->setText("0.5");
}
