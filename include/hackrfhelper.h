#include <hackrf.h>
#include <cstdint>
#include <iostream>
#include <atomic>

class CaptureOptions
{
public:
    uint64_t frequency = 915'000'000;  //in Hz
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

class hackrfhelper
{
public:
    static int Initialize(hackrf_device** _deviceptr, CaptureOptions options);
    struct CaptureState 
    {
        std::ofstream output;
        std::atomic<bool> write_error{false};
    };
    static int receive_callback(hackrf_transfer* transfer);

};

int hackrfhelper::receive_callback(hackrf_transfer* transfer)
{
    hackrfhelper::CaptureState* state = static_cast<hackrfhelper::CaptureState*>(transfer->rx_ctx);     // transfer->rx_ctx is the memory location that was passed in through the hackrf_start_rx() call

    state->output.write(reinterpret_cast<const char*>(transfer->buffer),                                // write the hackrf buffer to the CaptureState.output in the buffer length
                        static_cast<std::streamsize>(transfer->valid_length));               
                                                                                 
    if (!state->output) 
    {
        state->write_error = true;
        return -1;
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

