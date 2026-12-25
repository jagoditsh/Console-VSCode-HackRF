#include <hackrf.h>
#include <cstdint>
#include <iostream>
#include <atomic>
#include <vector>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>

class CaptureOptions
{
public:
    uint64_t Frequency;   //in Hz
    uint32_t SampleRate;  //in Hz
    uint32_t GainLNA;     //24 is a good starting place
    uint32_t GainVGA;     //30 is a good starting place
    CaptureOptions(uint64_t _frequency, uint32_t _sample_rate,  uint32_t _lna_gain, uint32_t _vga_gain)
    {
        Frequency = _frequency; 
        SampleRate = _sample_rate;
        GainLNA = _lna_gain;
        GainVGA = _vga_gain;
    }
};


class HackRFSample
{
public:
    std::vector<uint16_t> IQs;              //2 bytes, each element is an IQ sample
    size_t SampleSize;
    size_t CurrentSamplePosition;
    std::atomic<bool> StopRequest{false};
    HackRFSample(CaptureOptions options)
    {
        SampleSize = 16;  
        IQs.resize(SampleSize);
        CurrentSamplePosition = 0;
    };
    void Print(size_t IQCount)  
    {
        if (IQCount>SampleSize)
        {
            IQCount = SampleSize;
        }
 
        std::cout<<"\n\n\nData Received (I-Q) (byte-byte):\n";
        for (int i = 0; i<IQCount; i++)
        {
        
            std::cout<<std::hex<<((IQs[i] & 0xF000) >> 12);
            std::cout<<std::hex<<((IQs[i] & 0x0F00) >>  8);
            std::cout<<"-";
            std::cout<<std::hex<<((IQs[i] & 0x00F0) >>  4);
            std::cout<<std::hex<<((IQs[i] & 0x000F)      );   
            std::cout<<"  ";
            
            if ((i+1) % 16 == 0)
            {
                std::cout<<"\n";
            }
        }
        std::cout<<"\n\n";
    }    
    void Print()
    {
        Print(SampleSize);
    }

};


class hackrfhelper
{
public:
    static int Initialize(hackrf_device** _deviceptr, CaptureOptions options);
    static int receive_callback(hackrf_transfer* transfer);
};

int hackrfhelper::receive_callback(hackrf_transfer* transfer) //on calling hackrf_transfer() internal read pointers to buffer do their thing.
{
    HackRFSample* Sample = static_cast<HackRFSample*>(transfer->rx_ctx);     // transfer->rx_ctx is the memory location that was passed in through the hackrf_start_rx() call

    if (Sample->StopRequest || !transfer || !transfer->rx_ctx) 
    {
        return -1;
    }

    //calculate data size to move:                                  //there are 2transfer bytes per sample
    const size_t bytes = std::min<uint64_t>(transfer->valid_length, 2*(Sample->SampleSize - Sample->CurrentSamplePosition)); 

    //memory copy (*destination, *source, size)
    std::memcpy(Sample->IQs.data() + Sample->CurrentSamplePosition, transfer->buffer, bytes); 

    //Increment sample position
    Sample->CurrentSamplePosition += bytes/2;
    
    //if we're done with the frame start it over
    if (Sample->SampleSize - Sample->CurrentSamplePosition <= 0) 
    {
        Sample->StopRequest = true;
        Sample->CurrentSamplePosition = 0;
    }

    return 0;
};

int hackrfhelper::Initialize(hackrf_device** _deviceptr, CaptureOptions options)
{
    int result = hackrf_init();                                //find out if there's a device
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_init failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(result)) << '\n';
        return 1;
    }

    result = hackrf_open(&*_deviceptr);                        //assign device to our device pointer
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_open failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(result)) << '\n';
        hackrf_exit();
        return 1;
    }

    auto report_error = [](const char* operation, int code)    //report back errors
    {
        std::cerr << operation << " failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(code)) << '\n';
    };

    bool configured = true;
    result = hackrf_set_freq(*_deviceptr, options.Frequency);  //set the device frequency
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_set_freq", result);
        configured = false;
    }

    if (configured)                                            //set the sample rate
    {
        result = hackrf_set_sample_rate(*_deviceptr, options.SampleRate);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_sample_rate", result);
            configured = false;
        }
    }

    if (configured)                                            //calculate and set baseband filter - and print
    {
        const uint32_t filter_bw = hackrf_compute_baseband_filter_bw_round_down_lt(options.SampleRate);
        result = hackrf_set_baseband_filter_bandwidth(*_deviceptr, filter_bw);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_baseband_filter_bandwidth", result);
            configured = false;
        }
        std::cout<< "Calculated Filter Bandwidth: "<< filter_bw <<"\n";
    }

    if (configured)                                            //set the low noise amplifier gain (LNA)
    {
        result = hackrf_set_lna_gain(*_deviceptr, options.GainLNA);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_lna_gain", result);
            configured = false;
        }
    }

    if (configured)                                            //set the variable gain amplifier (VGA)
    {
        result = hackrf_set_vga_gain(*_deviceptr, options.GainVGA);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_vga_gain", result);
            configured = false;
        }
    }

    if (!configured)                                           //if not configured - close and exit
    {
        hackrf_close(*_deviceptr);
        hackrf_exit();
        return 1;
    }

    return 0;
}


std::vector<std::uint16_t> generateFakeHackRfIqSamples(std::size_t sampleCount,double sampleRateHz, double toneOffsetHz) 
{
    constexpr double amplitude = 100.0;
    constexpr double kPi = 3.14159265358979323846;

    std::vector<std::uint16_t> samples;
    samples.reserve(sampleCount);

    for (std::size_t n = 0; n < sampleCount; ++n) 
    {
        const double phase =
            2.0 * kPi * toneOffsetHz * static_cast<double>(n) / sampleRateHz;

        // HackRF signed 8-bit range: -128 through 127.
        const auto i = static_cast<std::int8_t>(std::clamp(std::lround(amplitude * std::cos(phase)), -128L, 127L));
        const auto q = static_cast<std::int8_t>(std::clamp(std::lround(amplitude * std::sin(phase)), -128L, 127L));

        std::uint16_t J = static_cast<std::uint16_t>(static_cast<std::uint8_t>(i)) |  (static_cast<std::uint16_t>(static_cast<std::uint8_t>(q)) << 8);

        samples.push_back(J); //if this doesn't work, look in the history. Hopefully, this function will no longer be needed.
    }

    return samples;
}