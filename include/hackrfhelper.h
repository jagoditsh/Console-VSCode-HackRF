#include <hackrf.h>
#include <cstdint>
#include <iostream>
#include <atomic>
#include <vector>
#include <cstring>

class CaptureOptions
{
public:
    uint64_t frequency;  //in Hz
    uint32_t sample_rate = 2'000'000;  //in Hz
    uint32_t lna_gain = 16;
    uint32_t vga_gain = 20;
    CaptureOptions(uint64_t _frequency, uint32_t _sample_rate,  uint32_t _lna_gain, uint32_t _vga_gain)
    {
        frequency = _frequency; 
        sample_rate = _sample_rate;
        lna_gain = _lna_gain;
        vga_gain = _vga_gain;
    }
};


class RawSample
{
public:
    std::vector<uint8_t> OutputData;
    size_t SampleSize = 4'000'000;
    size_t CurrentSamplePosition = 0;
    std::atomic<bool> stop_requested{false};
    RawSample(size_t _SampleSize)
    {
        SampleSize = _SampleSize;
        OutputData.resize(SampleSize);
    };
    void Print(size_t bytes)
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
               for (int k = 0; k<2 && counter<bytes; k++)
               { 
                   std::cout<<std::hex<<((unsigned char)OutputData[16*i+j] & 0xF0 >>4);
                   std::cout<<std::hex<<((unsigned char)OutputData[16*i+j] & 0x0F    );
                   if (k==0) {std::cout<<"-";}
                   counter++;
               }
               std::cout<<"  ";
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

    if (Sample->stop_requested || !transfer || !transfer->rx_ctx) 
    {
        return -1;
    }

    //calculate bytes to move:
    const size_t bytes = std::min<uint64_t>(transfer->valid_length, Sample->SampleSize - Sample->CurrentSamplePosition); 

    //memory copy (*destination, *source, size)
    std::memcpy(Sample->OutputData.data() + Sample->CurrentSamplePosition, transfer->buffer, bytes);

    //Increment sample position
    Sample->CurrentSamplePosition += bytes;
    
    //if we're done with the frame start it over
    if (Sample->SampleSize - Sample->CurrentSamplePosition <= 0) 
    {
        Sample->stop_requested = true;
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

    result = hackrf_set_freq(*_deviceptr, options.frequency);
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_set_freq", result);
        configured = false;
    }

    if (configured) 
    {
        result = hackrf_set_sample_rate(*_deviceptr, options.sample_rate);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_sample_rate", result);
            configured = false;
        }
    }

    if (configured) 
    {
        const uint32_t filter_bw = hackrf_compute_baseband_filter_bw_round_down_lt(options.sample_rate);
        result = hackrf_set_baseband_filter_bandwidth(*_deviceptr, filter_bw);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_baseband_filter_bandwidth", result);
            configured = false;
        }
    }

    if (configured) 
    {
        result = hackrf_set_lna_gain(*_deviceptr, options.lna_gain);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_lna_gain", result);
            configured = false;
        }
    }

    if (configured) 
    {
        result = hackrf_set_vga_gain(*_deviceptr, options.vga_gain);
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

