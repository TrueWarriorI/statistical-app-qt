#ifndef REGRESSIONWIDGET_H
#define REGRESSIONWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QSpinBox>
#include <QPushButton>
#include <QTextEdit>
#include "regression.h"

class RegressionWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RegressionWidget(QWidget *parent = nullptr);

    QString getResultsText() const;
    void clear();

signals:
    void regressionCompleted(const std::vector<Point>& data,
                             const RegressionResult& result);

private slots:
    void onAddDataPoint();
    void onRemoveDataPoint();
    void onClearData();
    void onLoadFromFile();
    void onFitRegression();
    void onSaveResults();
    void onGenerateSampleData();

private:
    // UI Components
    QTableWidget *dataTable;

    QPushButton *addPointButton;
    QPushButton *removePointButton;
    QPushButton *clearDataButton;
    QPushButton *loadFileButton;
    QPushButton *generateSampleButton;

    QSpinBox *degreeSpinBox;
    QPushButton *fitButton;

    QTextEdit *resultsTextEdit;

    RegressionResult lastResult;
    std::vector<Point> lastData;

    void setupUI();
    std::vector<Point> getDataFromTable();
    void displayResults(const RegressionResult& result);
};

#endif // REGRESSIONWIDGET_H
