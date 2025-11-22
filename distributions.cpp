#include "distributions.h"
#include <stdexcept>

using namespace boost::math;

// ==================== Normal Distribution ====================
NormalDistribution::NormalDistribution(double mean, double stddev)
    : mu(mean), sigma(stddev)
{
    if (sigma <= 0) {
        throw std::invalid_argument("Standard deviation must be positive");
    }
}

double NormalDistribution::cdf(double x) const {
    normal_distribution<> dist(mu, sigma);
    return boost::math::cdf(dist, x);
}

double NormalDistribution::pdf(double x) const {
    normal_distribution<> dist(mu, sigma);
    return boost::math::pdf(dist, x);
}

double NormalDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    normal_distribution<> dist(mu, sigma);
    return boost::math::quantile(dist, p);
}

void NormalDistribution::setParameters(double mean, double stddev) {
    if (stddev <= 0) {
        throw std::invalid_argument("Standard deviation must be positive");
    }
    mu = mean;
    sigma = stddev;
}

// ==================== Student's t Distribution ====================
TDistribution::TDistribution(double df) : nu(df) {
    if (nu <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
}

double TDistribution::cdf(double x) const {
    students_t_distribution<> dist(nu);
    return boost::math::cdf(dist, x);
}

double TDistribution::pdf(double x) const {
    students_t_distribution<> dist(nu);
    return boost::math::pdf(dist, x);
}

double TDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    students_t_distribution<> dist(nu);
    return boost::math::quantile(dist, p);
}

void TDistribution::setDegreesOfFreedom(double df) {
    if (df <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    nu = df;
}

// ==================== Chi-Squared Distribution ====================
ChiSquaredDistribution::ChiSquaredDistribution(double df) : k(df) {
    if (k <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
}

double ChiSquaredDistribution::cdf(double x) const {
    if (x < 0) return 0.0;
    chi_squared_distribution<> dist(k);
    return boost::math::cdf(dist, x);
}

double ChiSquaredDistribution::pdf(double x) const {
    if (x < 0) return 0.0;
    chi_squared_distribution<> dist(k);
    return boost::math::pdf(dist, x);
}

double ChiSquaredDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    chi_squared_distribution<> dist(k);
    return boost::math::quantile(dist, p);
}

void ChiSquaredDistribution::setDegreesOfFreedom(double df) {
    if (df <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    k = df;
}

// ==================== F Distribution ====================
FDistribution::FDistribution(double df1, double df2) : d1(df1), d2(df2) {
    if (d1 <= 0 || d2 <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
}

double FDistribution::cdf(double x) const {
    if (x < 0) return 0.0;
    fisher_f_distribution<> dist(d1, d2);
    return boost::math::cdf(dist, x);
}

double FDistribution::pdf(double x) const {
    if (x < 0) return 0.0;
    fisher_f_distribution<> dist(d1, d2);
    return boost::math::pdf(dist, x);
}

double FDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    fisher_f_distribution<> dist(d1, d2);
    return boost::math::quantile(dist, p);
}

void FDistribution::setDegreesOfFreedom(double df1, double df2) {
    if (df1 <= 0 || df2 <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    d1 = df1;
    d2 = df2;
}

// ==================== Weibull Distribution ====================
WeibullDistribution::WeibullDistribution(double shape, double scale)
    : alpha(shape), beta(scale)
{
    if (alpha <= 0 || beta <= 0) {
        throw std::invalid_argument("Shape and scale must be positive");
    }
}

double WeibullDistribution::cdf(double x) const {
    if (x < 0) return 0.0;
    weibull_distribution<> dist(alpha, beta);
    return boost::math::cdf(dist, x);
}

double WeibullDistribution::pdf(double x) const {
    if (x < 0) return 0.0;
    weibull_distribution<> dist(alpha, beta);
    return boost::math::pdf(dist, x);
}

double WeibullDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    weibull_distribution<> dist(alpha, beta);
    return boost::math::quantile(dist, p);
}

void WeibullDistribution::setParameters(double shape, double scale) {
    if (shape <= 0 || scale <= 0) {
        throw std::invalid_argument("Shape and scale must be positive");
    }
    alpha = shape;
    beta = scale;
}

// ==================== Non-Central Chi-Squared ====================
NonCentralChiSquaredDistribution::NonCentralChiSquaredDistribution(double df, double nc)
    : k(df), lambda(nc)
{
    if (k <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    if (lambda < 0) {
        throw std::invalid_argument("Non-centrality parameter must be non-negative");
    }
}

double NonCentralChiSquaredDistribution::cdf(double x) const {
    if (x < 0) return 0.0;
    non_central_chi_squared_distribution<> dist(k, lambda);
    return boost::math::cdf(dist, x);
}

double NonCentralChiSquaredDistribution::pdf(double x) const {
    if (x < 0) return 0.0;
    non_central_chi_squared_distribution<> dist(k, lambda);
    return boost::math::pdf(dist, x);
}

double NonCentralChiSquaredDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    non_central_chi_squared_distribution<> dist(k, lambda);
    return boost::math::quantile(dist, p);
}

void NonCentralChiSquaredDistribution::setParameters(double df, double nc) {
    if (df <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    if (nc < 0) {
        throw std::invalid_argument("Non-centrality parameter must be non-negative");
    }
    k = df;
    lambda = nc;
}

// ==================== Non-Central F ====================
NonCentralFDistribution::NonCentralFDistribution(double df1, double df2, double nc)
    : d1(df1), d2(df2), lambda(nc)
{
    if (d1 <= 0 || d2 <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    if (lambda < 0) {
        throw std::invalid_argument("Non-centrality parameter must be non-negative");
    }
}

double NonCentralFDistribution::cdf(double x) const {
    if (x < 0) return 0.0;
    non_central_f_distribution<> dist(d1, d2, lambda);
    return boost::math::cdf(dist, x);
}

double NonCentralFDistribution::pdf(double x) const {
    if (x < 0) return 0.0;
    non_central_f_distribution<> dist(d1, d2, lambda);
    return boost::math::pdf(dist, x);
}

double NonCentralFDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    non_central_f_distribution<> dist(d1, d2, lambda);
    return boost::math::quantile(dist, p);
}

void NonCentralFDistribution::setParameters(double df1, double df2, double nc) {
    if (df1 <= 0 || df2 <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    if (nc < 0) {
        throw std::invalid_argument("Non-centrality parameter must be non-negative");
    }
    d1 = df1;
    d2 = df2;
    lambda = nc;
}

// ==================== Non-Central t ====================
NonCentralTDistribution::NonCentralTDistribution(double df, double nc)
    : nu(df), delta(nc)
{
    if (nu <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
}

double NonCentralTDistribution::cdf(double x) const {
    non_central_t_distribution<> dist(nu, delta);
    return boost::math::cdf(dist, x);
}

double NonCentralTDistribution::pdf(double x) const {
    non_central_t_distribution<> dist(nu, delta);
    return boost::math::pdf(dist, x);
}

double NonCentralTDistribution::quantile(double p) const {
    if (p < 0.0 || p > 1.0) {
        throw std::invalid_argument("Probability must be between 0 and 1");
    }
    non_central_t_distribution<> dist(nu, delta);
    return boost::math::quantile(dist, p);
}

void NonCentralTDistribution::setParameters(double df, double nc) {
    if (df <= 0) {
        throw std::invalid_argument("Degrees of freedom must be positive");
    }
    nu = df;
    delta = nc;
}
