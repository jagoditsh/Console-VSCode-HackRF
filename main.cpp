#include <hackrf.h>
#include <iostream>
#include <hackrfhelper.h>
#include <fft.h>
#include <complex>
#include <vector>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(100'200'000, 8'388'608, 40, 40); //8,388,608 should be the minimum sample rate (otherwise filtering issues)

    RawSample Sample (options);

    hackrf_device* device = nullptr;
    hackrfhelper::Initialize(&device, options);

   
    int result = hackrf_start_rx(device, hackrfhelper::receive_callback, &Sample);
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_start_rx failed:  "<<result <<"\n";
        hackrf_close(device);
        hackrf_exit();
        return 1;
    }


    while (!Sample.StopRequest && hackrf_is_streaming(device) == HACKRF_TRUE) 
    {
    //    std::cout<< " While loop Current Sample Position: "<<Sample.CurrentSamplePosition <<"\n";
    }

    
    hackrf_close(device);
    hackrf_exit();

  //  Sample.Print(3000);


    const std::size_t fftSize = static_cast<std::uint32_t>(options.SampleRate) / 2;
    const double sampleRateHz = static_cast<std::uint32_t>(options.SampleRate);
    const double centerFrequencyHz = static_cast<std::uint64_t>(options.Frequency);

    std::vector<std::complex<double>> spectrum;
    spectrum.reserve(Sample.Data.size());

    for (const std::uint16_t packed : Sample.Data) 
    {
        const auto i = static_cast<std::int8_t>(static_cast<std::uint8_t>(packed & 0x00FF));
        const auto q = static_cast<std::int8_t>(static_cast<std::uint8_t>((packed >> 8) & 0x00FF));

        spectrum.emplace_back(static_cast<double>(i),  static_cast<double>(q));
    }
    fft(spectrum);



    std::cout << "Bin  Frequency (Hz)  Magnitude\n";
    std::cout << std::fixed << std::setprecision(2);
    for (std::size_t bin = 0; bin < fftSize; ++bin) 
    {
        const auto signedBin =
            bin <= fftSize / 2
            ? static_cast<long long>(bin)
            : static_cast<long long>(bin) - static_cast<long long>(fftSize);

        const double frequencyHz =
            centerFrequencyHz +
            static_cast<double>(signedBin) * sampleRateHz /
            static_cast<double>(fftSize);

        const double magnitude =
            std::abs(spectrum[bin]) / static_cast<double>(fftSize);

        if (magnitude> 3)
        {
            std::cout << std::setw(3) << bin << "  " << std::setw(14)
            << frequencyHz << "  " << magnitude << '\n';
        }
    }


    return result == HACKRF_SUCCESS ? 0 : 1;
}
