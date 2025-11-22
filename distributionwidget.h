#ifndef DISTRIBUTIONWIDGET_H
#define DISTRIBUTIONWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QGroupBox>
#include <QLabel>
#include <memory>
#include "distributions.h"

class DistributionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DistributionWidget(QWidget *parent = nullptr);

    QString getResultsText() const;
    void clear();

signals:
    void plotRequested(const QString& distributionName,
                       const std::vector<double>& parameters);

private slots:
    void onDistributionChanged(int index);
    void onCalculateCDF();
    void onCalculatePDF();
    void onCalculateQuantile();
    void onPlotDistribution();

private:
    // UI Components
    QComboBox *distributionComboBox;

    // Parameter inputs (dynamic based on distribution)
    QLineEdit *param1Edit;
    QLineEdit *param2Edit;
    QLineEdit *param3Edit;
    QLabel *param1Label;
    QLabel *param2Label;
    QLabel *param3Label;

    QLineEdit *xValueEdit;
    QLineEdit *pValueEdit;

    QPushButton *calculateCDFButton;
    QPushButton *calculatePDFButton;
    QPushButton *calculateQuantileButton;
    QPushButton *plotButton;

    QTextEdit *resultsTextEdit;

    // Current distribution
    std::unique_ptr<Distribution> currentDistribution;

    void setupUI();
    void updateParameterInputs();
    bool validateInputs();
    void createDistribution();
    void appendResult(const QString& text);
};

#endif // DISTRIBUTIONWIDGET_H
