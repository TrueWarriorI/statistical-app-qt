#include "estimation.h"
#include "distributions.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <stdexcept>

// ==================== Normal Estimator ====================
NormalEstimator::NormalEstimator()
    : initialMean(0.0), initialStdDev(1.0), useInitialGuess(false)
{
}

void NormalEstimator::setInitialGuess(double mean, double stddev) {
    initialMean = mean;
    initialStdDev = stddev;
    useInitialGuess = true;
}

EstimationResult NormalEstimator::estimate(const std::vector<DataPoint>& data) {
    EstimationResult result;
    result.parameterNames = {"Mean (μ)", "Std Dev (σ)"};

    if (data.empty()) {
        result.converged = false;
        result.message = "No data provided";
        return result;
    }

    // Check if all data is uncensored
    bool allUncensored = std::all_of(data.begin(), data.end(),
                                     [](const DataPoint& dp) { return !dp.censored; });

    if (allUncensored) {
        // Use simple closed-form estimators
        std::vector<double> values;
        values.reserve(data.size());
        for (const auto& dp : data) {
            values.push_back(dp.value);
        }

        auto [mean, stddev] = simpleEstimate(values);

        result.parameters = {mean, stddev};
        result.logLikelihood = logLikelihood(data, mean, stddev);
        result.converged = true;
        result.message = "MLE estimation successful (closed form)";
        result.iterations = 0;
    }
    else {
        // Use numerical optimization for censored data
        NelderMead optimizer;
        NelderMead::Options opts;
        opts.tolerance = 1e-8;
        opts.maxIterations = 5000;
        optimizer.setOptions(opts);

        // Initial guess
        std::vector<double> uncensoredValues;
        for (const auto& dp : data) {
            if (!dp.censored) {
                uncensoredValues.push_back(dp.value);
            }
        }

        double mu0, sigma0;
        if (!uncensoredValues.empty()) {
            auto [m, s] = simpleEstimate(uncensoredValues);
            mu0 = m;
            sigma0 = s;
        } else {
            mu0 = initialMean;
            sigma0 = initialStdDev;
        }

        // Objective function: negative log-likelihood
        auto objective = [this, &data](const std::vector<double>& params) {
            if (params[1] <= 0) return 1e10; // Invalid sigma
            return -logLikelihood(data, params[0], params[1]);
        };

        auto optimResult = optimizer.minimize(objective, {mu0, sigma0});

        result.parameters = optimResult.parameters;
        result.logLikelihood = -optimResult.value;
        result.converged = optimResult.converged;
        result.message = optimResult.message;
        result.iterations = optimResult.iterations;
    }

    return result;
}

double NormalEstimator::logLikelihood(
    const std::vector<DataPoint>& data,
    double mu,
    double sigma) const
{
    if (sigma <= 0) return -std::numeric_limits<double>::infinity();

    NormalDistribution dist(mu, sigma);
    double logLik = 0.0;

    for (const auto& dp : data) {
        if (!dp.censored) {
            // Uncensored: log(f(x))
            double pdf_val = dist.pdf(dp.value);
            if (pdf_val <= 0) return -std::numeric_limits<double>::infinity();
            logLik += std::log(pdf_val);
        } else {
            // Right-censored: log(1 - F(x)) = log(S(x))
            double cdf_val = dist.cdf(dp.value);
            double survival = 1.0 - cdf_val;
            if (survival <= 0) return -std::numeric_limits<double>::infinity();
            logLik += std::log(survival);
        }
    }

    return logLik;
}

std::pair<double, double> NormalEstimator::simpleEstimate(
    const std::vector<double>& values) const
{
    if (values.empty()) {
        return {0.0, 1.0};
    }

    // Calculate mean
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();

    // Calculate standard deviation
    double variance = 0.0;
    for (double val : values) {
        double diff = val - mean;
        variance += diff * diff;
    }
    variance /= values.size();
    double stddev = std::sqrt(variance);

    if (stddev == 0.0) {
        stddev = 1e-6; // Avoid zero
    }

    return {mean, stddev};
}

// ==================== Weibull Estimator ====================
WeibullEstimator::WeibullEstimator()
    : initialShape(1.0), initialScale(1.0), useInitialGuess(false)
{
    NelderMead::Options opts;
    opts.tolerance = 1e-8;
    opts.maxIterations = 5000;
    optimizer.setOptions(opts);
}

void WeibullEstimator::setInitialGuess(double shape, double scale) {
    initialShape = shape;
    initialScale = scale;
    useInitialGuess = true;
}

void WeibullEstimator::setOptimizationOptions(const NelderMead::Options& opts) {
    optimizer.setOptions(opts);
}

EstimationResult WeibullEstimator::estimate(const std::vector<DataPoint>& data) {
    EstimationResult result;
    result.parameterNames = {"Shape (α)", "Scale (β)"};

    if (data.empty()) {
        result.converged = false;
        result.message = "No data provided";
        return result;
    }

    // Get initial guess
    auto [shape0, scale0] = useInitialGuess
                                ? std::make_pair(initialShape, initialScale)
                                : heuristicGuess(data);

    // Objective function
    auto objective = [this, &data](const std::vector<double>& params) {
        return negativeLogLikelihood(data, params);
    };

    // Optimize
    auto optimResult = optimizer.minimize(objective, {shape0, scale0});

    result.parameters = optimResult.parameters;
    result.logLikelihood = -optimResult.value;
    result.converged = optimResult.converged;
    result.message = optimResult.message;
    result.iterations = optimResult.iterations;

    return result;
}

