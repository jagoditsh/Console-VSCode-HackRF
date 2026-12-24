#include <hackrf.h>
#include <iostream>
#include <hackrfhelper.h>
#include <fft.h>
#include <complex>
#include <vector>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(100'000'000, 8'388'608, 16, 30); //8,388,608 should be the minimum sample rate (otherwise filtering issues)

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

    for (int i = 0; i<100;i++)  //how many samples are needed before good data??
    {
        while (!Sample.StopRequest && hackrf_is_streaming(device) == HACKRF_TRUE) 
        {    }
        Sample.StopRequest = false;
    }

    
    hackrf_close(device);
    hackrf_exit();
    
    Sample.Print();


    Spectrum Spectrum(&Sample, options);
    Spectrum.Print();

    return result == HACKRF_SUCCESS ? 0 : 1;
}
