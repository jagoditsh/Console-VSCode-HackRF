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

class Spectrum
{
public:
    struct Bin
    {
        long long BinNumber;
        double Frequency;
        double Magnitude;
    };
    std::vector<std::complex<double>> RawData;
    std::size_t BinCount;
    std::vector<Bin> Bins;
    Spectrum(RawSample* sample, CaptureOptions options)
    {
        RawData.reserve(sample->IQs.size());
        for (const std::uint16_t packed : sample->IQs) 
        {
            const auto i = static_cast<std::int8_t>(static_cast<std::uint8_t>((packed     ) & 0x00FF));
            const auto q = static_cast<std::int8_t>(static_cast<std::uint8_t>((packed >> 8) & 0x00FF));

            RawData.emplace_back(static_cast<double>(i),  static_cast<double>(q));
        }
        fft(RawData);

        BinCount = sample->SampleSize;
        Bins.resize(BinCount);

        const std::size_t fftSize = static_cast<std::uint32_t>(sample->SampleSize);
        const double sampleRateHz = static_cast<std::uint32_t>(options.SampleRate);
        const double centerFrequencyHz = static_cast<std::uint64_t>(options.Frequency);


        for (long long i = 0; i < fftSize; ++i) 
        {
            Bins[i].BinNumber =  (i <= fftSize / 2 )
                ? static_cast<long long>(i)
                : static_cast<long long>(i) - static_cast<long long>(fftSize);

            Bins[i].Frequency = centerFrequencyHz + static_cast<double>(Bins[i].BinNumber) * sampleRateHz / static_cast<double>(fftSize);

            Bins[i].Magnitude = std::abs(RawData[i]) / static_cast<double>(fftSize);  
        }
        

    }
    void Print()
    {
        std::cout << std::fixed << std::setprecision(2);
        std::cout.imbue(std::locale(std::locale::classic()));
        for(int i = 0; i< BinCount;i++)
        {
            std::cout <<std::dec
                  <<"Bin: "      << std::setw(5) << Bins[i].BinNumber <<"        " 
                  <<"Frequency: "<< std::setw(14) << Bins[i].Frequency <<"       "
                  <<"Magnitude: "<< std::setw(5) << Bins[i].Magnitude<<"\n";
        }
    };
};
