/*#include "chartwidget.h"
#include "distributions.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QPainter>
#include <QPen>
#include <QFont>
#include <cmath>
#include <algorithm>
#include <memory>

ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent), currentPlotType(None)
{
    setupUI();
}

void ChartWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Control panel
    QGroupBox *controlGroup = new QGroupBox("Chart Controls", this);
    QHBoxLayout *controlLayout = new QHBoxLayout(controlGroup);

    infoLabel = new QLabel("No chart loaded", this);
    controlLayout->addWidget(infoLabel);

    exportButton = new QPushButton("Export Chart", this);
    clearButton = new QPushButton("Clear Chart", this);

    controlLayout->addWidget(exportButton);
    controlLayout->addWidget(clearButton);
    controlLayout->addStretch();

    mainLayout->addWidget(controlGroup);

    // Chart area (this widget will be used for drawing)
    setMinimumHeight(600);
    setStyleSheet("background-color: white;");

    setLayout(mainLayout);

    // Connect signals
    connect(exportButton, &QPushButton::clicked, this, &ChartWidget::onExportChart);
    connect(clearButton, &QPushButton::clicked, this, &ChartWidget::clear);
}

void ChartWidget::plotDistribution(const QString& distributionName,
                                   const std::vector<double>& parameters)
{
    this->distributionName = distributionName;
    this->distributionParams = parameters;
    this->currentPlotType = DistributionPlot;

    QString paramStr;
    for (size_t i = 0; i < parameters.size(); ++i) {
        if (i > 0) paramStr += ", ";
        paramStr += QString::number(parameters[i], 'g', 4);
    }
    infoLabel->setText(QString("%1 Distribution (%2)").arg(distributionName).arg(paramStr));

    update(); // Trigger repaint
}

void ChartWidget::plotRegression(const std::vector<Point>& data,
                                 const RegressionResult& result)
{
    this->regressionData = data;
    this->regressionResult = result;
    this->currentPlotType = RegressionPlot;

    infoLabel->setText(QString("Polynomial Regression (Degree %1, R² = %2)")
                           .arg(result.degree)
                           .arg(result.rSquared, 0, 'f', 4));

    update(); // Trigger repaint
}

void ChartWidget::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Get drawing area (leave space for controls at top)
    QRect chartRect = rect();
    chartRect.setTop(80); // Space for control panel
    chartRect.adjust(50, 20, -50, -50); // Margins

    if (currentPlotType == DistributionPlot) {
        drawDistributionChart(painter, chartRect);
    }
    else if (currentPlotType == RegressionPlot) {
        drawRegressionChart(painter, chartRect);
    }
    else {
        // Draw placeholder
        painter.setPen(Qt::gray);
        painter.setFont(QFont("Arial", 16));
        painter.drawText(chartRect, Qt::AlignCenter,
                         "No chart loaded\nUse Distribution or Regression tabs to plot data");
    }
}

void ChartWidget::drawDistributionChart(QPainter& painter, const QRect& rect)
{
    try {
        // Create distribution - используем ::Distribution для глобального класса
        std::unique_ptr<::Distribution> dist;

        if (distributionName == "Normal" && distributionParams.size() >= 2) {
            dist = std::make_unique<NormalDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Student's t" && distributionParams.size() >= 1) {
            dist = std::make_unique<TDistribution>(distributionParams[0]);
        }
        else if (distributionName == "Chi-Squared" && distributionParams.size() >= 1) {
            dist = std::make_unique<ChiSquaredDistribution>(distributionParams[0]);
        }
        else if (distributionName == "F" && distributionParams.size() >= 2) {
            dist = std::make_unique<FDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Weibull" && distributionParams.size() >= 2) {
            dist = std::make_unique<WeibullDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Non-Central Chi-Squared" && distributionParams.size() >= 2) {
            dist = std::make_unique<NonCentralChiSquaredDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Non-Central F" && distributionParams.size() >= 3) {
            dist = std::make_unique<NonCentralFDistribution>(distributionParams[0], distributionParams[1], distributionParams[2]);
        }
        else if (distributionName == "Non-Central t" && distributionParams.size() >= 2) {
            dist = std::make_unique<NonCentralTDistribution>(distributionParams[0], distributionParams[1]);
        }
        else {
            painter.drawText(rect, Qt::AlignCenter, "Unsupported distribution");
            return;
        }

        // Determine range
        double xMin, xMax;
        if (distributionName == "Normal") {
            double mean = distributionParams[0];
            double stddev = distributionParams[1];
            xMin = mean - 4 * stddev;
            xMax = mean + 4 * stddev;
        }
        else if (distributionName == "Weibull" || distributionName == "Chi-Squared" ||
                 distributionName == "Non-Central Chi-Squared") {
            xMin = 0;
            xMax = 10;
        }
        else if (distributionName == "Student's t" || distributionName == "Non-Central t") {
            xMin = -5;
            xMax = 5;
        }
        else if (distributionName == "F" || distributionName == "Non-Central F") {
            xMin = 0;
            xMax = 5;
        }
        else {
            xMin = -5;
            xMax = 5;
        }

        // Calculate points
        int numPoints = 200;
        std::vector<QPointF> pdfPoints;
        std::vector<QPointF> cdfPoints;
        double maxPDF = 0;

        for (int i = 0; i <= numPoints; ++i) {
            double x = xMin + (xMax - xMin) * i / numPoints;

            try {
                double pdf = dist->pdf(x);
                double cdf = dist->cdf(x);

                if (std::isfinite(pdf) && pdf >= 0) {
                    pdfPoints.push_back(QPointF(x, pdf));
                    maxPDF = std::max(maxPDF, pdf);
                }
                if (std::isfinite(cdf) && cdf >= 0 && cdf <= 1) {
                    cdfPoints.push_back(QPointF(x, cdf));
                }
            }
            catch (...) {
                // Skip invalid points
            }
        }

        if (pdfPoints.empty() || cdfPoints.empty()) {
            painter.drawText(rect, Qt::AlignCenter, "Unable to compute distribution");
            return;
        }

        // Draw axes
        painter.setPen(QPen(Qt::black, 2));
        painter.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom()); // X axis
        painter.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom()); // Y axis

        // Draw axis labels
        painter.setFont(QFont("Arial", 10));
        painter.drawText(rect.left() - 40, rect.bottom() + 30, "x");
        painter.drawText(rect.right() - 20, rect.bottom() + 30, QString::number(xMax, 'f', 1));
        painter.drawText(rect.left() - 20, rect.bottom() + 15, QString::number(xMin, 'f', 1));

        // Transform points to screen coordinates
        auto transformPoint = [&](const QPointF& p, double yMax) -> QPointF {
            double xRatio = (p.x() - xMin) / (xMax - xMin);
            double yRatio = p.y() / yMax;

            double screenX = rect.left() + xRatio * rect.width();
            double screenY = rect.bottom() - yRatio * rect.height();

            return QPointF(screenX, screenY);
        };

        // Draw PDF (blue line)
        painter.setPen(QPen(Qt::blue, 2));
        for (size_t i = 1; i < pdfPoints.size(); ++i) {
            QPointF p1 = transformPoint(pdfPoints[i-1], maxPDF * 1.1);
            QPointF p2 = transformPoint(pdfPoints[i], maxPDF * 1.1);
            painter.drawLine(p1, p2);
        }

        // Draw CDF (red line)
        painter.setPen(QPen(Qt::red, 2));
        for (size_t i = 1; i < cdfPoints.size(); ++i) {
            QPointF p1 = transformPoint(cdfPoints[i-1], 1.0);
            QPointF p2 = transformPoint(cdfPoints[i], 1.0);
            painter.drawLine(p1, p2);
        }

        // Draw legend
        painter.setFont(QFont("Arial", 10));
        int legendX = rect.right() - 100;
        int legendY = rect.top() + 20;

        painter.setPen(QPen(Qt::blue, 2));
        painter.drawLine(legendX, legendY, legendX + 30, legendY);
        painter.setPen(Qt::black);
        painter.drawText(legendX + 35, legendY + 5, "PDF");

        painter.setPen(QPen(Qt::red, 2));
        painter.drawLine(legendX, legendY + 20, legendX + 30, legendY + 20);
        painter.setPen(Qt::black);
        painter.drawText(legendX + 35, legendY + 25, "CDF");
    }
    catch (const std::exception& e) {
        painter.drawText(rect, Qt::AlignCenter, QString("Error: %1").arg(e.what()));
    }
}

void ChartWidget::drawRegressionChart(QPainter& painter, const QRect& rect)
{
    if (regressionData.empty()) {
        painter.drawText(rect, Qt::AlignCenter, "No regression data");
        return;
    }

    // Find data range
    double xMin = regressionData[0].x;
    double xMax = regressionData[0].x;
    double yMin = regressionData[0].y;
    double yMax = regressionData[0].y;

    for (const auto& point : regressionData) {
        xMin = std::min(xMin, point.x);
        xMax = std::max(xMax, point.x);
        yMin = std::min(yMin, point.y);
        yMax = std::max(yMax, point.y);
    }

    // Add margin
    double xRange = xMax - xMin;
    double yRange = yMax - yMin;

    if (xRange < 1e-10) xRange = 1.0;
    if (yRange < 1e-10) yRange = 1.0;

    xMin -= 0.1 * xRange;
    xMax += 0.1 * xRange;
    yMin -= 0.1 * yRange;
    yMax += 0.1 * yRange;

    // Draw axes
    painter.setPen(QPen(Qt::black, 2));
    painter.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom()); // X axis
    painter.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom()); // Y axis

    // Draw axis labels
    painter.setFont(QFont("Arial", 9));
    painter.drawText(rect.left() - 40, rect.bottom() + 15, QString::number(xMin, 'f', 1));
    painter.drawText(rect.right() - 30, rect.bottom() + 15, QString::number(xMax, 'f', 1));
    painter.drawText(rect.left() - 40, rect.bottom(), QString::number(yMin, 'f', 1));
    painter.drawText(rect.left() - 40, rect.top() + 10, QString::number(yMax, 'f', 1));

    // Transform function
    auto transformPoint = [&](double x, double y) -> QPointF {
        double xRatio = (x - xMin) / (xMax - xMin);
        double yRatio = (y - yMin) / (yMax - yMin);

        double screenX = rect.left() + xRatio * rect.width();
        double screenY = rect.bottom() - yRatio * rect.height();

        return QPointF(screenX, screenY);
    };

    // Draw fitted curve (blue line)
    painter.setPen(QPen(Qt::blue, 2));
    int numCurvePoints = 200;
    for (int i = 1; i <= numCurvePoints; ++i) {
        double x1 = xMin + (xMax - xMin) * (i - 1) / numCurvePoints;
        double x2 = xMin + (xMax - xMin) * i / numCurvePoints;

        double y1 = regressionResult.predict(x1);
        double y2 = regressionResult.predict(x2);

        QPointF p1 = transformPoint(x1, y1);
        QPointF p2 = transformPoint(x2, y2);

        painter.drawLine(p1, p2);
    }

    // Draw data points (red circles)
    painter.setPen(QPen(Qt::red, 2));
    painter.setBrush(Qt::red);

    for (const auto& point : regressionData) {
        QPointF screenPoint = transformPoint(point.x, point.y);
        painter.drawEllipse(screenPoint, 4, 4);
    }

    // Draw legend
    painter.setFont(QFont("Arial", 10));
    int legendX = rect.right() - 120;
    int legendY = rect.top() + 20;

    painter.setPen(QPen(Qt::blue, 2));
    painter.drawLine(legendX, legendY, legendX + 30, legendY);
    painter.setPen(Qt::black);
    painter.drawText(legendX + 35, legendY + 5, "Fitted Curve");

    painter.setPen(Qt::red);
    painter.setBrush(Qt::red);
    painter.drawEllipse(QPointF(legendX + 15, legendY + 20), 4, 4);
    painter.setPen(Qt::black);
    painter.drawText(legendX + 35, legendY + 25, "Data Points");
}

void ChartWidget::onExportChart()
{
    if (currentPlotType == None) {
        QMessageBox::information(this, "No Chart", "No chart to export");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export Chart",
        "",
        "PNG Image (*.png);;JPEG Image (*.jpg)");

    if (fileName.isEmpty()) {
        return;
    }

    QPixmap pixmap(size());
    render(&pixmap);

    if (pixmap.save(fileName)) {
        QMessageBox::information(this, "Export Successful", "Chart exported successfully");
    } else {
        QMessageBox::warning(this, "Export Failed", "Failed to export chart");
    }
}

void ChartWidget::clear()
{
    currentPlotType = None;
    infoLabel->setText("No chart loaded");
    update();
}*/

