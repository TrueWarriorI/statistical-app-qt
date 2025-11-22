#include "neldermead.h"
#include <iostream>
#include <numeric>

NelderMead::NelderMead() : options() {}

NelderMead::NelderMead(const Options& opts) : options(opts) {}

void NelderMead::setOptions(const Options& opts) {
    options = opts;
}

NelderMead::Result NelderMead::minimize(
    ObjectiveFunction func,
    const std::vector<double>& initialGuess)
{
    // Initialize simplex
    std::vector<SimplexPoint> simplex = initializeSimplex(func, initialGuess);

    int iteration = 0;
    Result result;
    result.converged = false;

    while (iteration < options.maxIterations) {
        // Sort simplex: best to worst
        std::sort(simplex.begin(), simplex.end());

        // Check convergence
        if (checkConvergence(simplex)) {
            result.converged = true;
            result.message = "Converged successfully";
            break;
        }

        // Get best, worst, and second worst points
        SimplexPoint& best = simplex[0];
        SimplexPoint& worst = simplex.back();
        SimplexPoint& secondWorst = simplex[simplex.size() - 2];

        // Calculate centroid (excluding worst point)
        std::vector<double> centroid = calculateCentroid(simplex, simplex.size() - 1);

        // Reflection
        SimplexPoint reflected = reflect(func, centroid, worst, options.alpha);

        if (reflected.fx < secondWorst.fx && reflected.fx >= best.fx) {
            // Accept reflected point
            worst = reflected;
        }
        else if (reflected.fx < best.fx) {
            // Try expansion
            SimplexPoint expanded = expand(func, centroid, reflected, options.gamma);

            if (expanded.fx < reflected.fx) {
                worst = expanded;
            } else {
                worst = reflected;
            }
        }
        else {
            // Contraction
            SimplexPoint contracted = contract(func, centroid, worst, options.rho);

            if (contracted.fx < worst.fx) {
                worst = contracted;
            } else {
                // Shrink toward best point
                shrink(func, simplex, options.sigma);
            }
        }

        iteration++;

        if (options.verbose && iteration % 100 == 0) {
            std::cout << "Iteration " << iteration << ": f = " << simplex[0].fx << std::endl;
        }
    }

    // Sort to get best solution
    std::sort(simplex.begin(), simplex.end());

    result.parameters = simplex[0].x;
    result.value = simplex[0].fx;
    result.iterations = iteration;

    if (!result.converged) {
        result.message = "Maximum iterations reached";
    }

    return result;
}

NelderMead::Result NelderMead::minimize(
    ObjectiveFunction func,
    const std::vector<std::vector<double>>& initialSimplex)
{
    std::vector<SimplexPoint> simplex(initialSimplex.size());

    for (size_t i = 0; i < initialSimplex.size(); ++i) {
        simplex[i].x = initialSimplex[i];
        simplex[i].fx = func(initialSimplex[i]);
    }

    int iteration = 0;
    Result result;
    result.converged = false;

    while (iteration < options.maxIterations) {
        std::sort(simplex.begin(), simplex.end());

        if (checkConvergence(simplex)) {
            result.converged = true;
            result.message = "Converged successfully";
            break;
        }

        SimplexPoint& best = simplex[0];
        SimplexPoint& worst = simplex.back();
        SimplexPoint& secondWorst = simplex[simplex.size() - 2];

        std::vector<double> centroid = calculateCentroid(simplex, simplex.size() - 1);

        SimplexPoint reflected = reflect(func, centroid, worst, options.alpha);

        if (reflected.fx < secondWorst.fx && reflected.fx >= best.fx) {
            worst = reflected;
        }
        else if (reflected.fx < best.fx) {
            SimplexPoint expanded = expand(func, centroid, reflected, options.gamma);
            worst = (expanded.fx < reflected.fx) ? expanded : reflected;
        }
        else {
            SimplexPoint contracted = contract(func, centroid, worst, options.rho);

            if (contracted.fx < worst.fx) {
                worst = contracted;
            } else {
                shrink(func, simplex, options.sigma);
            }
        }

        iteration++;
    }

    std::sort(simplex.begin(), simplex.end());

    result.parameters = simplex[0].x;
    result.value = simplex[0].fx;
    result.iterations = iteration;

    if (!result.converged) {
        result.message = "Maximum iterations reached";
    }

    return result;
}

