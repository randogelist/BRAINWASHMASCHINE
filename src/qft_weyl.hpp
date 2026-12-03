#pragma once
#include "qft_types.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace qft {

// Original Weyl468 v0.7.0: one canonical oscillator, materialized shells 0..31.
// The finite ladder obeys [a,a^dagger]=I-Levels*|31><31|, not the infinite CCR.
constexpr int WeylViewCount = 14;
inline const char* weylViewName(int view) {
    static const char* const names[WeylViewCount] = {
        "Coherent coordinate <a>", "Return amplitude", "Return probability",
        "Mean shell <N>", "Selected shell", "H0 orbit defect",
        "Gaussianity / uncertainty defect", "Quartic coherence <a^4>",
        "Sextic coherence <a^6>", "4/6 beat coherence", "Octic coherence <a^8>",
        "4/6/8 phase relation", "4/4/8 phase relation", "Parity sectors"
    };
    return view >= 0 && view < WeylViewCount ? names[view] : "Unknown Weyl view";
}

inline Vector encode(C z) {
    if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
        throw std::invalid_argument("Nonfinite coherent label");
    Vector a{};
    const double radius = std::hypot(z.real(), z.imag());
    if (radius == 0) { a[0] = C(1, 0); return a; }
    if (!std::isfinite(radius))
        throw std::invalid_argument("Coherent label magnitude exceeds double range");
    // Log-scaled polynomial coefficients avoid overflow before normalization.
    std::array<double, Levels> logs{};
    double largest = 0;
    for (int k = 1; k < Levels; ++k) {
        logs[k] = logs[k - 1] + std::log(radius) - .5 * std::log(double(k));
        largest = std::max(largest, logs[k]);
    }
    C phase(1, 0), unit = z / radius;
    double squaredNorm = 0;
    for (int k = 0; k < Levels; ++k) {
        a[k] = phase * std::exp(logs[k] - largest);
        squaredNorm += std::norm(a[k]);
        phase *= unit;
    }
    const double inverseNorm = 1 / std::sqrt(squaredNorm);
    for (C& v : a) v *= inverseNorm;
    return a;
}

inline Vector apply(const Matrix& matrix, const Vector& state) {
    Vector result{};
    for (int row = 0; row < Levels; ++row)
        for (int col = 0; col < Levels; ++col)
            result[row] += matrix[row * Levels + col] * state[col];
    return result;
}

namespace weyl_detail {
inline void diagonal(Matrix& matrix, double h, double chi) {
    for (int k = 0; k < Levels; ++k) {
        const double phase = -h * (k + .5 + .5 * chi * k * (k - 1));
        if (!std::isfinite(phase)) throw std::range_error("Weyl diagonal phase overflow");
        const C multiplier = std::polar(1.0, phase);
        for (int col = 0; col < Levels; ++col)
            matrix[k * Levels + col] *= multiplier;
    }
}

inline void bonds(Matrix& matrix, int degree, int set, double h, double cosine, double sine) {
    if (h == 0 || (cosine == 0 && sine == 0)) return;
    for (int k = 0; k + degree < Levels; ++k) {
        if ((k / degree) % 2 != set) continue;
        double binomial = 1;
        for (int j = 1; j <= degree; ++j) binomial *= double(k + j) / double(j);
        const C coupling = .5 * std::sqrt(binomial) * C(cosine, sine);
        const double magnitude = std::abs(coupling);
        if (magnitude == 0) continue;
        const double theta = h * magnitude;
        if (!std::isfinite(theta)) throw std::range_error("Weyl bond phase overflow");
        const C direction = coupling / magnitude;
        const double co = std::cos(theta), si = std::sin(theta);
        const C upper = C(0, -si) * direction;
        const C lower = C(0, -si) * std::conj(direction);
        for (int col = 0; col < Levels; ++col) {
            const C low = matrix[k * Levels + col];
            const C high = matrix[(k + degree) * Levels + col];
            matrix[k * Levels + col] = co * low + upper * high;
            matrix[(k + degree) * Levels + col] = co * high + lower * low;
        }
    }
}

inline void sector(Matrix& matrix, int degree, double h, double cosine, double sine) {
    // Checkerboard along every residue chain; each bond substep is unitary.
    bonds(matrix, degree, 0, h * .5, cosine, sine);
    bonds(matrix, degree, 1, h, cosine, sine);
    bonds(matrix, degree, 0, h * .5, cosine, sine);
}

inline const std::array<std::array<double, Levels>, 9>& momentWeights() {
    static const auto weights = [] {
        std::array<std::array<double, Levels>, 9> result{};
        for (int degree = 1; degree <= 8; ++degree)
            for (int k = 0; k + degree < Levels; ++k) {
                double product = 1;
                for (int j = 1; j <= degree; ++j) product *= k + j;
                result[degree][k] = std::sqrt(product);
            }
        return result;
    }();
    return weights;
}

inline C moment(const Vector& normalized, int degree) {
    C result{};
    const auto& weights = momentWeights()[degree];
    for (int k = 0; k + degree < Levels; ++k)
        result += weights[k] * std::conj(normalized[k]) * normalized[k + degree];
    return result;
}
} // namespace weyl_detail

