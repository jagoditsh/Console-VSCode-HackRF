#include <hackrf.h>
#include <iostream>
#include <hackrfhelper.h>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(100'000'000, 2'000'000, 16, 20);

    RawSample state (4'000'000);
    std::cout<< "Opening Current Sample Position: "<<state.CurrentSamplePosition <<"\n";

    hackrf_device* device = nullptr;
    hackrfhelper::Initialize(&device, options);

    std::cout<< "PreStart Current Sample Position: "<<state.CurrentSamplePosition <<"\n";
    
    int result = hackrf_start_rx(device, hackrfhelper::receive_callback, &state);
    if (result != HACKRF_SUCCESS) 
    {
        std::cerr << "hackrf_start_rx failed:  "<<result <<"\n";
        hackrf_close(device);
        hackrf_exit();
        return 1;
    }
    std::cout<< "PostStart Current Sample Position: "<<state.CurrentSamplePosition <<"\n";


    while (!state.stop_requested && hackrf_is_streaming(device) == HACKRF_TRUE) 
    {
        std::cout<< " While loop Current Sample Position: "<<state.CurrentSamplePosition <<"\n";
    }

    std::cout<< "Final Current Sample Position: "<<state.CurrentSamplePosition <<"\n";
    std::cout<< "Final Current Sample Size: "<<state.OutputData.size() <<"\n";
    
    hackrf_close(device);
    hackrf_exit();

    return result == HACKRF_SUCCESS ? 0 : 1;
}
