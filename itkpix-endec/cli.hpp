#pragma once

#include "itkpix-endec/interface/endec.hpp"

#include <optional>
#include <string>

namespace itksw::itkpix::endec {

char* get_cmd_option(char** begin, char** end, const std::string& option);
std::optional<bool> get_bool_option(char** begin, char** end, const std::string& option);
bool cmd_option_exists(char** begin, char** end, const std::string& option);

}