struct WeylEvolution {
    Matrix U{};
    double time = 0;
    std::uint64_t steps = 0;

    WeylEvolution() { reset(); }
    void reset() {
        U.fill(C{});
        for (int k = 0; k < Levels; ++k) U[k * Levels + k] = C(1, 0);
        time = 0;
        steps = 0;
    }
    void advance(const WeylSettings& settings, int n = 1) {
        if (n < 0) throw std::invalid_argument("Negative Weyl step count");
        const double controls[] = {settings.chi, settings.q4c, settings.q4s,
            settings.q6c, settings.q6s, settings.q8c, settings.q8s, settings.dt};
        for (double value : controls)
            if (!std::isfinite(value)) throw std::invalid_argument("Nonfinite Weyl control");
        for (int step = 0; step < n; ++step) {
            const double h = settings.dt;
            // Exact original symmetric composition, now acting on a shared U.
            weyl_detail::diagonal(U, h * .5, settings.chi);
            weyl_detail::sector(U, 4, h * .5, settings.q4c, settings.q4s);
            weyl_detail::sector(U, 6, h * .5, settings.q6c, settings.q6s);
            weyl_detail::sector(U, 8, h, settings.q8c, settings.q8s);
            weyl_detail::sector(U, 6, h * .5, settings.q6c, settings.q6s);
            weyl_detail::sector(U, 4, h * .5, settings.q4c, settings.q4s);
            weyl_detail::diagonal(U, h * .5, settings.chi);
            time += h;
            ++steps;
        }
    }
    Vector state(C z) const { return qft::apply(U, encode(z)); }
};

struct WeylObservables {
    C meanA{}, returnAmplitude{}, m4{}, m6{}, m8{}, triad468{}, triad448{};
    double norm = 0, meanN = 0, selectedMass = 0, tail = 0;
    double baselineDefect = 0, gaussianDefect = 0, evenMass = 0, oddMass = 0;
};

inline WeylObservables observe(const Vector& state, C initialZ, double time, int selectedShell) {
    WeylObservables out;
    for (C amplitude : state) out.norm += std::norm(amplitude);
    if (!(out.norm > 0) || !std::isfinite(out.norm))
        throw std::invalid_argument("Invalid Weyl state norm");
    Vector normalized = state;
    for (C& amplitude : normalized) amplitude /= std::sqrt(out.norm);
    const Vector initial = encode(initialZ);
    C baselineOverlap{};
    for (int k = 0; k < Levels; ++k) {
        const double mass = std::norm(normalized[k]);
        out.meanN += k * mass;
        if (k % 2) out.oddMass += mass; else out.evenMass += mass;
        if (k >= Levels / 2) out.tail += mass;
        out.returnAmplitude += std::conj(initial[k]) * normalized[k];
        const C baseline = initial[k] * std::polar(1.0, -(k + .5) * time);
        baselineOverlap += std::conj(baseline) * normalized[k];
    }
    out.selectedMass = std::norm(normalized[std::max(0, std::min(Levels - 1, selectedShell))]);
    out.baselineDefect = std::max(0.0, std::min(1.0, 1.0 - std::norm(baselineOverlap)));
    out.meanA = weyl_detail::moment(normalized, 1);
    const C m2 = weyl_detail::moment(normalized, 2);
    out.m4 = weyl_detail::moment(normalized, 4);
    out.m6 = weyl_detail::moment(normalized, 6);
    out.m8 = weyl_detail::moment(normalized, 8);
    out.triad468 = out.m4 * out.m8 * std::conj(out.m6 * out.m6);
    out.triad448 = out.m4 * out.m4 * std::conj(out.m8);
    // Canonical quadratures of the finite vector zero-extended into the full
    // oscillator. This is NOT the square of a projected finite Q/P matrix.
    // Nonzero defect may be genuine non-Gaussian dynamics, as well as cutoff error.
    const double x = out.meanA.real(), y = out.meanA.imag();
    const double vqq = out.meanN + .5 + m2.real() - 2 * x * x;
    const double vpp = out.meanN + .5 - m2.real() - 2 * y * y;
    const double vqp = m2.imag() - 2 * x * y;
    out.gaussianDefect = std::abs(4 * (vqq * vpp - vqp * vqp) - 1);
    return out;
}

// Maximum absolute entry of U^dagger U-I. It checks arithmetic unitarity only;
// it does not bound finite-cutoff or operator-splitting errors.
inline double unitaryError(const Matrix& matrix) {
    double error = 0;
    for (int i = 0; i < Levels; ++i)
        for (int j = 0; j < Levels; ++j) {
            C dot{};
            for (int k = 0; k < Levels; ++k)
                dot += std::conj(matrix[k * Levels + i]) * matrix[k * Levels + j];
            if (i == j) dot -= C(1, 0);
            error = std::max(error, std::abs(dot));
        }
    return error;
}

} // namespace qft
