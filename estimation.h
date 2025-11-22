#ifndef ESTIMATION_H
#define ESTIMATION_H

#include <vector>
#include <string>
#include "neldermead.h"

// Data point structure for estimation
struct DataPoint {
    double value;
    bool censored;  // true if right-censored

    DataPoint(double v = 0.0, bool c = false) : value(v), censored(c) {}
};

// Estimation result structure
struct EstimationResult {
    std::vector<double> parameters;
    std::vector<std::string> parameterNames;
    double logLikelihood;
    int iterations;
    bool converged;
    std::string message;

    // Confidence intervals (if calculated)
    std::vector<std::pair<double, double>> confidenceIntervals;
};

// Abstract base class for parameter estimators
class ParameterEstimator {
public:
    virtual ~ParameterEstimator() = default;
    virtual EstimationResult estimate(const std::vector<DataPoint>& data) = 0;
    virtual std::string getDistributionName() const = 0;
};

// Normal Distribution Estimator (Maximum Likelihood)
class NormalEstimator : public ParameterEstimator {
public:
    NormalEstimator();

    EstimationResult estimate(const std::vector<DataPoint>& data) override;
    std::string getDistributionName() const override { return "Normal"; }

    // Set initial parameter guesses
    void setInitialGuess(double mean, double stddev);

private:
    double initialMean;
    double initialStdDev;
    bool useInitialGuess;

    // Log-likelihood function for normal distribution
    double logLikelihood(const std::vector<DataPoint>& data, double mu, double sigma) const;

    // Simple estimates for uncensored data
    std::pair<double, double> simpleEstimate(const std::vector<double>& values) const;
};

// Weibull Distribution Estimator (Maximum Likelihood with Nelder-Mead)
class WeibullEstimator : public ParameterEstimator {
public:
    WeibullEstimator();

    EstimationResult estimate(const std::vector<DataPoint>& data) override;
    std::string getDistributionName() const override { return "Weibull"; }

    // Set initial parameter guesses
    void setInitialGuess(double shape, double scale);

    // Set optimization options
    void setOptimizationOptions(const NelderMead::Options& opts);

private:
    double initialShape;
    double initialScale;
    bool useInitialGuess;
    NelderMead optimizer;

    // Negative log-likelihood for minimization
    double negativeLogLikelihood(
        const std::vector<DataPoint>& data,
        const std::vector<double>& params) const;

    // Heuristic initial guess based on data
    std::pair<double, double> heuristicGuess(const std::vector<DataPoint>& data) const;
};

// t-Distribution Estimator
class TDistributionEstimator : public ParameterEstimator {
public:
    TDistributionEstimator();

    EstimationResult estimate(const std::vector<DataPoint>& data) override;
    std::string getDistributionName() const override { return "Student's t"; }

    void setInitialGuess(double df, double location, double scale);
    void setOptimizationOptions(const NelderMead::Options& opts);

private:
    std::vector<double> initialParams; // df, location, scale
    bool useInitialGuess;
    NelderMead optimizer;

    double negativeLogLikelihood(
        const std::vector<DataPoint>& data,
        const std::vector<double>& params) const;
};

#endif // ESTIMATION_H
