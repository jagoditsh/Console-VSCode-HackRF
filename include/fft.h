#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

using Complex = std::complex<double>;
using VectorComplex = std::vector<Complex>;

//This method accepts signed I/Q data (2-Byte Samples)

VectorComplex fftUnsignedInterleavedIQ(const std::vector<std::uint16_t>& iq)
{
    typedef std::vector<std::uint16_t>::size_type Size;               // size_type is really just a unsigned long long int
    const double pi = 3.14159265358979323846;

    Size n = iq.size() / 2;

    if (iq.size() % 2 != 0)                                           // I-Q's need to come in pairs
    {
        std::cout<<"I/Q data needs to be paired";
        return {};
    }

                                                                      // FOLLOW-UP: Does this bit-shift comparision actually guarantee power of 2??
    if (n == 0 || (n & (n - 1)) != 0)                                 // Number of I-Q pairs must be to a power of 2     
    {
        std::cout<<"I/Q data needs to be to the power of 2";
        return {};
    }

    VectorComplex out(n);
                                                                      // FOLLOWUP: Can we do this with existing buffer data without the copying here?
    for (Size i = 0; i < n; i++)                                      // Fill an n sized vector full of the complex samples (while adjusting for unsigned offset) called "out"
    {
        double iSample = static_cast<double>(iq[2 * i])     - 32768.0;
        double qSample = static_cast<double>(iq[2 * i + 1]) - 32768.0;
        out[i] = Complex(iSample, qSample);
    }


    for (Size i = 1, j = 0; i < n; i++)
    {
        Size bit = n >> 1;                                           // >> Right Shift Operator,   n >> 1      changes 00000101 to 00000010 

        for (; (j & bit) != 0; bit >>= 1)                            // Bitwise AND (&):   0101 & 0011 = 0001
        {                                                            // a >>= b      is equivalent to     a = a >> b
            j = j ^ bit;
        }

        j = j ^ bit;

        if (i < j)
        {
            Complex temp = out[i];
            out[i] = out[j];
            out[j] = temp;
        }
    }


    for (Size len = 2; len <= n; len <<= 1)
    {
        double  angle = -2.0 * pi / static_cast<double>(len);
        Complex step(std::cos(angle),  std::sin(angle)); 
        Size    half = len / 2;

        for (Size start = 0; start < n; start += len)
        {
            Complex twiddle(1.0, 0.0);

            for (Size j = 0; j < half; j++)
            {
                Complex even = out[start + j];
                Complex odd =  out[start + j + half] * twiddle;

                out[start + j] = even + odd;
                out[start + j + half] = even - odd;
                twiddle = twiddle * step;
            }
        }

        if (len == n)
        {
            break;
        }
    }

    return out;
}







// The result contains complex frequency bins in standard FFT order. 
// This implementation does not normalize the output; 
// divide each bin by the number of samples if you want a normalized forward transform.