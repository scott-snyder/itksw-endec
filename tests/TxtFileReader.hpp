// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Reads encoded byte streams from a text file with format:
// Module 0x2001a00 chip 0
//    0x4001450290e2856c
//    0xc800000000000000
//    0x0000000000000000
// Module 0x2001c00 chip 0
//    0x00018103350a5b67
//    0x9298000000000000
//    0x0000000000000000
std::vector<uint64_t> read_data_from_txt(std::string const& filepath);
