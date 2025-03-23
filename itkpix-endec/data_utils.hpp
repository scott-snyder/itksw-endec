#pragma once

#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <tuple>
#include <cstdint>
#include <optional>
#include <string>
#include <iostream>

namespace itksw::itkpix::endec {

char* get_cmd_option(char** begin, char** end, const std::string& option);
std::optional<bool> get_bool_option(char** begin, char** end, const std::string& option);
bool cmd_option_exists(char** begin, char** end, const std::string& option);

itk::itkpix::endec::Options parse_options(char** argv, int argc);
void print_parse_options_help(std::ostream& out);
EncoderOptions parse_enc_options(char** argv, int argc);
void print_parse_enc_options_help(std::ostream& out);

std::string options_to_string(itk::itkpix::endec::Options& opt);
std::string out_error_to_string(itk::itkpix::endec::OutputError& err);
std::string evt_error_to_string(itk::itkpix::endec::EventError& evt);

void call_enccore(EncCore& core, std::string cmd);
void call_deccore(DecCore& core, std::string cmd);

// void save_hitmap_calls(HitMap& map, std::string& file);
// void read_hitmap_calls(HitMap& map, std::string& file);

}