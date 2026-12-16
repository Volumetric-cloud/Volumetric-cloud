#pragma once

#include "patchdata.hh"
#include <iostream>

Gops parseMivBitstream(std::istream &input, float worldScale = 1.0f);

Gops parseBase64EncodedUnits(const std::string &input, float worldScale = 1.0f);
