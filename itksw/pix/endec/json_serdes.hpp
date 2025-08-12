#pragma once

#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/Event.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"
#include "itksw/pix/endec/DataFormat.hpp"

#include <string>
#include <vector>
#include <iostream>
#include <span>
#include <optional>

namespace itksw::pix::endec {

/**
 * @brief Stores an Aurora protocol frame (2 bit header information + 64 bit content)
 */
struct ChipFrame {
    /**
     * @brief Is the Aurora frame a service frame (value 2 for the header)
     */
    bool is_service;
    /**
     * @brief Data within the Aurora frame.
     */
    uint64_t frame;

    /**
     * @brief Construct a new service frame (header of 2)
     * 
     * @param frame The content of the frame
     * @return ChipFrame The new service frame
     */
    static ChipFrame service(uint64_t frame) {
        return ChipFrame{true, frame};
    }

    /**
     * @brief Construct a new data frame (header of 1)
     * 
     * @param frame The content of the frame
     * @return ChipFrame The new data frame
     */
    static ChipFrame data(uint64_t frame) {
        return ChipFrame{false, frame};
    }

    /**
     * @brief Check equality to another ChipFrame
     * 
     * @param other The other ChipFrame
     * @return true They are equal
     * @return false They are not equal
     */
    bool operator==(const ChipFrame& other) const = default;
};

/**
 * @brief Define the type of a ChipEvent
 */
enum class ChipEventType {
    /**
     * @brief Any non-hitdata information
     */
    Service,
    /**
     * @brief An ITkPix event (tag + hitdata)
     */
    Event
};

/**
 * @brief Defines the different types of output the ITkPix can have (service and hit data).
 */
struct ChipEvent { // Event or Service frame
    /**
     * @brief The type (service vs. hit data)
     */
    ChipEventType type;
    /**
     * @brief The decoded data
     */
    std::variant<ServiceFrame, Event> data;

    /**
     * @brief Construct a new service event
     * 
     * @param service The underlying information
     * @return ChipEvent The new service event
     */
    static ChipEvent service(const ServiceFrame& service) {
        return ChipEvent {
            .type=ChipEventType::Service,
            .data=service
        };
    } 

    /**
     * @brief Construct a new event
     * 
     * @param evt The underlying information (tag + hit data)
     * @return ChipEvent The new service event
     */
    static ChipEvent event(const Event& evt) {
        return ChipEvent {
            .type=ChipEventType::Event,
            .data=evt
        };
    } 
};

/**
 * @brief A class that either stores a JSON error or the absence of an error
 * 
 * This header should be kept C++20 compatible, so we can't use std::expected.
 */
class JSONResult final {
public:
    /**
     * @brief Construct a new JSONResult object that signals the absence of an error
     */
    JSONResult() : success_(true) {}
    /**
     * @brief Construct a new JSONResult object that signals an error
     * 
     * @param error The error message
     */
    explicit JSONResult(std::string& error) : success_(false), error_msg_(error) {}
    /**
     * @brief Construct a new JSONResult object that signals an error
     * 
     * @param error The error message
     */
    explicit JSONResult(std::string&& error) : success_(false), error_msg_(std::move(error)) {}

    /**
     * @brief Get the error message
     * 
     * @return std::string The error message
     */
    std::string error_msg() const { return error_msg_; }
    /**
     * @brief Check if the JSONResult marks a success
     * 
     * @return Returns whether this object stores a success
     */
    bool success() const { return success_; }

