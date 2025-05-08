#include "itkpix-endec/cli.hpp"

#include <cassert>

namespace itksw::itkpix::endec {

char* get_cmd_option(char ** begin, char ** end, const std::string& option) {
    char ** itr = std::find(begin, end, option);
    if (itr != end && ++itr != end)
    {
        return *itr;
    }
    return nullptr;
}

bool cmd_option_exists(char** begin, char** end, const std::string& option) {
    return std::find(begin, end, option) != end;
}

std::optional<bool> get_bool_option
    (char** begin, char** end, const std::string& option) {
    char* opt_cstr = get_cmd_option(begin, end, option);
    if (opt_cstr) {
        std::string opt_str(opt_cstr);
        assert(opt_str == "true" || opt_str == "false");
        if (opt_str == "true") {
            return {true};
        }
        else {
            return {false};
        }
    }
    return {};
}

}
