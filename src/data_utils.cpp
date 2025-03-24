#include "itkpix-endec/data_utils.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/ItkChip.hpp"

#include <algorithm>
#include <cassert>
#include <sstream>
#include <fstream>
#include <iostream>

namespace itksw::itkpix::endec {

using EventError = itk::itkpix::endec::EventError;
using OutputError = itk::itkpix::endec::OutputError;
using Options = itk::itkpix::endec::Options;

// CLI Options parsing functions from StackOverflow....
char* get_cmd_option(char ** begin, char ** end, const std::string& option) {
    char ** itr = std::find(begin, end, option);
    if (itr != end && ++itr != end)
    {
        return *itr;
    }
    return 0;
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
            return std::optional<bool>(true);
        }
        else {
            return std::optional<bool>(false);
        }
    }
    return std::optional<bool>();
}

std::string bool_to_string(bool b) {
    return b ? "true" : "false";
}

Options parse_options(char** argv, int argc) {
    Options opt{};
    char** end = argv + argc;
    auto en_chip_id = get_bool_option(argv, end, "--en_chip_id");
    if (en_chip_id.has_value()) opt.en_chip_id = en_chip_id.value();
    auto en_l1id = get_bool_option(argv, end, "--en_l1id");
    if (en_l1id.has_value()) opt.en_l1id = en_l1id.value();
    auto en_bcid = get_bool_option(argv, end, "--en_bcid");
    if (en_bcid.has_value()) opt.en_bcid = en_bcid.value();
    auto en_crc = get_bool_option(argv, end, "--en_crc");
    if (en_crc.has_value()) opt.en_crc = en_crc.value();
    auto en_eos = get_bool_option(argv, end, "--en_eos");
    if (en_eos.has_value()) opt.en_eos = en_eos.value();
    auto drop_tot = get_bool_option(argv, end, "--drop_tot");
    if (drop_tot.has_value()) opt.drop_tot = drop_tot.value();
    auto raw_hitmap = get_bool_option(argv, end, "--raw_hitmap");
    if (raw_hitmap.has_value()) opt.raw_hitmap = raw_hitmap.value();
    return opt;
}

void print_parse_options_help(std::ostream& out) {
    Options default_opts{};
    out << "\t--en_chip_id <true/false> (default "
        << bool_to_string(default_opts.en_chip_id) << ")" << std::endl;
    out << "\t--en_l1id <true/false> (default "
        << bool_to_string(default_opts.en_l1id) << ")" << std::endl;
    out << "\t--en_bcid <true/false> (default "
        << bool_to_string(default_opts.en_bcid) << ")" << std::endl;
    out << "\t--en_crc <true/false> (default "
        << bool_to_string(default_opts.en_crc) << ")" << std::endl;
    out << "\t--en_eos <true/false> (default "
        << bool_to_string(default_opts.en_eos) << ")" << std::endl;
    out << "\t--drop_tot <true/false> (default "
        << bool_to_string(default_opts.drop_tot) << ")" << std::endl;
    out << "\t--raw_hitmap <true/false> (default "
        << bool_to_string(default_opts.raw_hitmap) << ")" << std::endl;
}

EncoderOptions parse_enc_options(char** argv, int argc) {
    EncoderOptions opt;
    char** end = argv + argc;
    auto enable_tag = get_bool_option(argv, end, "--enable_tag");
    if (enable_tag.has_value()) opt.enable_tag = enable_tag.value();
    auto rd53b_not_rd53c = get_bool_option(argv, end, "--rd53b_not_rd53c");
    if (rd53b_not_rd53c.has_value()) opt.rd53b_not_rd53c = rd53b_not_rd53c.value();
    char* chip_id_str = get_cmd_option(argv, end, "--chip_id");
    if (chip_id_str) {
        opt.chip_id = static_cast<uint8_t>(std::stoi(chip_id_str));
    }
    return opt;
}

