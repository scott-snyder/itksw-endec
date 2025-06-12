#pragma once

#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/Event.hpp"
#include "itkpix-endec/ServiceFrame.hpp"
#include "itkpix-endec/DataFormat.hpp"

#include <string>
#include <vector>
#include <iostream>
#include <span>
#include <optional>

namespace itksw::itkpix::endec {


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

enum class ChipEventType {
    Service, Event
};

struct ChipEvent { // Event or Service frame
    ChipEventType type;
    std::variant<ServiceFrame, Event> data;

    static ChipEvent service(const ServiceFrame& service) {
        return ChipEvent {
            .type=ChipEventType::Service,
            .data=service
        };
    } 

    static ChipEvent event(const Event& evt) {
        return ChipEvent {
            .type=ChipEventType::Event,
            .data=evt
        };
    } 
};

// I'd like to keep this header C++20 compatible,
// so we can't use std::expected
class JSONResult final {
public:
    JSONResult() : success_(true) {}
    explicit JSONResult(std::string& error) : success_(false), error_msg_(error) {}
    explicit JSONResult(std::string&& error) : success_(false), error_msg_(std::move(error)) {}

    std::string error_msg() const { return error_msg_; }
    bool success() const { return success_; }

    // To be able to use it like so: if (json_result) {ok} else {error}
    explicit operator bool() const {
        return success_;
    }
private:
    bool success_;
    std::string error_msg_; // only if indicated by success
};

static const std::string FILETYPE_FORMAT = "Format";
static const std::string FILETYPE_HITMAPS = "Hitmaps";
static const std::string FILETYPE_EVENTS = "Events";
static const std::string FILETYPE_DATA_FRAMES = "DataFrames";
static const std::string FILETYPE_CHIP_FRAMES = "ChipFrames";
static const std::string FILETYPE_CHIP_EVENTS = "ChipEvents";
using JSONFileType = std::string; // File type described by string, not e.g. enum

// For the JSONReader/JSONWriter
template <typename T>
struct always_false : std::false_type {};

// Manages writing to a JSON lines stream
// Originally these were static functions,
// but it's easier to do error handling like this
class JSONWriter final {
public:
    explicit JSONWriter(std::ostream& out);

    void write_filetype(const JSONFileType& type);
    void write_format(const DataFormat& format);
    void write_hitvec(const HitVec& hitvec);
    void write_hitvecs(const std::span<const HitVec>& hitvecs);
    void write_hitmap(const HitMap& hitmap);
    void write_hitmaps(const std::span<const HitMap>& hitmaps);
    void write_data_frame(uint64_t frame);
    void write_data_frames(const std::span<const uint64_t>& frames);
    void write_chip_frame(const ChipFrame& frame);
    void write_chip_frames(const std::span<const ChipFrame>& frames);
    void write_service_frame(const ServiceFrame& service);
    void write_chip_event(const ChipEvent& evt);
    void write_event(const Event& evt);

    bool has_errors() const;
    const std::vector<JSONResult>& errors();
    void clear_errors();
    void print_errors(std::ostream& out, std::string context="");

    template <typename T>
    JSONWriter& operator<<(const T& value) {
        if constexpr (std::is_same_v<T, JSONFileType>) {
            write_filetype(value);
        } else if constexpr (std::is_same_v<T, DataFormat>) {
            write_format(value);
        } else if constexpr (std::is_same_v<T, HitVec>) {
            write_hitvec(value);
        } else if constexpr (std::is_same_v<T, std::span<HitVec>>) {
            write_hitvecs(value);
        } else if constexpr (std::is_same_v<T, std::vector<HitVec>>) {
            auto span = std::span{value.data(), value.size()};
            write_hitvecs(span);
        } else if constexpr (std::is_same_v<T, HitMap>) {
            write_hitmap(value);
        } else if constexpr (std::is_same_v<T, std::span<HitMap>>) {
            write_hitmaps(value);
        } else if constexpr (std::is_same_v<T, std::vector<HitMap>>) {
            auto span = std::span{value.data(), value.size()};
            write_hitmaps(span);
        } else if constexpr (std::is_same_v<T, uint64_t>) {
            write_data_frame(value);
        } else if constexpr (std::is_same_v<T, std::span<uint64_t>>) {
            write_data_frames(value);
        } else if constexpr (std::is_same_v<T, std::vector<uint64_t>>) {
            auto span = std::span{value.data(), value.size()};
            write_data_frames(span);
        } else if constexpr (std::is_same_v<T, ChipFrame>) {
            write_chip_frame(value);
        } else if constexpr (std::is_same_v<T, std::span<ChipFrame>>) {
            write_chip_frames(value);
        } else if constexpr (std::is_same_v<T, std::vector<ChipFrame>>) {
            auto span = std::span{value.data(), value.size()};
            write_chip_frames(span);
        } else if constexpr (std::is_same_v<T, ServiceFrame>) {
            write_service_frame(value);
        } else if constexpr (std::is_same_v<T, ChipEvent>) {
            write_chip_event(value);
        } else if constexpr (std::is_same_v<T, Event>) {
            write_event(value);
        } else {
            static_assert(always_false<T>::value, "Unsupported type for JSONWriter << operator");
        }
        return *this;
    }

private:
    void process_result(JSONResult&& result);
    std::ostream& out_;
    std::vector<JSONResult> errors_;
};

class JSONReader final {
public:
    explicit JSONReader(std::istream& in);

