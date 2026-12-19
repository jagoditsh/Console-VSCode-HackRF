#include <hackrf.h>
#include <iostream>
#include <hackrfhelper.h>
#include <fft.h>
#include <complex>
#include <vector>

int main(int argc, char* argv[]) 
{
    CaptureOptions options(100'000'000, 256, 16, 20);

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


    while (!Sample.StopRequest && hackrf_is_streaming(device) == HACKRF_TRUE) 
    {
    //    std::cout<< " While loop Current Sample Position: "<<Sample.CurrentSamplePosition <<"\n";
    }

    
    hackrf_close(device);
    hackrf_exit();

  //  Sample.Print(3000);

    std::vector<std::complex<double>> FFT;
    FFT = fftUnsignedInterleavedIQ(*&(Sample.Data));

    return result == HACKRF_SUCCESS ? 0 : 1;
}