#include "chartwidget.h"
#include "distributions.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFileDialog>
#include <QPainter>
#include <QPen>
#include <QFont>
#include <QDebug>
#include <cmath>
#include <algorithm>
#include <memory>

ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent), currentPlotType(None)
{
    setupUI();
}

void ChartWidget::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(5);

    // Control panel (вверху)
    QGroupBox *controlGroup = new QGroupBox("Chart Controls", this);
    QHBoxLayout *controlLayout = new QHBoxLayout(controlGroup);

    infoLabel = new QLabel("No chart loaded", this);
    infoLabel->setStyleSheet("font-weight: bold;");
    controlLayout->addWidget(infoLabel);

    exportButton = new QPushButton("Export Chart", this);
    clearButton = new QPushButton("Clear Chart", this);

    controlLayout->addWidget(exportButton);
    controlLayout->addWidget(clearButton);
    controlLayout->addStretch();

    mainLayout->addWidget(controlGroup);

    // НОВОЕ: Отдельный виджет для рисования графика
    chartArea = new ChartCanvas(this);
    chartArea->setMinimumHeight(500);
    chartArea->setStyleSheet("background-color: white; border: 1px solid #ccc;");

    mainLayout->addWidget(chartArea, 1); // stretch factor = 1

    setLayout(mainLayout);

    // Connect signals
    connect(exportButton, &QPushButton::clicked, this, &ChartWidget::onExportChart);
    connect(clearButton, &QPushButton::clicked, this, &ChartWidget::clear);
}

