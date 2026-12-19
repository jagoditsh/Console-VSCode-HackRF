#include <hackrf.h>
#include <iostream>
#include <hackrfhelper.h>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(100'000'000, 2'000'000, 16, 20);

    RawSample Sample (4'000'000);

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


    while (!Sample.stop_requested && hackrf_is_streaming(device) == HACKRF_TRUE) 
    {
    //    std::cout<< " While loop Current Sample Position: "<<Sample.CurrentSamplePosition <<"\n";
    }

    
    hackrf_close(device);
    hackrf_exit();

    Sample.Print(30000);

    return result == HACKRF_SUCCESS ? 0 : 1;
}
