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
#include <sstream>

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

template <itk::itkpix::endec::concepts::OutputCallback TCallback>
void call_enccore(EncCore<TCallback>& core, std::string cmd) {
    std::istringstream iss(cmd);
    std::string token;
    iss >> token;

    if (token == "initialize()") {
        core.initialize();
        // printf("initialize()\n");
    }
    else if (token == "finalize()") {
        core.finalize();
        // printf("finalize()\n");
    }
    else if (token.rfind("evt_init", 0) == 0) {
        uint8_t tag;
        sscanf(cmd.c_str(), "evt_init(%hhu)", &tag);
        core.evt_init(tag);
        // printf("evt_init(%hhu)\n", tag);
    }
    else if (token.rfind("evt_next", 0) == 0) {
        uint8_t tag;
        sscanf(cmd.c_str(), "evt_next(%hhu)", &tag);
        core.evt_next(tag);
        // printf("evt_next(%hhu)\n", tag);
    }
    else if (token.rfind("evt_done", 0) == 0) {
        core.evt_done();
        // printf("evt_done()\n");
    }
    else if (token.rfind("add_hit", 0) == 0) {
        uint16_t col, row, tot;
        sscanf(cmd.c_str(), "add_hit(%hu,%hu,%hu)", &col, &row, &tot);
        core.add_hit(col, row, tot);
        // printf("add_hit(%hu,%hu,%hu)\n", col, row, tot);
    }
    else if (token.rfind("add_hmap", 0) == 0) {
        uint8_t qcol, qrow;
        uint16_t hmap;
        uint64_t tots;
        sscanf(cmd.c_str(), "add_hmap(%hhu,%hhu,%hu,%lu)", &qcol, &qrow, &hmap, &tots);
        core.add_hmap(qcol, qrow, hmap, tots);
        // printf("add_hmap(%hhu,%hhu,%hu,%lu)\n", qcol, qrow, hmap, tots);
    }
    else if (token.rfind("add_qcore", 0) == 0) {
        uint8_t qcol, qrow;
        uint64_t qtot;
        sscanf(cmd.c_str(), "add_qcore(%hhu,%hhu,%lu)", &qcol, &qrow, &qtot);
        core.add_qcore(qcol, qrow, qtot);
        // printf("add_qcore(%hhu,%hhu,%lu)\n", qcol, qrow, qtot);
    }
    else {
        throw std::invalid_argument("Unknown command: " + cmd);
    }
}

template <itk::itkpix::endec::concepts::EventCallback TCallback>
void call_deccore(DecCore<TCallback>& core, std::string cmd) {
    std::istringstream iss(cmd);
    std::string token;
    iss >> token;

    if (token == "initialize()") {
        core.initialize();
    }
    else if (token == "finalize()") {
        core.finalize();
    }
    // decode({a,b,c})
    else if (token.rfind("decode({", 0) == 0) {
        std::vector<uint64_t> data_vec;
        size_t start = cmd.find('{') + 1;
        size_t end = cmd.find('}');
        std::string data_str = cmd.substr(start, end - start);
        std::istringstream data_stream(data_str);
        std::string data_token;
        while (std::getline(data_stream, data_token, ',')) {
            uint64_t data;
            sscanf(data_token.c_str(), "%016lx", &data);
            data_vec.push_back(data);
        }
        core.decode(data_vec);
    }
    // decode(a)
    else if (token.rfind("decode(", 0) == 0) {
        uint64_t data;
        sscanf(cmd.c_str(), "decode(%016lx)", &data);
        core.decode(data);
    }
    else {
        throw std::invalid_argument("Unknown command: " + cmd);
    }
}

void save_hitmap_calls(HitMap& map, std::string file, int tag=0);

}
