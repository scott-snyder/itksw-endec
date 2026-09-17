// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include "tests/TxtFileReader.hpp"

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

std::vector<uint64_t> read_data_from_txt(std::string const& filepath) {
    std::vector<uint64_t> encoded_streams;

    std::ifstream ifs(filepath);

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.starts_with("Module")) {
            continue;
        }
        uint64_t const data64 = std::stoull(line, nullptr, 0);
        encoded_streams.push_back(data64);
    }

    return encoded_streams;
}
