#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTabWidget>

// Forward declarations
class DistributionWidget;
class EstimationWidget;
class RegressionWidget;
class ChartWidget;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAboutTriggered();
    void onExportResults();
    void onClearAll();

private:
    Ui::MainWindow *ui;

    QTabWidget *tabWidget;

    DistributionWidget *distributionWidget;
    EstimationWidget *estimationWidget;
    RegressionWidget *regressionWidget;
    ChartWidget *chartWidget;

    void setupUI();
    void setupMenuBar();
    void connectSignals();
};

#endif // MAINWINDOW_H
