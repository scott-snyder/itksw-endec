#pragma once

#include "itkpix-endec/interface/options.hpp"
#include "itkpix-endec/interface/DataFmt.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/QCoreHit.hpp"
#include "itkpix-endec/Event.hpp"

#include <string>
#include <vector>
#include <expected>
#include <iostream>

namespace itksw::itkpix::endec {

struct DataFormat {
    ChipType chip_type = ChipType::RD53C;
    itk::itkpix::endec::Options options;
    bool includes_tag = true;
};

// struct EventInfo {
//     uint16_t tag;
//     std::optional<uint16_t> bcid;
//     std::optional<uint16_t> l1id;
// };

struct ChipFrame {
    bool is_service;
    uint64_t frame;

    static ChipFrame service(uint64_t frame) {
        return ChipFrame{true, frame};
    }

    static ChipFrame data(uint64_t frame) {
        return ChipFrame{false, frame};
    }

    bool operator==(const ChipFrame& other) const = default;
};

enum class DataType {
    Format, Hitmaps, DataFrames, ChipFrames
};

struct DataHeader {
    int version;
    DataType type;
};

// I'd like to keep this header C++20 compatible,
// so we can't use std::expected
struct JSONResult {
    bool success;
    std::string error_msg; // only if indicated by success

    JSONResult() : success(true), error_msg("") {}
    JSONResult(std::string& error) : success(false), error_msg(error) {}
    JSONResult(std::string&& error) : success(false), error_msg(std::move(error)) {}

    // To be able to use it like so: if (json_result) {ok} else {error}
    explicit operator bool() const {
        return success;
    }
};

JSONResult read_header(std::istream& in, DataHeader& header_out);

JSONResult write_format(std::ostream& out, const DataFormat& format);
JSONResult read_format(std::istream& in, DataFormat& format_out);

JSONResult write_hitvecs(std::ostream& out, const std::vector<HitVec>& hitvecs);
JSONResult read_hitvecs(std::istream& in, std::vector<HitVec>& hitvecs_out);

JSONResult write_hitmaps(std::ostream& out, const std::vector<HitMap>& hitmaps);
JSONResult read_hitmaps(std::istream& in, std::vector<HitMap>& hitmaps_out);

JSONResult write_data_frames
    (std::ostream& out
    , const DataFormat& format
    , const std::vector<uint64_t>& data_frames);
JSONResult append_data_frames
    (std::ostream& out
    , const std::vector<uint64_t>& data_frames);
JSONResult read_data_frames
    (std::istream& in
    , DataFormat& format_out
    , std::vector<uint64_t>& data_frames_out
    );

JSONResult write_chip_frames
    (std::ostream& out
    , const DataFormat& format
    , const std::vector<ChipFrame>& chip_frames
    );
JSONResult append_chip_frames
    (std::ostream& out
    , const std::vector<ChipFrame>& chip_frames);
JSONResult read_chip_frames
    (std::istream& in
    , DataFormat& format_out
    , std::vector<ChipFrame>& chip_frames_out
    );

}
