#include "utils.hh"

static const std::string base64_chars =
"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static inline bool isBase64(byte c)
{
    return (isalnum(c) || (c == '+') || (c == '/'));
}

std::vector<std::string> splitString(const std::string& s, char sep)
{
    using namespace std;

    vector<string> segments;
    size_t startPos = 0, endPos = 0;
    for (; endPos < s.size(); endPos++)
    {
        if (s.at(endPos) == sep)
        {
            segments.emplace_back(s.substr(startPos, endPos - startPos));
            endPos = startPos = endPos + 1;
        }
    }
    if (endPos > startPos)
    {
        segments.emplace_back(s.substr(startPos, endPos - startPos));
    }
    return segments;
}

std::vector<char> decodeBase64(std::string const& encoded)
{
    int inputSize = int(encoded.size());
    int i = 0;
    int j = 0;
    int in_ = 0;
    byte ca4[4], ca3[3];
    std::vector<char> ret;

    while (inputSize-- && (encoded[in_] != '=') && isBase64(encoded[in_]))
    {
        ca4[i++] = encoded[in_]; in_++;
        if (i == 4)
        {
            for (i = 0; i < 4; i++)
            {
                ca4[i] = byte(base64_chars.find(ca4[i]));
            }

            ca3[0] = (ca4[0] << 2) + ((ca4[1] & 0x30) >> 4);
            ca3[1] = ((ca4[1] & 0xf) << 4) + ((ca4[2] & 0x3c) >> 2);
            ca3[2] = ((ca4[2] & 0x3) << 6) + ca4[3];

            for (i = 0; (i < 3); i++)
            {
                ret.push_back(ca3[i]);
            }
            i = 0;
        }
    }

    if (i)
    {
        for (j = i; j < 4; j++)
        {
            ca4[j] = 0;
        }
        for (j = 0; j < 4; j++)
        {
            ca4[j] = byte(base64_chars.find(ca4[j]));
        }

        ca3[0] = (ca4[0] << 2) + ((ca4[1] & 0x30) >> 4);
        ca3[1] = ((ca4[1] & 0xf) << 4) + ((ca4[2] & 0x3c) >> 2);
        ca3[2] = ((ca4[2] & 0x3) << 6) + ca4[3];

        for (j = 0; (j < i - 1); j++)
        {
            ret.push_back(ca3[j]);
        }
    }

    return ret;
}