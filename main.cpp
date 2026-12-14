#include <hackrf.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
#include <hackrfhelper.h>


int receive_callback(hackrf_transfer* transfer) 
{
    hackrfhelper::CaptureState* state = static_cast<hackrfhelper::CaptureState*>(transfer->rx_ctx);           // transfer->rx_ctx is the memory location that was passed in through the hackrf_start_rx() call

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
    constexpr uint32_t sample_rate = 8'000'000;  //goes down to about 150'000
    uint64_t frequency_hz = 915000000;
    int duration_seconds = 1;

    if (duration_seconds <= 0) 
    {
        std::cerr << "Duration must be greater than zero.\n";
        return 1;
    }

    hackrfhelper::CaptureState Gstate;
    const char *File = "capture.iq";
    Gstate.output.open(File, std::ios::binary);
    if (!Gstate.output) 
    {
        std::cerr << "Could not open output file: ";
        return 1;
    }

    hackrf_device* device = nullptr;

    hackrfhelper::Initialize(&device, frequency_hz, sample_rate);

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
