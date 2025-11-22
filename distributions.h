#ifndef DISTRIBUTIONS_H
#define DISTRIBUTIONS_H

#include <vector>
#include <cmath>
#include <boost/math/distributions/normal.hpp>
#include <boost/math/distributions/students_t.hpp>
#include <boost/math/distributions/chi_squared.hpp>
#include <boost/math/distributions/fisher_f.hpp>
#include <boost/math/distributions/weibull.hpp>
#include <boost/math/distributions/non_central_chi_squared.hpp>
#include <boost/math/distributions/non_central_f.hpp>
#include <boost/math/distributions/non_central_t.hpp>
#include <string>

// Abstract base class for distributions
class Distribution {
public:
    virtual ~Distribution() = default;
    virtual double cdf(double x) const = 0;
    virtual double pdf(double x) const = 0;
    virtual double quantile(double p) const = 0;
    virtual std::string name() const = 0;
};

// Normal Distribution
class NormalDistribution : public Distribution {
private:
    double mu;    // mean
    double sigma; // standard deviation

public:
    NormalDistribution(double mean = 0.0, double stddev = 1.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Normal"; }

    void setParameters(double mean, double stddev);
    double getMean() const { return mu; }
    double getStdDev() const { return sigma; }
};

// Student's t Distribution
class TDistribution : public Distribution {
private:
    double nu; // degrees of freedom

public:
    explicit TDistribution(double df = 1.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Student's t"; }

    void setDegreesOfFreedom(double df);
    double getDegreesOfFreedom() const { return nu; }
};

// Chi-Squared Distribution
class ChiSquaredDistribution : public Distribution {
private:
    double k; // degrees of freedom

public:
    explicit ChiSquaredDistribution(double df = 1.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Chi-Squared"; }

    void setDegreesOfFreedom(double df);
    double getDegreesOfFreedom() const { return k; }
};

// F Distribution
class FDistribution : public Distribution {
private:
    double d1; // numerator degrees of freedom
    double d2; // denominator degrees of freedom

public:
    FDistribution(double df1 = 1.0, double df2 = 1.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "F"; }

    void setDegreesOfFreedom(double df1, double df2);
    double getDF1() const { return d1; }
    double getDF2() const { return d2; }
};

// Weibull Distribution
class WeibullDistribution : public Distribution {
private:
    double alpha; // shape parameter
    double beta;  // scale parameter

public:
    WeibullDistribution(double shape = 1.0, double scale = 1.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Weibull"; }

    void setParameters(double shape, double scale);
    double getShape() const { return alpha; }
    double getScale() const { return beta; }
};

// Non-Central Chi-Squared Distribution
class NonCentralChiSquaredDistribution : public Distribution {
private:
    double k;      // degrees of freedom
    double lambda; // non-centrality parameter

public:
    NonCentralChiSquaredDistribution(double df = 1.0, double nc = 0.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Non-Central Chi-Squared"; }

    void setParameters(double df, double nc);
};

// Non-Central F Distribution
class NonCentralFDistribution : public Distribution {
private:
    double d1;     // numerator df
    double d2;     // denominator df
    double lambda; // non-centrality parameter

public:
    NonCentralFDistribution(double df1 = 1.0, double df2 = 1.0, double nc = 0.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Non-Central F"; }

    void setParameters(double df1, double df2, double nc);
};

// Non-Central t Distribution
class NonCentralTDistribution : public Distribution {
private:
    double nu;     // degrees of freedom
    double delta;  // non-centrality parameter

public:
    NonCentralTDistribution(double df = 1.0, double nc = 0.0);

    double cdf(double x) const override;
    double pdf(double x) const override;
    double quantile(double p) const override;
    std::string name() const override { return "Non-Central t"; }

    void setParameters(double df, double nc);
};

#endif // DISTRIBUTIONS_H