void ChartWidget::plotDistribution(const QString& distributionName,
                                   const std::vector<double>& parameters)
{
    qDebug() << "ChartWidget::plotDistribution called!";
    qDebug() << "Distribution:" << distributionName;
    qDebug() << "Parameters count:" << parameters.size();

    this->distributionName = distributionName;
    this->distributionParams = parameters;
    this->currentPlotType = DistributionPlot;

    QString paramStr;
    for (size_t i = 0; i < parameters.size(); ++i) {
        if (i > 0) paramStr += ", ";
        paramStr += QString::number(parameters[i], 'g', 4);
    }
    infoLabel->setText(QString("%1 Distribution (%2)").arg(distributionName).arg(paramStr));

    qDebug() << "Calling chartArea->update()...";
    chartArea->update(); // Trigger repaint ТОЛЬКО области графика
}

void ChartWidget::plotRegression(const std::vector<Point>& data,
                                 const RegressionResult& result)
{
    qDebug() << "ChartWidget::plotRegression called!";
    qDebug() << "Data points:" << data.size();

    this->regressionData = data;
    this->regressionResult = result;
    this->currentPlotType = RegressionPlot;

    infoLabel->setText(QString("Polynomial Regression (Degree %1, R² = %2)")
                           .arg(result.degree)
                           .arg(result.rSquared, 0, 'f', 4));

    qDebug() << "Calling chartArea->update()...";
    chartArea->update(); // Trigger repaint ТОЛЬКО области графика
}