    // int functions return count
    bool read_filetype(JSONFileType& filetype_out);
    bool read_format(DataFormat& format_out);
    bool read_hitvec(HitVec& hitvec_out);
    int read_hitvecs(std::vector<HitVec>& hitvecs_out);
    bool read_hitmap(HitMap& hitmap_out);
    int read_hitmaps(std::vector<HitMap>& hitmaps_out);
    bool read_data_frame(uint64_t& frame_out);
    int read_data_frames(std::vector<uint64_t>& frames_out);
    bool read_chip_frame(ChipFrame& frame_out);
    int read_chip_frames(std::vector<ChipFrame>& frames_out);
    bool read_event(Event& evt_out);

    bool has_errors() const;
    const std::vector<JSONResult>& errors();
    void clear_errors();
    void print_errors(std::ostream& out, std::string context="");

    template <typename T>
    JSONReader& operator>>(T& value) {
        bool bool_result = true;
        int int_result = 1;
        if constexpr (std::is_same_v<T, JSONFileType>) {
            bool_result = read_filetype(value);
        } else if constexpr (std::is_same_v<T, DataFormat>) {
            bool_result = read_format(value);
        } else if constexpr (std::is_same_v<T, HitVec>) {
            bool_result = read_hitvec(value);
        } else if constexpr (std::is_same_v<T, std::vector<HitVec>>) {
            int_result = read_hitvecs(value);
        } else if constexpr (std::is_same_v<T, HitMap>) {
            bool_result = read_hitmap(value);
        } else if constexpr (std::is_same_v<T, std::vector<HitMap>>) {
            int_result = read_hitmaps(value);
        } else if constexpr (std::is_same_v<T, uint64_t>) {
            bool_result = read_data_frame(value);
        } else if constexpr (std::is_same_v<T, std::vector<uint64_t>>) {
            int_result = read_data_frames(value);
        } else if constexpr (std::is_same_v<T, ChipFrame>) {
            bool_result = read_chip_frame(value);
        } else if constexpr (std::is_same_v<T, std::vector<ChipFrame>>) {
            int_result = read_chip_frames(value);
        } else if constexpr (std::is_same_v<T, Event>) {
            bool_result = read_event(value);
        } else {
            static_assert(always_false<T>::value, "Unsupported type for JSONReader >> operator");
        }
        if (!bool_result || int_result == 0) {
            errors_.emplace_back("stream (>>) read error");
        }
        return *this;
    }
private:
    bool process_result(std::optional<JSONResult>&& result);

    std::istream& in_;
    std::vector<JSONResult> errors_;
};

// For easy use, writes errors to stderr
std::optional<DataFormat> read_format_file(const std::string& filepath);

struct JSONFileHandle {
    JSONFileType type;
    std::unique_ptr<std::istream> stream;
    std::unique_ptr<JSONReader> reader;
};

// Utility function for the utilities:
// Opens the filepath, or if it is empty std::cin,
// and constructs a reader from it.
// The filetype of that JSONL file is also checked.
std::optional<JSONFileHandle> open_file_or_stdin
    ( const std::string& maybe_filepath
    , const std::vector<JSONFileType>&& allowed_filetypes
    );

}