void print_parse_enc_options_help(std::ostream& out) {
    EncoderOptions default_opts{};
    out << "\t--enable_tag <true/false> (default "
        << bool_to_string(default_opts.enable_tag) << ")" << std::endl;
    out << "\t--rd53b_not_rd53c <true/false> (default "
        << bool_to_string(default_opts.rd53b_not_rd53c) << ")" << std::endl;
    out << "\t--chip_id <int> (default "
        << (int) default_opts.chip_id << ")" << std::endl;
}

std::string options_to_string(Options& opt) {
    std::string result = "Options{";
    result += "en_chip_id=" + bool_to_string(opt.en_chip_id) + ",";
    result += "en_l1id=" + bool_to_string(opt.en_l1id) + ",";
    result += "en_bcid=" + bool_to_string(opt.en_bcid) + ",";
    result += "en_crc=" + bool_to_string(opt.en_crc) + ",";
    result += "en_eos=" + bool_to_string(opt.en_eos) + ",";
    result += "drop_tot=" + bool_to_string(opt.drop_tot) + ",";
    result += "raw_hitmap=" + bool_to_string(opt.raw_hitmap) + "}";
    return result;
}

std::string out_error_to_string(OutputError& err) {
    std::string result = "OutputError{code=";
    switch (err.code) {
        case OutputError::UNDEFINED: result += "UNDEFINED"; break;
        case OutputError::QCOL_RANGE_ERROR: result += "QCOL_RANGE_ERROR"; break;
        case OutputError::QROW_RANGE_ERROR: result += "QROW_RANGE_ERROR"; break;
        case OutputError::QROW_ORDER_ERROR: result += "QROW_ORDER_ERROR"; break;
        case OutputError::WRONG_STATE_ERROR: result += "WRONG_STATE_ERROR"; break;
        case OutputError::TOT_NOHIT_ERROR: result += "TOT_NOHIT_ERROR"; break;
        default: result += "UNKNOWN"; break;
    }
    result += ",qcol=" + std::to_string(err.qcol);
    result += ",qrow=" + std::to_string(err.qrow);
    result += "}";
    return result;
}

std::string evt_error_to_string(EventError& evt) {
    std::string result = "EventError{code=";
    switch (evt.code) {
        case EventError::UNDEFINED: result += "UNDEFINED"; break;
        case EventError::DROPPED_FRAMES: result += "DROPPED_FRAMES"; break;
        case EventError::NO_ZERO_CCOL: result += "NO_ZERO_CCOL"; break;
        case EventError::TRUNCATED_STREAM: result += "TRUNCATED_STREAM"; break;
        case EventError::QCOL_RANGE_ERROR: result += "QCOL_RANGE_ERROR"; break;
        case EventError::QROW_RANGE_ERROR: result += "QROW_RANGE_ERROR"; break;
        case EventError::QROW_NOT_ASSIGNED: result += "QROW_NOT_ASSIGNED"; break;
        case EventError::QROW_ORDER_ERROR: result += "QROW_ORDER_ERROR"; break;
        case EventError::WRONG_STATE_ERROR: result += "WRONG_STATE_ERROR"; break;
        case EventError::DATA_AFTER_EOS: result += "DATA_AFTER_EOS"; break;
        case EventError::TOT_NOHIT_ERROR: result += "TOT_NOHIT_ERROR"; break;
        default: result += "UNKNOWN"; break;
    }
    result += ",qcol=" + std::to_string(evt.qcol);
    result += ",qrow=" + std::to_string(evt.qrow);
    result += "}";
    return result;
}

void call_enccore(EncCore& core, std::string cmd) {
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

void call_deccore(DecCore& core, std::string cmd) {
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

void save_hitmap_calls(HitMap& map, std::string file_path, int tag) {
    std::ofstream file;
    file.open(file_path);
    file << "initialize()" << std::endl;
    file << "evt_init(" << tag << ")" << std::endl;
    ItkChip::iterate_by_q_core([&] (int col, int row) {
        if (map(col, row) != ZERO_TOT) {
            file << "add_hit(" << col << "," << row << "," << map(col, row) << ")" << std::endl;
        }
    });
    file << "evt_done()" << std::endl;
    file << "finalize()" << std::endl;
    file.close();
}

}