double WeibullEstimator::negativeLogLikelihood(
    const std::vector<DataPoint>& data,
    const std::vector<double>& params) const
{
    if (params.size() != 2) return 1e10;

    double alpha = params[0]; // shape
    double beta = params[1];  // scale

    // Check validity
    if (alpha <= 0 || beta <= 0) return 1e10;

    try {
        WeibullDistribution dist(alpha, beta);
        double logLik = 0.0;

        for (const auto& dp : data) {
            if (dp.value < 0) continue;

            if (!dp.censored) {
                // Uncensored
                double pdf_val = dist.pdf(dp.value);
                if (pdf_val <= 0) return 1e10;
                logLik += std::log(pdf_val);
            } else {
                // Right-censored
                double cdf_val = dist.cdf(dp.value);
                double survival = 1.0 - cdf_val;
                if (survival <= 0) return 1e10;
                logLik += std::log(survival);
            }
        }

        return -logLik; // Return negative for minimization
    }
    catch (...) {
        return 1e10;
    }
}

std::pair<double, double> WeibullEstimator::heuristicGuess(
    const std::vector<DataPoint>& data) const
{
    // Collect uncensored values
    std::vector<double> values;
    for (const auto& dp : data) {
        if (!dp.censored && dp.value > 0) {
            values.push_back(dp.value);
        }
    }

    if (values.empty()) {
        // Use all values if no uncensored
        for (const auto& dp : data) {
            if (dp.value > 0) {
                values.push_back(dp.value);
            }
        }
    }

    if (values.empty()) {
        return {1.0, 1.0};
    }

    // Simple moment-based estimation
    double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();

    double variance = 0.0;
    for (double val : values) {
        double diff = val - mean;
        variance += diff * diff;
    }
    variance /= values.size();

    // Rough approximation
    double cv = std::sqrt(variance) / mean; // coefficient of variation

    // For Weibull: CV ≈ sqrt(Gamma(1+2/k)/Gamma(1+1/k)^2 - 1)
    // Simplified heuristic
    double shape = (cv < 0.5) ? 2.0 : 1.0;
    double scale = mean / std::tgamma(1.0 + 1.0/shape);

    return {shape, scale};
}

// ==================== t-Distribution Estimator ====================
TDistributionEstimator::TDistributionEstimator()
    : useInitialGuess(false)
{
    NelderMead::Options opts;
    opts.tolerance = 1e-8;
    opts.maxIterations = 5000;
    optimizer.setOptions(opts);
}

void TDistributionEstimator::setInitialGuess(double df, double location, double scale) {
    initialParams = {df, location, scale};
    useInitialGuess = true;
}

void TDistributionEstimator::setOptimizationOptions(const NelderMead::Options& opts) {
    optimizer.setOptions(opts);
}

EstimationResult TDistributionEstimator::estimate(const std::vector<DataPoint>& data) {
    EstimationResult result;
    result.parameterNames = {"Degrees of Freedom (ν)", "Location (μ)", "Scale (σ)"};

    if (data.empty()) {
        result.converged = false;
        result.message = "No data provided";
        return result;
    }

    // Initial guess
    std::vector<double> initial;
    if (useInitialGuess) {
        initial = initialParams;
    } else {
        // Heuristic: use sample statistics
        std::vector<double> values;
        for (const auto& dp : data) {
            if (!dp.censored) {
                values.push_back(dp.value);
            }
        }

        double mean = std::accumulate(values.begin(), values.end(), 0.0) / values.size();
        double variance = 0.0;
        for (double val : values) {
            variance += (val - mean) * (val - mean);
        }
        variance /= values.size();

        initial = {5.0, mean, std::sqrt(variance)};
    }

    // Objective function
    auto objective = [this, &data](const std::vector<double>& params) {
        return negativeLogLikelihood(data, params);
    };

    auto optimResult = optimizer.minimize(objective, initial);

    result.parameters = optimResult.parameters;
    result.logLikelihood = -optimResult.value;
    result.converged = optimResult.converged;
    result.message = optimResult.message;
    result.iterations = optimResult.iterations;

    return result;
}

double TDistributionEstimator::negativeLogLikelihood(
    const std::vector<DataPoint>& data,
    const std::vector<double>& params) const
{
    if (params.size() != 3) return 1e10;

    double nu = params[0];       // degrees of freedom
    double mu = params[1];       // location
    double sigma = params[2];    // scale

    if (nu <= 0 || sigma <= 0) return 1e10;

    try {
        double logLik = 0.0;

        for (const auto& dp : data) {
            if (!dp.censored) {
                // Standardized value
                double z = (dp.value - mu) / sigma;

                // t-distribution PDF: Gamma((nu+1)/2) / (sqrt(nu*pi) * Gamma(nu/2)) * (1 + z^2/nu)^(-(nu+1)/2)
                double logPdf = std::lgamma((nu + 1.0) / 2.0)
                                - std::lgamma(nu / 2.0)
                                - 0.5 * std::log(nu * M_PI)
                                - std::log(sigma)
                                - ((nu + 1.0) / 2.0) * std::log(1.0 + z * z / nu);

                logLik += logPdf;
            } else {
                // For censored data (approximation using CDF)
                TDistribution dist(nu);
                double z = (dp.value - mu) / sigma;
                double cdf_val = dist.cdf(z);
                double survival = 1.0 - cdf_val;
                if (survival <= 0) return 1e10;
                logLik += std::log(survival);
            }
        }

        return -logLik;
    }
    catch (...) {
        return 1e10;
    }
}
