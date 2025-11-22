#include "regression.h"
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <numeric>

double RegressionResult::predict(double x) const {
    if (coefficients.empty()) return 0.0;

    double result = 0.0;
    double xPower = 1.0;

    for (double coef : coefficients) {
        result += coef * xPower;
        xPower *= x;
    }

    return result;
}

std::string RegressionResult::getEquation() const {
    if (coefficients.empty()) return "No equation";

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6);
    oss << "y = ";

    for (size_t i = 0; i < coefficients.size(); ++i) {
        double coef = coefficients[i];

        if (i > 0 && coef >= 0) {
            oss << " + ";
        } else if (i > 0) {
            oss << " - ";
            coef = -coef;
        }

        if (i == 0) {
            oss << coef;
        } else if (i == 1) {
            if (coef != 1.0) {
                oss << coef << "·x";
            } else {
                oss << "x";
            }
        } else {
            if (coef != 1.0) {
                oss << coef << "·x^" << i;
            } else {
                oss << "x^" << i;
            }
        }
    }

    return oss.str();
}

PolynomialRegression::PolynomialRegression() {}

RegressionResult PolynomialRegression::fit(
    const std::vector<Point>& data,
    int degree)
{
    RegressionResult result;
    result.degree = degree;
    result.success = false;

    if (data.size() < static_cast<size_t>(degree + 1)) {
        result.message = "Not enough data points for the specified degree";
        return result;
    }

    if (degree < 0) {
        result.message = "Degree must be non-negative";
        return result;
    }

    int n = data.size();
    int m = degree + 1; // number of coefficients

    // Build normal equations: A^T * A * x = A^T * b
    // where A is the Vandermonde matrix

    std::vector<std::vector<double>> ATA(m, std::vector<double>(m, 0.0));
    std::vector<double> ATb(m, 0.0);

    // Calculate sums for normal equations
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < m; ++j) {
            double sum = 0.0;
            for (const auto& point : data) {
                sum += std::pow(point.x, i + j);
            }
            ATA[i][j] = sum;
        }

        double sum = 0.0;
        for (const auto& point : data) {
            sum += point.y * std::pow(point.x, i);
        }
        ATb[i] = sum;
    }

    // Solve the system
    result.coefficients = solveLinearSystem(ATA, ATb);

    if (result.coefficients.empty()) {
        result.message = "Failed to solve linear system (singular matrix)";
        return result;
    }

    // Calculate R-squared
    result.rSquared = calculateRSquared(data, result.coefficients);

    // Calculate adjusted R-squared
    result.adjustedRSquared = 1.0 - (1.0 - result.rSquared) * (n - 1) / (n - m);

    // Calculate residual standard error
    std::vector<double> residuals = calculateResiduals(data, result.coefficients);
    double sumSquaredResiduals = 0.0;
    for (double r : residuals) {
        sumSquaredResiduals += r * r;
    }
    result.residualStandardError = std::sqrt(sumSquaredResiduals / (n - m));

    result.success = true;
    result.message = "Regression completed successfully";

    return result;
}

RegressionResult PolynomialRegression::fitWeighted(
    const std::vector<Point>& data,
    const std::vector<double>& weights,
    int degree)
{
    RegressionResult result;
    result.degree = degree;
    result.success = false;

    if (data.size() != weights.size()) {
        result.message = "Data and weights size mismatch";
        return result;
    }

    if (data.size() < static_cast<size_t>(degree + 1)) {
        result.message = "Not enough data points for the specified degree";
        return result;
    }

    int n = data.size();
    int m = degree + 1;

    std::vector<std::vector<double>> ATA(m, std::vector<double>(m, 0.0));
    std::vector<double> ATb(m, 0.0);

    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < m; ++j) {
            double sum = 0.0;
            for (size_t k = 0; k < data.size(); ++k) {
                sum += weights[k] * std::pow(data[k].x, i + j);
            }
            ATA[i][j] = sum;
        }

        double sum = 0.0;
        for (size_t k = 0; k < data.size(); ++k) {
            sum += weights[k] * data[k].y * std::pow(data[k].x, i);
        }
        ATb[i] = sum;
    }

    result.coefficients = solveLinearSystem(ATA, ATb);

    if (result.coefficients.empty()) {
        result.message = "Failed to solve linear system";
        return result;
    }

    result.rSquared = calculateRSquared(data, result.coefficients);
    result.adjustedRSquared = 1.0 - (1.0 - result.rSquared) * (n - 1) / (n - m);

    std::vector<double> residuals = calculateResiduals(data, result.coefficients);
    double sumSquaredResiduals = 0.0;
    for (double r : residuals) {
        sumSquaredResiduals += r * r;
    }
    result.residualStandardError = std::sqrt(sumSquaredResiduals / (n - m));

    result.success = true;
    result.message = "Weighted regression completed successfully";

    return result;
}

std::vector<double> PolynomialRegression::solveLinearSystem(
    std::vector<std::vector<double>> A,
    std::vector<double> b)
{
    int n = b.size();

    // Gaussian elimination with partial pivoting
    for (int k = 0; k < n; ++k) {
        // Find pivot
        int maxRow = k;
        double maxVal = std::abs(A[k][k]);

        for (int i = k + 1; i < n; ++i) {
            if (std::abs(A[i][k]) > maxVal) {
                maxVal = std::abs(A[i][k]);
                maxRow = i;
            }
        }
        // Check for singular matrix
        if (maxVal < 1e-10) {
            return {}; // Singular matrix
        }

        // Swap rows
        if (maxRow != k) {
            std::swap(A[k], A[maxRow]);
            std::swap(b[k], b[maxRow]);
        }

        // Eliminate column
        for (int i = k + 1; i < n; ++i) {
            double factor = A[i][k] / A[k][k];
            b[i] -= factor * b[k];

            for (int j = k; j < n; ++j) {
                A[i][j] -= factor * A[k][j];
            }
        }
    }

    // Back substitution
    std::vector<double> x(n);
    for (int i = n - 1; i >= 0; --i) {
        double sum = b[i];
        for (int j = i + 1; j < n; ++j) {
            sum -= A[i][j] * x[j];
        }
        x[i] = sum / A[i][i];
    }

    return x;
}

double PolynomialRegression::calculateRSquared(
    const std::vector<Point>& data,
    const std::vector<double>& coefficients)
{
    if (data.empty()) return 0.0;

    // Calculate mean of y values
    double yMean = 0.0;
    for (const auto& point : data) {
        yMean += point.y;
    }
    yMean /= data.size();

    // Calculate total sum of squares and residual sum of squares
    double ssTot = 0.0;
    double ssRes = 0.0;

    for (const auto& point : data) {
        // Predicted value
        double yPred = 0.0;
        double xPower = 1.0;
        for (double coef : coefficients) {
            yPred += coef * xPower;
            xPower *= point.x;
        }

        ssTot += (point.y - yMean) * (point.y - yMean);
        ssRes += (point.y - yPred) * (point.y - yPred);
    }

    if (ssTot == 0.0) return 1.0;

    return 1.0 - (ssRes / ssTot);
}

std::vector<double> PolynomialRegression::calculateResiduals(
    const std::vector<Point>& data,
    const std::vector<double>& coefficients)
{
    std::vector<double> residuals;
    residuals.reserve(data.size());

    for (const auto& point : data) {
        double yPred = 0.0;
        double xPower = 1.0;
        for (double coef : coefficients) {
            yPred += coef * xPower;
            xPower *= point.x;
        }

        residuals.push_back(point.y - yPred);
    }

    return residuals;
}
