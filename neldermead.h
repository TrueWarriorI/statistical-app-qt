#ifndef NELDERMEAD_H
#define NELDERMEAD_H

#include <vector>
#include <functional>
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

// Nelder-Mead Simplex Optimization Algorithm
class NelderMead {
public:
    // Objective function type: takes vector of parameters, returns function value
    using ObjectiveFunction = std::function<double(const std::vector<double>&)>;

    struct Result {
        std::vector<double> parameters;
        double value;
        int iterations;
        bool converged;
        std::string message;
    };

    struct Options {
        double tolerance = 1e-8;      // Convergence tolerance
        int maxIterations = 10000;    // Maximum iterations
        double alpha = 1.0;           // Reflection coefficient
        double gamma = 2.0;           // Expansion coefficient
        double rho = 0.5;             // Contraction coefficient
        double sigma = 0.5;           // Shrink coefficient
        bool verbose = false;         // Print progress
    };

    NelderMead();
    explicit NelderMead(const Options& opts);

    // Minimize the objective function starting from initial guess
    Result minimize(ObjectiveFunction func, const std::vector<double>& initialGuess);

    // Minimize with custom simplex initialization
    Result minimize(ObjectiveFunction func, const std::vector<std::vector<double>>& initialSimplex);

    void setOptions(const Options& opts);
    Options getOptions() const { return options; }

private:
    Options options;

    struct SimplexPoint {
        std::vector<double> x;
        double fx;

        bool operator<(const SimplexPoint& other) const {
            return fx < other.fx;
        }
    };

    // Initialize simplex from a single point
    std::vector<SimplexPoint> initializeSimplex(
        ObjectiveFunction func,
        const std::vector<double>& x0);

    // Calculate centroid of all points except the worst
    std::vector<double> calculateCentroid(
        const std::vector<SimplexPoint>& simplex,
        size_t excludeIndex);

    // Check convergence based on function value variance
    bool checkConvergence(const std::vector<SimplexPoint>& simplex);

    // Simplex transformations
    SimplexPoint reflect(
        ObjectiveFunction func,
        const std::vector<double>& centroid,
        const SimplexPoint& worst,
        double alpha);

    SimplexPoint expand(
        ObjectiveFunction func,
        const std::vector<double>& centroid,
        const SimplexPoint& reflected,
        double gamma);

    SimplexPoint contract(
        ObjectiveFunction func,
        const std::vector<double>& centroid,
        const SimplexPoint& worst,
        double rho);

    void shrink(
        ObjectiveFunction func,
        std::vector<SimplexPoint>& simplex,
        double sigma);
};

#endif // NELDERMEAD_H
