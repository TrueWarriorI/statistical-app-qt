/*#ifndef CHARTWIDGET_H
#define CHARTWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include "regression.h"

// Forward declaration
class Distribution;

class ChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChartWidget(QWidget *parent = nullptr);

    void clear();

public slots:
    void plotDistribution(const QString& distributionName,
                          const std::vector<double>& parameters);
    void plotRegression(const std::vector<Point>& data,
                        const RegressionResult& result);

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onExportChart();

private:
    QPushButton *exportButton;
    QPushButton *clearButton;
    QLabel *infoLabel;

    // Data for plotting
    enum PlotType { None, DistributionPlot, RegressionPlot };  // ИЗМЕНЕНО НАЗВАНИЕ
    PlotType currentPlotType;

    QString distributionName;
    std::vector<double> distributionParams;

    std::vector<Point> regressionData;
    RegressionResult regressionResult;

    void setupUI();
    void drawDistributionChart(QPainter& painter, const QRect& rect);
    void drawRegressionChart(QPainter& painter, const QRect& rect);
};

#endif // CHARTWIDGET_H*/

#ifndef CHARTWIDGET_H
#define CHARTWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include "regression.h"

// Forward declaration
class Distribution;
class ChartCanvas;

class ChartWidget : public QWidget
{
    Q_OBJECT

    friend class ChartCanvas;  // ДОБАВИТЬ ЭТУ СТРОКУ!

public:
    explicit ChartWidget(QWidget *parent = nullptr);

    void clear();

public slots:
    void plotDistribution(const QString& distributionName,
                          const std::vector<double>& parameters);
    void plotRegression(const std::vector<Point>& data,
                        const RegressionResult& result);

private slots:
    void onExportChart();

private:
    QPushButton *exportButton;
    QPushButton *clearButton;
    QLabel *infoLabel;

    QWidget *chartArea;

    // Data for plotting
    enum PlotType { None, DistributionPlot, RegressionPlot };
    PlotType currentPlotType;

    QString distributionName;
    std::vector<double> distributionParams;

    std::vector<Point> regressionData;
    RegressionResult regressionResult;

    void setupUI();
    void drawDistributionChart(QPainter& painter, const QRect& rect);
    void drawRegressionChart(QPainter& painter, const QRect& rect);
};

// Отдельный виджет для рисования
class ChartCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit ChartCanvas(ChartWidget *parent);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    ChartWidget *chartWidget;
};

#endif // CHARTWIDGET_H
