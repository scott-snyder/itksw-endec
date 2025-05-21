#pragma once

#include <CLI/CLI.hpp>
#include "itkpix-endec/DataFormat.hpp"

namespace itksw::itkpix::endec {

inline std::tuple<std::string, DataFormat> check_and_parse_data_format(std::string& input) {
    DataFormat df;
    df.options.en_chip_id = false;
    df.options.en_l1id = false;
    df.options.en_bcid = false;
    df.options.en_crc = false;
    df.options.en_eos = false;
    df.options.raw_hitmap = false;
    std::string err;

    std::istringstream ss(input);
    std::string token;

    bool first = true;
    while (std::getline(ss, token, ',')) {
        if (first) {
            first = false;
            // Check for RD53B or RD53C
            if (token == "RD53B") {
                df.chip_type = ChipType::RD53B;
            } else if (token == "RD53C") {
                df.chip_type = ChipType::RD53C;
            } else {
                err = "Expected chip type RD53B or RD53C at the start";
            }
        } else {
            if (token == "id") df.options.en_chip_id= true;
            else if (token == "eos") df.options.en_eos = true;
            else if (token == "drop_tot") df.options.drop_tot = true;
            else if (token == "raw_hitmap") df.options.raw_hitmap = true;
            else err = "Unknown option: " + token;
        }
    }
    df.includes_tag = true;
    return {err, df};
}

inline std::string validate_data_format(std::string& input) {
  std::string err;
  DataFormat fmt;
  std::tie(err, fmt) = check_and_parse_data_format(input);
  return err;
}

inline DataFormat parse_data_format(std::string& input) {
  std::string err;
  DataFormat fmt;
  std::tie(err, fmt) = check_and_parse_data_format(input);
  return fmt;
}

const CLI::Validator DataFormatValidator = CLI::Validator(
  validate_data_format,
  "Check DataFormat format: RD53[B/C][,opt]* with opt=id,eos,drop_tot,raw_hitmap"
  , "DataFormat Validator"
);

}
