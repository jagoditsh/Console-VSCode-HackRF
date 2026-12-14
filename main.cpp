#include <hackrf.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
#include <string>

#include <hackrfhelper.h>


struct CaptureState 
{
    std::ofstream output;
    std::atomic<bool> write_error{false};
};

int receive_callback(hackrf_transfer* transfer) 
{
    CaptureState* state = static_cast<CaptureState*>(transfer->rx_ctx);           // transfer->rx_ctx is the memory location that was passed in through the hackrf_start_rx() call

    state->output.write(reinterpret_cast<const char*>(transfer->buffer),          // write the hackrf buffer to the CaptureState.output in the buffer length
                        static_cast<std::streamsize>(transfer->valid_length));               
                                                                                 
    if (!state->output) 
    {
        state->write_error = true;
        return -1;
    }
    return 0;
}

int main(int argc, char* argv[]) 
{
/*
    if (argc != 4) 
    {
        std::cerr << "Usage: " << argv[0]
                  << " <center_frequency_hz> <duration_seconds> <output_file>\n"
                  << "Example: " << argv[0]
                  << " 915000000 10 capture.iq\n";
        return 1;
    }
*/
    //constexpr uint32_t sample_rate = 8'000'000;
    constexpr uint32_t sample_rate = 150'000;  //goes down to about 150'000
    constexpr uint64_t band_low = 900'000'000;
    constexpr uint64_t band_high = 928'000'000;

    uint64_t frequency_hz = 915000000;
    int duration_seconds = 1;

    constexpr uint64_t half_bandwidth = sample_rate / 2;
    
    if (frequency_hz < band_low + half_bandwidth ||  frequency_hz > band_high - half_bandwidth) 
    {
        std::cerr << "With an 8 MHz sample rate, choose a center frequency "
                     "between 904000000 and 924000000 Hz.\n";
        return 1;
    }

    if (duration_seconds <= 0) 
    {
        std::cerr << "Duration must be greater than zero.\n";
        return 1;
    }

    CaptureState Gstate;
    const char *File = "capture.iq";
    Gstate.output.open(File, std::ios::binary);
    if (!Gstate.output) 
    {
        std::cerr << "Could not open output file: ";
        return 1;
    }

    hackrf_device* device = nullptr;

    bool InitializeResult = hackrfhelper::Initialize(&device, frequency_hz, sample_rate);
/*
    int result = hackrf_init();
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_init failed: "
                  << hackrf_error_name(static_cast<hackrf_error>(result)) << '\n';
        return 1;
    }

    hackrf_device* device = nullptr;
    result = hackrf_open(&device);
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

    result = hackrf_set_freq(device, frequency_hz);
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_set_freq", result);
        configured = false;
    }

    if (configured) 
    {
        result = hackrf_set_sample_rate(device, sample_rate);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_sample_rate", result);
            configured = false;
        }
    }

    if (configured) 
    {
        const uint32_t filter_bw = hackrf_compute_baseband_filter_bw_round_down_lt(sample_rate);
        result = hackrf_set_baseband_filter_bandwidth(device, filter_bw);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_baseband_filter_bandwidth", result);
            configured = false;
        }
    }

    if (configured) 
    {
        result = hackrf_set_lna_gain(device, 16);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_lna_gain", result);
            configured = false;
        }
    }

    if (configured) 
    {
        result = hackrf_set_vga_gain(device, 20);
        if (result != HACKRF_SUCCESS) 
        {
            report_error("hackrf_set_vga_gain", result);
            configured = false;
        }
    }

    if (!configured) 
    {
        hackrf_close(device);
        hackrf_exit();
        return 1;
    }
*/    
    auto report_error = [](const char* operation, int code) {};

    int result = hackrf_start_rx(device, receive_callback, &Gstate);
 
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_start_rx", result);
        hackrf_close(device);
        hackrf_exit();
        return 1;
    }

    std::cout << "Capturing at " << frequency_hz / 1'000'000.0 << " MHz for " << duration_seconds << " seconds...\n";

    std::this_thread::sleep_for(std::chrono::seconds(duration_seconds));

    result = hackrf_stop_rx(device);                            
    if (result != HACKRF_SUCCESS) 
    {
        report_error("hackrf_stop_rx", result);
    }

    Gstate.output.close();
    hackrf_close(device);
    hackrf_exit();

    if (Gstate.write_error) 
    {
        std::cerr << "An error occurred while writing the capture.\n";
        return 1;
    }

    std::cout << "Saved interleaved unsigned 8-bit I/Q samples to "
              << File << '\n';
    return result == HACKRF_SUCCESS ? 0 : 1;
}