void ChartWidget::drawDistributionChart(QPainter& painter, const QRect& rect)
{
    qDebug() << "Drawing distribution chart...";

    try {
        // Create distribution
        std::unique_ptr<::Distribution> dist;

        if (distributionName == "Normal" && distributionParams.size() >= 2) {
            dist = std::make_unique<NormalDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Student's t" && distributionParams.size() >= 1) {
            dist = std::make_unique<TDistribution>(distributionParams[0]);
        }
        else if (distributionName == "Chi-Squared" && distributionParams.size() >= 1) {
            dist = std::make_unique<ChiSquaredDistribution>(distributionParams[0]);
        }
        else if (distributionName == "F" && distributionParams.size() >= 2) {
            dist = std::make_unique<FDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Weibull" && distributionParams.size() >= 2) {
            dist = std::make_unique<WeibullDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Non-Central Chi-Squared" && distributionParams.size() >= 2) {
            dist = std::make_unique<NonCentralChiSquaredDistribution>(distributionParams[0], distributionParams[1]);
        }
        else if (distributionName == "Non-Central F" && distributionParams.size() >= 3) {
            dist = std::make_unique<NonCentralFDistribution>(distributionParams[0], distributionParams[1], distributionParams[2]);
        }
        else if (distributionName == "Non-Central t" && distributionParams.size() >= 2) {
            dist = std::make_unique<NonCentralTDistribution>(distributionParams[0], distributionParams[1]);
        }
        else {
            painter.setPen(Qt::red);
            painter.drawText(rect, Qt::AlignCenter, "Unsupported distribution or invalid parameters");
            return;
        }

        // Determine range
        double xMin, xMax;
        if (distributionName == "Normal") {
            double mean = distributionParams[0];
            double stddev = distributionParams[1];
            xMin = mean - 4 * stddev;
            xMax = mean + 4 * stddev;
        }
        else if (distributionName == "Weibull" || distributionName == "Chi-Squared" ||
                 distributionName == "Non-Central Chi-Squared") {
            xMin = 0;
            xMax = 10;
        }
        else if (distributionName == "Student's t" || distributionName == "Non-Central t") {
            xMin = -5;
            xMax = 5;
        }
        else if (distributionName == "F" || distributionName == "Non-Central F") {
            xMin = 0;
            xMax = 5;
        }
        else {
            xMin = -5;
            xMax = 5;
        }

        // Calculate points
        int numPoints = 200;
        std::vector<QPointF> pdfPoints;
        std::vector<QPointF> cdfPoints;
        double maxPDF = 0;

        for (int i = 0; i <= numPoints; ++i) {
            double x = xMin + (xMax - xMin) * i / numPoints;

            try {
                double pdf = dist->pdf(x);
                double cdf = dist->cdf(x);

                if (std::isfinite(pdf) && pdf >= 0) {
                    pdfPoints.push_back(QPointF(x, pdf));
                    maxPDF = std::max(maxPDF, pdf);
                }
                if (std::isfinite(cdf) && cdf >= 0 && cdf <= 1) {
                    cdfPoints.push_back(QPointF(x, cdf));
                }
            }
            catch (...) {
                // Skip invalid points
            }
        }

        if (pdfPoints.empty() || cdfPoints.empty()) {
            painter.drawText(rect, Qt::AlignCenter, "Unable to compute distribution");
            return;
        }

        // Draw axes
        painter.setPen(QPen(Qt::black, 2));
        painter.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom()); // X axis
        painter.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom()); // Y axis

        // Draw axis labels
        painter.setFont(QFont("Arial", 9));
        painter.setPen(Qt::black);
        painter.drawText(rect.right() - 30, rect.bottom() + 20, QString::number(xMax, 'f', 1));
        painter.drawText(rect.left() - 10, rect.bottom() + 20, QString::number(xMin, 'f', 1));

        // Transform points to screen coordinates
        auto transformPoint = [&](const QPointF& p, double yMax) -> QPointF {
            double xRatio = (p.x() - xMin) / (xMax - xMin);
            double yRatio = p.y() / yMax;

            double screenX = rect.left() + xRatio * rect.width();
            double screenY = rect.bottom() - yRatio * rect.height();

            return QPointF(screenX, screenY);
        };

        // Draw PDF (blue line)
        painter.setPen(QPen(Qt::blue, 2));
        for (size_t i = 1; i < pdfPoints.size(); ++i) {
            QPointF p1 = transformPoint(pdfPoints[i-1], maxPDF * 1.1);
            QPointF p2 = transformPoint(pdfPoints[i], maxPDF * 1.1);
            painter.drawLine(p1, p2);
        }

        // Draw CDF (red line)
        painter.setPen(QPen(Qt::red, 2));
        for (size_t i = 1; i < cdfPoints.size(); ++i) {
            QPointF p1 = transformPoint(cdfPoints[i-1], 1.0);
            QPointF p2 = transformPoint(cdfPoints[i], 1.0);
            painter.drawLine(p1, p2);
        }

        // Draw legend
        painter.setFont(QFont("Arial", 10));
        int legendX = rect.right() - 100;
        int legendY = rect.top() + 20;

        painter.setPen(QPen(Qt::blue, 2));
        painter.drawLine(legendX, legendY, legendX + 30, legendY);
        painter.setPen(Qt::black);
        painter.drawText(legendX + 35, legendY + 5, "PDF");

        painter.setPen(QPen(Qt::red, 2));
        painter.drawLine(legendX, legendY + 20, legendX + 30, legendY + 20);
        painter.setPen(Qt::black);
        painter.drawText(legendX + 35, legendY + 25, "CDF");

        qDebug() << "Distribution chart drawn successfully!";
    }
    catch (const std::exception& e) {
        painter.setPen(Qt::red);
        painter.drawText(rect, Qt::AlignCenter, QString("Error: %1").arg(e.what()));
    }
}

