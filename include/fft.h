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
    struct Slice
    {
        long long SliceNumber;
        double Frequency;
        double Magnitude;
    };
    std::vector<std::complex<double>> RawData;
    std::size_t SliceCount;
    std::vector<Slice> Slices;
    Spectrum(HackRFSample* sample, CaptureOptions options)
    {
        RawData.reserve(sample->IQs.size());
        for (const std::uint16_t packed : sample->IQs) 
        {
            const auto i = static_cast<std::int8_t>(static_cast<std::uint8_t>((packed     ) & 0x00FF));
            const auto q = static_cast<std::int8_t>(static_cast<std::uint8_t>((packed >> 8) & 0x00FF));

            RawData.emplace_back(static_cast<double>(i),  static_cast<double>(q));
        }
        fft(RawData);

        SliceCount = sample->SampleSize;
        Slices.resize(SliceCount);

        const std::size_t fftSize = static_cast<std::uint32_t>(sample->SampleSize);
        const double sampleRateHz = static_cast<std::uint32_t>(options.SampleRate);
        const double centerFrequencyHz = static_cast<std::uint64_t>(options.Frequency);

            std::cout <<std::dec;
        for (long long i = 0; i< fftSize/2 - 1; ++i) 
        {
            long long shift = i + 1 + fftSize/2;
            long long TempSliceNumber; 
            TempSliceNumber = static_cast<long long>(shift) - static_cast<long long>(fftSize);
                                                                              
            Slices[i].SliceNumber = TempSliceNumber; 
            Slices[i].Frequency = centerFrequencyHz + static_cast<double>(TempSliceNumber) * sampleRateHz / static_cast<double>(fftSize);

            Slices[i].Magnitude = std::abs(RawData[shift]) / static_cast<double>(fftSize);  

            std::cout << std::fixed << std::setprecision(2);
            std::cout.imbue(std::locale(std::locale::classic()));
            std::cout <<std::dec
                  <<"i: " <<i <<"      "
                  <<"Bin: "      << std::setw(5) << Slices[i].SliceNumber <<"        " 
                  <<"Frequency: "<< std::setw(14) << Slices[i].Frequency <<"       "
                  <<"Magnitude: "<< std::setw(5) << Slices[i].Magnitude<<"\n";
        }

        for (long long i = fftSize/2 - 1; i < fftSize; ++i) 
        {
            long long shift = i - fftSize/2 +1;
            long long TempSliceNumber; 
            TempSliceNumber = static_cast<long long>(shift);


            Slices[i].SliceNumber =  TempSliceNumber;

            Slices[i].Frequency = centerFrequencyHz + static_cast<double>(TempSliceNumber) * sampleRateHz / static_cast<double>(fftSize);

            Slices[i].Magnitude = std::abs(RawData[shift]) / static_cast<double>(fftSize);  

            std::cout << std::fixed << std::setprecision(2);
            std::cout.imbue(std::locale(std::locale::classic()));
            std::cout <<std::dec
                  <<"i: " <<i <<"      "
                  <<"Bin: "      << std::setw(5) << Slices[i].SliceNumber <<"        " 
                  <<"Frequency: "<< std::setw(14) << Slices[i].Frequency <<"       "
                  <<"Magnitude: "<< std::setw(5) << Slices[i].Magnitude<<"\n";

        }


    }
    void Print()
    {
        std::cout << std::fixed << std::setprecision(2);
        std::cout.imbue(std::locale(std::locale::classic()));
        for(int i = 0; i< SliceCount;i++)
        {
            std::cout <<std::dec
                  <<"Bin: "      << std::setw(5) << Slices[i].SliceNumber <<"        " 
                  <<"Frequency: "<< std::setw(14) << Slices[i].Frequency <<"       "
                  <<"Magnitude: "<< std::setw(5) << Slices[i].Magnitude<<"\n";
        }
    };
};
