#ifndef REGRESSION_H
#define REGRESSION_H

#include <vector>
#include <string>

// Point structure for regression
struct Point {
    double x;
    double y;

    Point(double xVal = 0.0, double yVal = 0.0) : x(xVal), y(yVal) {}
};

// Regression result
struct RegressionResult {
    std::vector<double> coefficients;  // a0, a1, a2, ..., an
    int degree;
    double rSquared;
    double adjustedRSquared;
    double residualStandardError;
    bool success;
    std::string message;

    // Prediction function
    double predict(double x) const;

    // Get equation as string
    std::string getEquation() const;
};

// Polynomial Regression using Least Squares
class PolynomialRegression {
public:
    PolynomialRegression();

    // Fit polynomial of given degree to data
    RegressionResult fit(const std::vector<Point>& data, int degree);

    // Fit with weights
    RegressionResult fitWeighted(
        const std::vector<Point>& data,
        const std::vector<double>& weights,
        int degree);

private:
    // Solve linear system Ax = b using Gaussian elimination
    std::vector<double> solveLinearSystem(
        std::vector<std::vector<double>> A,
        std::vector<double> b);

    // Calculate R-squared
    double calculateRSquared(
        const std::vector<Point>& data,
        const std::vector<double>& coefficients);

    // Calculate residuals
    std::vector<double> calculateResiduals(
        const std::vector<Point>& data,
        const std::vector<double>& coefficients);
};

#endif // REGRESSION_H