    /**
     * @brief Convert to boolean (success means true)
     *
     * To be able to use it like so: if (json_result) {ok} else {error}
     * 
     * @return true The JSONResult was a success
     * @return false The JSONResult had an error
     */
    explicit operator bool() const {
        return success_;
    }
private:
    bool success_;
    std::string error_msg_; // only if indicated by success
};

/**
 * @brief Filetype code to be used for storing the ITkPix output format
 */
static const std::string FILETYPE_FORMAT = "Format";
/**
 * @brief Filetype code to be used for storing ITkPix hitmaps
 */
static const std::string FILETYPE_HITMAPS = "Hitmaps";
/**
 * @brief Filetype code to be used for storing ITkPix events
 */
static const std::string FILETYPE_EVENTS = "Events";
/**
 * @brief Filetype code to be used for storing ITkPix data frames (hit data only)
 */
static const std::string FILETYPE_DATA_FRAMES = "DataFrames";
/**
 * @brief Filetype code to be used for storing ITkPix chip frames (hit data and service data)
 */
static const std::string FILETYPE_CHIP_FRAMES = "ChipFrames";
/**
 * @brief Filetype code to be used for storing ITkPix chip events (decoded ChipFrames)
 */
static const std::string FILETYPE_CHIP_EVENTS = "ChipEvents";
/**
 * @brief Type of the 'filetype' field in the meta JSON object
 */
using JSONFileType = std::string; // File type described by string, not e.g. enum

/**
 * @brief Define a type to be used when always asserting to false (for compilation warnings/errors)
 *
 * For the JSONReader/JSONWriter
 * 
 * @tparam T 
 */
template <typename T>
struct always_false : std::false_type {};


/**
 * @brief Class for creating a JSON-lines serialized stream out of endec classes
 *
 * Manages writing to a JSON lines stream
 * Originally these were static functions,
 * but it's easier to do error handling like this
 */
class JSONWriter final {
public:
    /**
     * @brief Construct a new JSONWriter object
     * 
     * @param out The output stream the result is written to
     */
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

    /**
     * @brief Check if errors occured during writing.
     * 
     * @return true Errors occured during writing
     * @return false No errors occured during writing
     */
    bool has_errors() const;

    /**
     * @brief Get a list of errors that occured during writing.
     * 
     * @return const std::vector<JSONResult>& The list of errors that occured
     */
    const std::vector<JSONResult>& errors();

    /**
     * @brief Clear the error status
     */
    void clear_errors();

    /**
     * @brief Print errors to the given stream
     * 
     * @param out The stream to write the information to
     * @param context Some additional information to be printed for context
     */
    void print_errors(std::ostream& out, std::string context="");

    /**
     * @brief Operator to enable using the JSONWriter like std::cout (using a chain of writer << obj1 << obj2 ...)
     * 
     * @tparam T A type serializable by the JSONWriter (if not, throws an error at compile time)
     * @param value The value to be serialized
     * @return JSONWriter& A handle to the writer
     */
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

/**
 * @brief Class for reading endec classes from a JSON-lines serialized stream
 */
class JSONReader final {
public:
    /**
     * @brief Construct a new JSONReader object
     * 
     * @param in The input stream to be parsed
     */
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

    /**
     * @brief Check if errors occured during reading.
     * 
     * @return true Errors occured during reading
     * @return false No errors occured during reading
     */
    bool has_errors() const;

    /**
     * @brief Get a list of errors that occured during reading.
     * 
     * @return const std::vector<JSONResult>& The list of errors that occured
     */
    const std::vector<JSONResult>& errors();

    /**
     * @brief Clear the error status
     */
    void clear_errors();

    /**
     * @brief Print errors to the given stream
     * 
     * @param out The stream to write the information to
     * @param context Some additional information to be printed for context
     */
    void print_errors(std::ostream& out, std::string context="");

    /**
     * @brief Operator to enable using the JSONWriter like std::cin (using a chain of reader >> obj1 >> obj2 ...)
     * 
     * @tparam T A type serializable by the JSONReader (if not, throws an error at compile time)
     * @param value The reference to put the serialized value to
     * @return JSONReader& A handle to the reader
     */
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

/**
 * @brief Convenience function to read a format file, writes errors to stderr
 * 
 * @param filepath The file path of the format file
 * @return std::optional<DataFormat> The format file, or nothing if it couldn't be read
 */
std::optional<DataFormat> read_format_file(const std::string& filepath);

/**
 * @brief An opened file/stream that is being serialized
 */
struct JSONFileHandle {
    /**
     * @brief Type of the file/stream
     */
    JSONFileType type;
    /**
     * @brief The stream
     */
    std::unique_ptr<std::istream> stream;
    /**
     * @brief The reader on the stream
     */
    std::unique_ptr<JSONReader> reader;
};

// Utility function for the utilities:
// Opens the filepath, or if it is empty std::cin,
// and constructs a reader from it.
// The filetype of that JSONL file is also checked.
/**
 * @brief Convenience function for creating a JSONFileHandle from a file or std::cin
 * 
 * @param maybe_filepath The file path. Set to empty string to take cin instead
 * @param allowed_filetypes Check the stream for these file types, otherwise don't open
 * @return std::optional<JSONFileHandle> The resulting handle, or nothing if there was an error or the types did not match
 */
std::optional<JSONFileHandle> open_file_or_stdin
    ( const std::string& maybe_filepath
    , const std::vector<JSONFileType>&& allowed_filetypes
    );

}