void ChartWidget::drawRegressionChart(QPainter& painter, const QRect& rect)
{
    if (regressionData.empty()) {
        painter.drawText(rect, Qt::AlignCenter, "No regression data");
        return;
    }

    // Find data range
    double xMin = regressionData[0].x;
    double xMax = regressionData[0].x;
    double yMin = regressionData[0].y;
    double yMax = regressionData[0].y;

    for (const auto& point : regressionData) {
        xMin = std::min(xMin, point.x);
        xMax = std::max(xMax, point.x);
        yMin = std::min(yMin, point.y);
        yMax = std::max(yMax, point.y);
    }

    // Add margin
    double xRange = xMax - xMin;
    double yRange = yMax - yMin;

    if (xRange < 1e-10) xRange = 1.0;
    if (yRange < 1e-10) yRange = 1.0;

    xMin -= 0.1 * xRange;
    xMax += 0.1 * xRange;
    yMin -= 0.1 * yRange;
    yMax += 0.1 * yRange;

    // Draw axes
    painter.setPen(QPen(Qt::black, 2));
    painter.drawLine(rect.left(), rect.bottom(), rect.right(), rect.bottom()); // X axis
    painter.drawLine(rect.left(), rect.top(), rect.left(), rect.bottom()); // Y axis

    // Draw axis labels
    painter.setFont(QFont("Arial", 9));
    painter.drawText(rect.left() - 40, rect.bottom() + 15, QString::number(xMin, 'f', 1));
    painter.drawText(rect.right() - 30, rect.bottom() + 15, QString::number(xMax, 'f', 1));
    painter.drawText(rect.left() - 40, rect.bottom(), QString::number(yMin, 'f', 1));
    painter.drawText(rect.left() - 40, rect.top() + 10, QString::number(yMax, 'f', 1));

    // Transform function
    auto transformPoint = [&](double x, double y) -> QPointF {
        double xRatio = (x - xMin) / (xMax - xMin);
        double yRatio = (y - yMin) / (yMax - yMin);

        double screenX = rect.left() + xRatio * rect.width();
        double screenY = rect.bottom() - yRatio * rect.height();

        return QPointF(screenX, screenY);
    };

    // Draw fitted curve (blue line)
    painter.setPen(QPen(Qt::blue, 2));
    int numCurvePoints = 200;
    for (int i = 1; i <= numCurvePoints; ++i) {
        double x1 = xMin + (xMax - xMin) * (i - 1) / numCurvePoints;
        double x2 = xMin + (xMax - xMin) * i / numCurvePoints;

        double y1 = regressionResult.predict(x1);
        double y2 = regressionResult.predict(x2);

        QPointF p1 = transformPoint(x1, y1);
        QPointF p2 = transformPoint(x2, y2);

        painter.drawLine(p1, p2);
    }

    // Draw data points (red circles)
    painter.setPen(QPen(Qt::red, 2));
    painter.setBrush(Qt::red);

    for (const auto& point : regressionData) {
        QPointF screenPoint = transformPoint(point.x, point.y);
        painter.drawEllipse(screenPoint, 4, 4);
    }

    // Draw legend
    painter.setFont(QFont("Arial", 10));
    int legendX = rect.right() - 120;
    int legendY = rect.top() + 20;

    painter.setPen(QPen(Qt::blue, 2));
    painter.drawLine(legendX, legendY, legendX + 30, legendY);
    painter.setPen(Qt::black);
    painter.drawText(legendX + 35, legendY + 5, "Fitted Curve");

    painter.setPen(Qt::red);
    painter.setBrush(Qt::red);
    painter.drawEllipse(QPointF(legendX + 15, legendY + 20), 4, 4);
    painter.setPen(Qt::black);
    painter.drawText(legendX + 35, legendY + 25, "Data Points");
}

