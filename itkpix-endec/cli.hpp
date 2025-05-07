#pragma once

#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <iostream>
#include <sstream>

namespace itksw::itkpix::endec {

char* get_cmd_option(char** begin, char** end, const std::string& option);
std::optional<bool> get_bool_option(char** begin, char** end, const std::string& option);
bool cmd_option_exists(char** begin, char** end, const std::string& option);

}
