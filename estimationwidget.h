#ifndef ESTIMATIONWIDGET_H
#define ESTIMATIONWIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QTableWidget>
#include <QPushButton>
#include <QTextEdit>
#include <QLineEdit>
#include <QCheckBox>
#include <memory>
#include "estimation.h"

class EstimationWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EstimationWidget(QWidget *parent = nullptr);

    QString getResultsText() const;
    void clear();

signals:
    void estimationCompleted();

private slots:
    void onDistributionChanged(int index);
    void onAddDataPoint();
    void onRemoveDataPoint();
    void onClearData();
    void onEstimate();
    void onLoadFromFile();
    void onSaveResults();

private:
    // UI Components
    QComboBox *distributionComboBox;

    QTableWidget *dataTable;
    QPushButton *addPointButton;
    QPushButton *removePointButton;
    QPushButton *clearDataButton;
    QPushButton *loadFileButton;

    // Initial guess inputs
    QLineEdit *initialParam1Edit;
    QLineEdit *initialParam2Edit;
    QLineEdit *initialParam3Edit;
    QCheckBox *useInitialGuessCheckBox;

    QPushButton *estimateButton;
    QTextEdit *resultsTextEdit;

    // Current estimator
    std::unique_ptr<ParameterEstimator> currentEstimator;

    void setupUI();
    void updateParameterInputs();
    std::vector<DataPoint> getDataFromTable();
    void displayResults(const EstimationResult& result);
};

#endif // ESTIMATIONWIDGET_H
