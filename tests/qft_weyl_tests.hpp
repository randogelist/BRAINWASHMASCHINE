#pragma once
#include "../src/qft_weyl.hpp"
#include <ostream>

namespace qft_weyl_tests {
inline double vectorDistance(const qft::Vector& a, const qft::Vector& b) {
    double sum = 0;
    for (int k = 0; k < qft::Levels; ++k) sum += std::norm(a[k] - b[k]);
    return std::sqrt(sum);
}
inline double partition(int maxK, double r) {
    double sum = 1, term = 1;
    for (int k = 1; k <= maxK; ++k) { term *= r / k; sum += term; }
    return sum;
}
inline bool run(std::ostream& out) {
    using namespace qft;
    bool ok = true;
    int checks = 0;
    auto check = [&](bool condition, const char* name) {
        ++checks;
        if (!condition) { ok = false; out << "QFT_WEYL_FAIL=" << name << '\n'; }
    };
    const C z(.8, -.45);
    const Vector seed = encode(z);
    double norm = 0;
    for (C amplitude : seed) norm += std::norm(amplitude);
    check(std::abs(norm - 1) < 2e-15, "ENCODE_NORMALIZATION");
    for (int k = 0; k + 1 < Levels; ++k)
        check(std::abs(seed[k + 1] - seed[k] * z / std::sqrt(double(k + 1))) < 2e-15,
            "CANONICAL_AMPLITUDE_RECURRENCE");
    for (C extreme : {C(1e150, -1e150), C(1e-200, 0), C(0, 0)}) {
        const auto encoded = encode(extreme);
        double total = 0;
        for (C a : encoded) total += std::norm(a);
        check(std::isfinite(total) && std::abs(total - 1) < 2e-14, "LOG_SCALED_ENCODING");
    }
    WeylEvolution free;
    WeylSettings settings;
    settings.dt = .003;
    free.advance(settings, 47);
    Vector exact = seed;
    for (int k = 0; k < Levels; ++k)
        exact[k] *= std::polar(1.0, -(k + .5) * free.time);
    check(vectorDistance(free.state(z), exact) < 2e-14, "FREE_DIAGONAL_PHASE");
    check(unitaryError(free.U) < 2e-14, "FREE_UNITARITY");

    // Independent first derivative of exp(-itH), for both complex edge signs.
    for (int degree : {4, 6, 8}) {
        WeylSettings small;
        small.dt = 1e-8;
        if (degree == 4) { small.q4c = .23; small.q4s = -.17; }
        if (degree == 6) { small.q6c = .23; small.q6s = -.17; }
        if (degree == 8) { small.q8c = .23; small.q8s = -.17; }
        WeylEvolution e;
        e.advance(small);
        const C expected = C(0, -1) * C(.23, -.17) * .5;
        check(std::abs(e.U[degree] / small.dt - expected) < 2e-8, "UPPER_HERMITIAN_EDGE_SIGN");
        check(std::abs(e.U[degree * Levels] / small.dt - C(0, -1) * std::conj(C(.23, -.17)) * .5) < 2e-8,
            "LOWER_HERMITIAN_EDGE_SIGN");
    }
    WeylSettings mixed;
    mixed.chi = .07;
    mixed.q4c = .08; mixed.q4s = -.035;
    mixed.q6c = -.025; mixed.q6s = .013;
    mixed.q8c = .006; mixed.q8s = -.004;
    mixed.dt = .001;
    WeylEvolution evolution;
    evolution.advance(mixed, 50);
    check(unitaryError(evolution.U) < 2e-13, "MIXED_UNITARITY");
    double leakage = 0;
    for (int row = 0; row < Levels; ++row)
        for (int col = 0; col < Levels; ++col)
            if ((row + col) % 2) leakage += std::norm(evolution.U[row * Levels + col]);
    check(leakage == 0, "PARITY_BLOCKS_EXACT");
    const auto before = observe(seed, z, 0, 3);
    const auto after = observe(evolution.state(z), z, evolution.time, 3);
    check(std::abs(after.evenMass - before.evenMass) < 2e-14 &&
          std::abs(after.oddMass - before.oddMass) < 2e-14, "PARITY_PROBABILITY_CONSERVATION");
    mixed.dt = -mixed.dt;
    evolution.advance(mixed, 50);
    const double reversalError = vectorDistance(evolution.state(z), seed);
    check(reversalError < 2e-13, "SYMMETRIC_TIME_REVERSAL");
    out << "QFT_WEYL_REVERSAL_ERROR=" << reversalError << '\n';

    // Convergence against an independently finer run, not norm alone.
    mixed.dt = .002;
    WeylEvolution coarse, half, fine;
    coarse.advance(mixed, 40);
    mixed.dt /= 2; half.advance(mixed, 80);
    mixed.dt /= 2; fine.advance(mixed, 160);
    const double e1 = vectorDistance(coarse.state(C(1.2, .5)), half.state(C(1.2, .5)));
    const double e2 = vectorDistance(half.state(C(1.2, .5)), fine.state(C(1.2, .5)));
    check(e1 > 1e-10 && e2 > 0 && e1 / e2 > 3.5 && e1 / e2 < 4.5, "SECOND_ORDER_STEP_REFINEMENT");
    out << "QFT_WEYL_REFINEMENT_RATIO=" << e1 / e2 << '\n';

    // Closed finite polynomial identities, including exact phase baselines.
    const C wide(2.4, 1.1);
    const double r = std::norm(wide), Z = partition(Levels - 1, r);
    const auto original = observe(encode(wide), wide, 0, 3);
    const C expected4 = std::pow(wide, 4) * partition(Levels - 5, r) / Z;
    const C expected6 = std::pow(wide, 6) * partition(Levels - 7, r) / Z;
    const C expected8 = std::pow(wide, 8) * partition(Levels - 9, r) / Z;
    check(std::abs(original.m4 - expected4) < 3e-12 * (1 + std::abs(expected4)), "FINITE_FOURTH_MOMENT");
    check(std::abs(original.m6 - expected6) < 3e-12 * (1 + std::abs(expected6)), "FINITE_SIXTH_MOMENT");
    check(std::abs(original.m8 - expected8) < 3e-12 * (1 + std::abs(expected8)), "FINITE_EIGHTH_MOMENT");
    check(original.triad468.real() > 0 && std::abs(std::arg(original.triad468)) < 1e-13, "TRIAD_468_PHASE_BASELINE");
    check(original.triad448.real() > 0 && std::abs(std::arg(original.triad448)) < 1e-13, "TRIAD_448_PHASE_BASELINE");
    check(original.baselineDefect < 2e-15 && std::abs(original.returnAmplitude - C(1, 0)) < 2e-15,
        "INITIAL_RETURN_AND_ORBIT");
    Vector fock{}; fock[3] = C(1, 0);
    const auto fockObs = observe(fock, C(0, 0), 0, 3);
    check(fockObs.meanN == 3 && fockObs.selectedMass == 1 && fockObs.gaussianDefect == 48,
        "FOCK_NON_GAUSSIANITY");
    out << "QFT_WEYL_TEST=" << (ok ? "PASS" : "FAIL") << " CHECKS=" << checks << '\n';
    return ok;
}
} // namespace qft_weyl_tests

namespace qft {
inline bool runWeylTests(std::ostream& out) { return qft_weyl_tests::run(out); }
}
