#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

//This method accepts signed I/Q data (2-Byte Samples)
std::vector<std::complex<double>> fftSignedInterleavedIQ(const std::vector<std::int16_t>& iq)      //first AI draft

{
    if (iq.size() % 2 != 0) {
        return {};
    }

    std::size_t n = iq.size() / 2;
    if (n == 0 || (n & (n - 1)) != 0) {
        return {};
    }

    std::vector<std::complex<double>> out(n);
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = {static_cast<double>(iq[2 * i]),
                  static_cast<double>(iq[2 * i + 1])};
    }

    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;

        if (i < j) {
            std::complex<double> temp = out[i];
            out[i] = out[j];
            out[j] = temp;
        }
    }

    const double pi = 3.14159265358979323846;

    for (std::size_t len = 2; len <= n; len <<= 1) {
        double angle = -2.0 * pi / static_cast<double>(len);
        std::complex<double> step(std::cos(angle), std::sin(angle));
        std::size_t half = len / 2;

        for (std::size_t start = 0; start < n; start += len) {
            std::complex<double> twiddle(1.0, 0.0);

            for (std::size_t j = 0; j < half; ++j) {
                std::complex<double> even = out[start + j];
                std::complex<double> odd =
                    out[start + j + half] * twiddle;

                out[start + j] = even + odd;
                out[start + j + half] = even - odd;
                twiddle *= step;
            }
        }

        if (len == n) {
            break;
        }
    }

    return out;
}


std::vector<std::complex<double>> fftUnsignedInterleavedIQ(const std::vector<std::uint16_t>& iq)
{
    typedef std::vector<std::uint16_t>::size_type Size;               // size_type is really just a unsigned long long int
    const double pi = 3.14159265358979323846;

    Size n = iq.size() / 2;

    if (iq.size() % 2 != 0)                                           // I-Q's need to come in pairs
    {
        return {};
    }

                                                                      // FOLLOW-UP: Does this bit-shift comparision actually guarantee power of 2??
    if (n == 0 || (n & (n - 1)) != 0)                                 // Number of I-Q pairs must be to a power of 2     
    {
        return {};
    }

    std::vector<std::complex<double>> out(n);
                                                                      // FOLLOWUP: Can we do this with existing buffer data without the copying here?
    for (Size i = 0; i < n; i++)                                      // Fill an n sized vector full of the complex samples (while adjusting for unsigned offset) called "out"
    {
        double iSample = static_cast<double>(iq[2 * i]) - 32768.0;
        double qSample = static_cast<double>(iq[2 * i + 1]) - 32768.0;
        out[i] = std::complex<double>(iSample, qSample);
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
            std::complex<double> temp = out[i];
            out[i] = out[j];
            out[j] = temp;
        }
    }


    for (Size len = 2; len <= n; len <<= 1)
    {
        double               angle = -2.0 * pi / static_cast<double>(len);
        std::complex<double> step(std::cos(angle),  std::sin(angle)); 
        Size                 half = len / 2;

        for (Size start = 0; start < n; start += len)
        {
            std::complex<double> twiddle(1.0, 0.0);

            for (Size j = 0; j < half; j++)
            {
                std::complex<double> even = out[start + j];
                std::complex<double> odd =  out[start + j + half] * twiddle;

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