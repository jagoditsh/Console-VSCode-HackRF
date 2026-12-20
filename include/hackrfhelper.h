#include <hackrf.h>
#include <cstdint>
#include <iostream>
#include <atomic>
#include <vector>
#include <cstring>

class CaptureOptions
{
public:
    uint64_t Frequency;  //in Hz
    uint32_t SampleRate = 0;  //in Hz
    uint32_t GainLNA = 16;
    uint32_t GainVGA = 20;
    CaptureOptions(uint64_t _frequency, uint32_t _sample_rate,  uint32_t _lna_gain, uint32_t _vga_gain)
    {
        Frequency = _frequency; 
        SampleRate = _sample_rate;
        GainLNA = _lna_gain;
        GainVGA = _vga_gain;
    }
};


class RawSample
{
public:
    std::vector<uint16_t> Data;  //2 bytes, each element is an IQ sample
    size_t SampleSize;
    size_t CurrentSamplePosition;
    std::atomic<bool> StopRequest{false};
    RawSample(CaptureOptions options)
    {
        SampleSize = options.SampleRate;
        Data.resize(SampleSize);
        CurrentSamplePosition = 0;
    };
    void Print(size_t bytes)  //this might be broken because of the switch to 16bit vector elements on Sample
    {
        if (bytes>SampleSize)
        {
            bytes = SampleSize;
        }
        size_t counter = 0;
        std::cout<<"\n\n\nData Received (I-Q) (byte-byte):\n";
        for (int i = 0;counter<bytes;i++)
        {
            for (int j = 0; j<16 && counter<bytes;j++)
            {
                std::cout<<std::hex<<((unsigned char)Data[16*i+j] & 0xF000 >>12);
                std::cout<<std::hex<<((unsigned char)Data[16*i+j] & 0x0F00 >> 8);
                std::cout<<"-";
                std::cout<<std::hex<<((unsigned char)Data[16*i+j] & 0x00F0 >> 4);
                std::cout<<std::hex<<((unsigned char)Data[16*i+j] & 0x000F     );
                std::cout<<"  ";
                counter++; 
            }
            std::cout<< "\n";
        }
        std::cout<<"\n";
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
    RawSample* Sample = static_cast<RawSample*>(transfer->rx_ctx);     // transfer->rx_ctx is the memory location that was passed in through the hackrf_start_rx() call

    if (Sample->StopRequest || !transfer || !transfer->rx_ctx) 
    {
        return -1;
    }

    //calculate bytes to move:
    const size_t bytes = std::min<uint64_t>(transfer->valid_length, Sample->SampleSize - Sample->CurrentSamplePosition); 

    //memory copy (*destination, *source, size)
    std::memcpy(Sample->Data.data() + Sample->CurrentSamplePosition, transfer->buffer, bytes);

    //Increment sample position
    Sample->CurrentSamplePosition += bytes;
    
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
    int result = hackrf_init();
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_init failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(result)) << '\n';
        return 1;
    }

    result = hackrf_open(&*_deviceptr);
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_open failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(result)) << '\n';
        hackrf_exit();
        return 1;
    }

    auto report_error = [](const char* operation, int code) 
    {
        std::cerr << operation << " failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(code)) << '\n';
    };

    bool configured = true;

    result = hackrf_set_freq(*_deviceptr, options.Frequency);
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_set_freq", result);
        configured = false;
    }

    if (configured) 
    {
        result = hackrf_set_sample_rate(*_deviceptr, options.SampleRate);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_sample_rate", result);
            configured = false;
        }
    }

    if (configured) 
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

    if (configured) 
    {
        result = hackrf_set_lna_gain(*_deviceptr, options.GainLNA);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_lna_gain", result);
            configured = false;
        }
    }

    if (configured) 
    {
        result = hackrf_set_vga_gain(*_deviceptr, options.GainVGA);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_vga_gain", result);
            configured = false;
        }
    }

    if (!configured) 
    {
        hackrf_close(*_deviceptr);
        hackrf_exit();
        return 1;
    }

    return 0;
}