std::vector<NelderMead::SimplexPoint> NelderMead::initializeSimplex(
    ObjectiveFunction func,
    const std::vector<double>& x0)
{
    size_t n = x0.size();
    std::vector<SimplexPoint> simplex(n + 1);

    // First point is the initial guess
    simplex[0].x = x0;
    simplex[0].fx = func(x0);

    // Create n additional points by perturbing each dimension
    for (size_t i = 0; i < n; ++i) {
        std::vector<double> x = x0;
        double step = (x0[i] != 0.0) ? 0.05 * std::abs(x0[i]) : 0.00025;
        x[i] += step;

        simplex[i + 1].x = x;
        simplex[i + 1].fx = func(x);
    }

    return simplex;
}

std::vector<double> NelderMead::calculateCentroid(
    const std::vector<SimplexPoint>& simplex,
    size_t excludeIndex)
{
    size_t n = simplex[0].x.size();
    std::vector<double> centroid(n, 0.0);

    for (size_t i = 0; i < simplex.size(); ++i) {
        if (i != excludeIndex) {
            for (size_t j = 0; j < n; ++j) {
                centroid[j] += simplex[i].x[j];
            }
        }
    }

    double count = static_cast<double>(simplex.size() - 1);
    for (double& val : centroid) {
        val /= count;
    }

    return centroid;
}

bool NelderMead::checkConvergence(const std::vector<SimplexPoint>& simplex) {
    // Calculate mean function value
    double mean = 0.0;
    for (const auto& point : simplex) {
        mean += point.fx;
    }
    mean /= simplex.size();

    // Calculate standard deviation
    double variance = 0.0;
    for (const auto& point : simplex) {
        double diff = point.fx - mean;
        variance += diff * diff;
    }
    variance /= simplex.size();
    double stddev = std::sqrt(variance);

    return stddev < options.tolerance;
}

NelderMead::SimplexPoint NelderMead::reflect(
    ObjectiveFunction func,
    const std::vector<double>& centroid,
    const SimplexPoint& worst,
    double alpha)
{
    SimplexPoint reflected;
    reflected.x.resize(centroid.size());

    for (size_t i = 0; i < centroid.size(); ++i) {
        reflected.x[i] = centroid[i] + alpha * (centroid[i] - worst.x[i]);
    }

    reflected.fx = func(reflected.x);
    return reflected;
}

NelderMead::SimplexPoint NelderMead::expand(
    ObjectiveFunction func,
    const std::vector<double>& centroid,
    const SimplexPoint& reflected,
    double gamma)
{
    SimplexPoint expanded;
    expanded.x.resize(centroid.size());

    for (size_t i = 0; i < centroid.size(); ++i) {
        expanded.x[i] = centroid[i] + gamma * (reflected.x[i] - centroid[i]);
    }

    expanded.fx = func(expanded.x);
    return expanded;
}

NelderMead::SimplexPoint NelderMead::contract(
    ObjectiveFunction func,
    const std::vector<double>& centroid,
    const SimplexPoint& worst,
    double rho)
{
    SimplexPoint contracted;
    contracted.x.resize(centroid.size());

    for (size_t i = 0; i < centroid.size(); ++i) {
        contracted.x[i] = centroid[i] + rho * (worst.x[i] - centroid[i]);
    }

    contracted.fx = func(contracted.x);
    return contracted;
}

void NelderMead::shrink(
    ObjectiveFunction func,
    std::vector<SimplexPoint>& simplex,
    double sigma)
{
    SimplexPoint& best = simplex[0];

    for (size_t i = 1; i < simplex.size(); ++i) {
        for (size_t j = 0; j < simplex[i].x.size(); ++j) {
            simplex[i].x[j] = best.x[j] + sigma * (simplex[i].x[j] - best.x[j]);
        }
        simplex[i].fx = func(simplex[i].x);
    }
}
