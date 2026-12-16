// This is a simple CLI app that reads a MIV bitstream and prints out 
// parsed information.

#include "miv-import/miv-import.h"
#include <synth/defs.hh>

#include <iostream>
#include <fstream>
#include <list>
#include <string>
#include <vector>

static inline void rtrim(std::string& s)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), s.end());
}

int main(int argc, char **argv)
{
    using namespace std;

    if (argc != 2)
    {
        //cout << "Usage: test (bitstream-file)\n";

        cout << "Usage: test (sdp-file)\n";
        return 0;
    }

#if 1
    if (ifstream input{argv[1]})
    {
        MivAtlasData atlas;
        MivPatchData patches[4];

        while (!input.eof())
        {
            string line;
            getline(input, line);
            rtrim(line);

            if (MivImportSDPAttributeStringWithBase64EncodedData(line.c_str(), line.size(),
                &atlas, patches, 4))
            {
                break;
            }
        }
    }
#endif

#if 0
    // Parsing a conformance bitstream
    if (ifstream input{argv[1], ios::binary | ios::ate})
    {           
        vector<char> inputData(input.tellg(), '\0');
        input.seekg(0);
        input.read(inputData.data(), inputData.size());

        MivAtlasData atlas;
        MivPatchData patches[4];

        MivImportBitstream(inputData.data(), inputData.size(), &atlas, patches, 4);
    }
#endif

    return 0;
}
