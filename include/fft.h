#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

constexpr double kPi = 3.14159265358979323846;

void fft(std::vector<std::complex<double>>& samples) 
{
    const std::size_t n = samples.size();
    if (n == 0 || (n & (n - 1)) != 0) {
        throw std::invalid_argument("FFT size must be a non-zero power of two");
    }

    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(samples[i], samples[j]);
        }
    }

    for (std::size_t length = 2; length <= n; length <<= 1) {
        const double angle = -2.0 * kPi / static_cast<double>(length);
        const std::complex<double> step(std::cos(angle), std::sin(angle));

        for (std::size_t start = 0; start < n; start += length) {
            std::complex<double> rotation(1.0, 0.0);
            for (std::size_t j = 0; j < length / 2; ++j) {
                const auto even = samples[start + j];
                const auto odd = rotation * samples[start + j + length / 2];
                samples[start + j] = even + odd;
                samples[start + j + length / 2] = even - odd;
                rotation *= step;
            }
        }
    }
}

std::uint16_t packIq(std::int8_t i, std::int8_t q) {
    return static_cast<std::uint16_t>(static_cast<std::uint8_t>(i)) |
           (static_cast<std::uint16_t>(static_cast<std::uint8_t>(q)) << 8);
}


std::vector<std::uint16_t> generateFakeHackRfIqSamples(
    std::size_t sampleCount,
    double sampleRateHz,
    double toneOffsetHz) {
    constexpr double amplitude = 100.0;
    constexpr double kPi = 3.14159265358979323846;

    std::vector<std::uint16_t> samples;
    samples.reserve(sampleCount);

    for (std::size_t n = 0; n < sampleCount; ++n) {
        const double phase =
            2.0 * kPi * toneOffsetHz * static_cast<double>(n) / sampleRateHz;

        // HackRF signed 8-bit range: -128 through 127.
        const auto i = static_cast<std::int8_t>(std::clamp(
            std::lround(amplitude * std::cos(phase)), -128L, 127L));
        const auto q = static_cast<std::int8_t>(std::clamp(
            std::lround(amplitude * std::sin(phase)), -128L, 127L));

        samples.push_back(packIq(i, q));
    }

    return samples;
}