void ChartWidget::onExportChart()
{
    if (currentPlotType == None) {
        QMessageBox::information(this, "No Chart", "No chart to export");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Export Chart",
        "",
        "PNG Image (*.png);;JPEG Image (*.jpg)");

    if (fileName.isEmpty()) {
        return;
    }

    // ВАЖНО: Рендерим ТОЛЬКО область графика
    QPixmap pixmap(chartArea->size());
    chartArea->render(&pixmap);

    if (pixmap.save(fileName)) {
        QMessageBox::information(this, "Export Successful", "Chart exported successfully");
    } else {
        QMessageBox::warning(this, "Export Failed", "Failed to export chart");
    }
}

void ChartWidget::clear()
{
    currentPlotType = None;
    infoLabel->setText("No chart loaded");
    chartArea->update();
}

// ============ ChartCanvas Implementation ============

ChartCanvas::ChartCanvas(ChartWidget *parent)
    : QWidget(parent), chartWidget(parent)
{
}

void ChartCanvas::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect chartRect = rect();
    chartRect.adjust(60, 30, -30, -40); // Margins for axes labels

    if (chartWidget->currentPlotType == ChartWidget::DistributionPlot) {
        chartWidget->drawDistributionChart(painter, chartRect);
    }
    else if (chartWidget->currentPlotType == ChartWidget::RegressionPlot) {
        chartWidget->drawRegressionChart(painter, chartRect);
    }
    else {
        // Draw placeholder
        painter.setPen(Qt::gray);
        painter.setFont(QFont("Arial", 14));
        painter.drawText(rect(), Qt::AlignCenter,
                         "No chart loaded\n\nUse 'Distributions' or 'Regression' tabs\nto create a plot");
    }
}
