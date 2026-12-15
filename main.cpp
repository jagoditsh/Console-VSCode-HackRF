#include <hackrf.h>
#include <chrono>
//#include <cstdint>
#include <fstream>
#include <iostream>
#include <thread>
#include <hackrfhelper.h>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(915'000'000, 2'000'000, 16, 20);

    hackrfhelper::CaptureState state;

    const char *File = "capture.iq";
    state.output.open(File, std::ios::binary);
    if (!state.output) 
    {
        std::cerr << "Could not open output file: ";
        return 1;
    }

    hackrf_device* device = nullptr;
    hackrfhelper::Initialize(&device, options);

    int result = hackrf_start_rx(device, hackrfhelper::receive_callback, &state);
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_start_rx failed:  "<<result <<"\n";
        hackrf_close(device);
        hackrf_exit();
        return 1;
    }

    std::cout << "Capturing at " << options.frequency / 1'000'000.0 << " MHz for " << 1 << " seconds...\n";

    std::this_thread::sleep_for(std::chrono::seconds(1));

    result = hackrf_stop_rx(device);                            
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr <<"hackrf_stop_rx failed: "<<result<<"\n";
    }

    state.output.close();
    hackrf_close(device);
    hackrf_exit();

    if (state.write_error) 
    {
        std::cerr << "An error occurred while writing the capture.\n";
        return 1;
    }

    std::cout << "Saved interleaved unsigned 8-bit I/Q samples to "
              << File << '\n';
    return result == HACKRF_SUCCESS ? 0 : 1;
}
