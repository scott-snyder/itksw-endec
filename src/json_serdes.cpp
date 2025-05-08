#include "glaze/glaze.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <fstream>
#include <sstream>

// Declare glaze meta to specify how objects are serialized

// ChipType
template <>
struct glz::meta<itksw::itkpix::endec::ChipType> {
    using enum itksw::itkpix::endec::ChipType;
    static constexpr auto value
        = enumerate(RD53B, RD53C);
};

// DataType
template <>
struct glz::meta<itksw::itkpix::endec::DataType> {
    using enum itksw::itkpix::endec::DataType;
    static constexpr auto value = enumerate(
        Format, Hitmaps, DataFrames, ChipFrames
    );
};

// Hit
template <>
struct glz::meta<itksw::itkpix::endec::Hit> {
    using T = itksw::itkpix::endec::Hit;
    static constexpr auto value = array(&T::col, &T::row, &T::tot);
};

// HitVec
template <>
struct glz::meta<itksw::itkpix::endec::HitVec> {
    static constexpr auto value = &itksw::itkpix::endec::HitVec::hits;
};

// uint64_t
namespace glz
{
   template <>
   struct from<JSON, uint64_t>
   {
      template <auto Opts>
      static void op(uint64_t& value, auto&&... args) {
         // Read
         std::string buf;
         parse<JSON>::op<Opts>(buf, std::forward<decltype(args)>(args)...);

         // Convert from hex
         std::stringstream ss(buf);
         ss >> std::hex >> value;
      }
   };

   template <>
   struct to<JSON, uint64_t>
   {
      template <auto Opts>
      static void op(const uint64_t value, auto&&... args) noexcept {
         // Convert to hex
         std::stringstream ss;
         ss << std::hex << std::setw(16) << std::setfill('0') << value;
         
         // Write
         serialize<JSON>::op<Opts>(ss.str(), std::forward<decltype(args)>(args)...);
      }
   };
}

// ChipFrame
namespace glz
{
   template <>
   struct from<JSON, itksw::itkpix::endec::ChipFrame>
   {
      template <auto Opts>
      static void op(itksw::itkpix::endec::ChipFrame& value, auto&&... args) {
         // Read
         std::string buf;
         parse<JSON>::op<Opts>(buf, std::forward<decltype(args)>(args)...);

         // Convert from hex
         if (buf.size() != 17) {
             throw std::runtime_error("ChipFrame does not have 17 hex digits");
         }
         if (buf[0] != '1' and buf[0] != '2') {
             throw std::runtime_error("ChipFrame does not start with 1 or 2");
         }
         value.is_service = (buf[0] == '2');
         std::stringstream ss(buf.substr(1));
         ss >> std::hex >> value.frame;
      }
   };

   template <>
   struct to<JSON, itksw::itkpix::endec::ChipFrame>
   {
      template <auto Opts>
      static void op(const itksw::itkpix::endec::ChipFrame value, auto&&... args) noexcept {
         // Convert to hex
         std::stringstream ss;
         ss << (value.is_service ? "2" : "1")
             << std::hex << std::setw(16) << std::setfill('0') << value.frame;
         
         // Write
         serialize<JSON>::op<Opts>(ss.str(), std::forward<decltype(args)>(args)...);
      }
   };
}

// Now begin the actual serialization code

namespace itksw::itkpix::endec {

const int DATAFORMAT_VERSION = 1;

struct DataHeader {
    int version;
    JSONFileType type;
};

// Interfacing to glaze for reading/writing single object to/from string

template <typename T>
JSONResult write_json_str(const T& obj, std::string& str_out) {
    std::string json;
    auto err = glz::write_json(obj, json);
    if (err) {
        return JSONResult(glz::format_error(err, json));
    }
    else {
        str_out = json;
        return {};
    }
}

template <typename T>
JSONResult read_json_str(const std::string& in, T& obj_out) {
    glz::expected<T, glz::error_ctx> maybe_val = glz::read_json<T>(in);
    if (maybe_val) {
        obj_out = maybe_val.value();
        return JSONResult();
    }
    else {
        return JSONResult(glz::format_error(maybe_val, in));
    }
}

// Reading/writing single objects

template <typename T>
JSONResult write_object(std::ostream& out, const T& obj) {
    std::string buffer;
    auto result = write_json_str(obj, buffer);
    if (result) {
        out << buffer << std::endl;
    }
    return result;
}

// return empty optional if out of lines, otherwise the parsed result
template <typename T>
std::optional<JSONResult> read_object(std::istream& in, T& obj_out) {
    std::string line;
    if (std::getline(in, line)) {
        return read_json_str<T>(line, obj_out);
    }
    else {
        return {};
    }
}

// JSON Writer

JSONWriter::JSONWriter(std::ostream& out) : errors_(), out_(out)
    {}

void JSONWriter::process_result(JSONResult&& result) {
    if (!result) {
        errors_.emplace_back(result);
    }
}

void JSONWriter::write_filetype(const JSONFileType& type) {
    DataHeader header{.version=DATAFORMAT_VERSION, .type=type};
    process_result(write_object<DataHeader>(out_, header));
}

void JSONWriter::write_format(const DataFormat& format) {
    process_result(write_object<DataFormat>(out_, format));
}

void JSONWriter::write_hitvec(const HitVec& hitvec) {
    process_result(write_object<HitVec>(out_, hitvec));
}

void JSONWriter::write_hitvecs(const std::span<const HitVec>& hitvecs) {
    for (auto& vec : hitvecs) write_hitvec(vec);
}

void JSONWriter::write_hitmap(const HitMap& hitmap) {
    HitVec vec(hitmap);
    process_result(write_object<HitVec>(out_, vec));
}

void JSONWriter::write_hitmaps(const std::span<const HitMap>& hitmaps) {
    for (auto& map : hitmaps) write_hitmap(map);
}

void JSONWriter::write_data_frame(const uint64_t frame) {
    process_result(write_object<uint64_t>(out_, frame));
}

void JSONWriter::write_data_frames(const std::span<const uint64_t>& frames) {
    for (auto& frame : frames) write_data_frame(frame);
}

void JSONWriter::write_chip_frame(const ChipFrame& frame) {
    process_result(write_object<ChipFrame>(out_, frame));
}

void JSONWriter::write_chip_frames(const std::span<const ChipFrame>& frames) {
    for (auto& frame : frames) write_chip_frame(frame);
}

bool JSONWriter::has_errors() const {
    return errors_.size() > 0;
}

void JSONWriter::clear_errors() {
    errors_.clear();
}

const std::vector<JSONResult>& JSONWriter::errors() {
    return errors_;
}

void JSONWriter::print_errors(std::ostream& out, std::string context) {
    for (auto& err : errors_) {
        if (context.empty()) {
            out << "JSON writer error: ";
        }
        else {
            out << "JSON writer error in '" << context << "': ";
        }
        out << err.error_msg << std::endl;
    }
}

// JSON Reader

JSONReader::JSONReader(std::istream& in) : in_(in) {}

bool JSONReader::read_filetype(JSONFileType& filetype_out) {
    DataHeader header;
    bool ok = process_result(read_object<DataHeader>(in_, header));
    if (!ok) {
        return false;
    }
    if (header.version != DATAFORMAT_VERSION) {
        errors_.push_back(JSONResult("version mismatch"));
        return false;
    }
    filetype_out = header.type;
    return true;
}

bool JSONReader::read_format(DataFormat& format_out) {
    return process_result(read_object<DataFormat>(in_, format_out));
}

bool JSONReader::read_hitvec(HitVec& hitvec_out) {
    return process_result(read_object<HitVec>(in_, hitvec_out));
}

int JSONReader::read_hitvecs(std::vector<HitVec>& hitvecs_out) {
    HitVec vec;
    int cnt = 0;
    while (read_hitvec(vec)) {
        hitvecs_out.push_back(vec);
        cnt ++;
    }
    return cnt;
}

bool JSONReader::read_hitmap(HitMap& hitmap_out) {
    HitVec vec;
    bool success = process_result(read_object<HitVec>(in_, vec));
    hitmap_out = HitMap(vec);
    return success;
}

int JSONReader::read_hitmaps(std::vector<HitMap>& hitmaps_out) {
    HitMap map;
    int cnt = 0;
    while (read_hitmap(map)) {
        hitmaps_out.push_back(map);
        cnt ++;
    }
    return cnt;
}

bool JSONReader::read_data_frame(uint64_t& frame_out) {
    return process_result(read_object<uint64_t>(in_, frame_out));
}

int JSONReader::read_data_frames(std::vector<uint64_t>& frames_out) {
    uint64_t frame;
    int cnt = 0;
    while (read_data_frame(frame)) {
        frames_out.push_back(frame);
        cnt ++;
    }
    return cnt;
}

bool JSONReader::read_chip_frame(ChipFrame& frame_out) {
    return process_result(read_object<ChipFrame>(in_, frame_out));
}

int JSONReader::read_chip_frames(std::vector<ChipFrame>& frames_out) {
    ChipFrame frame;
    int cnt = 0;
    while (read_chip_frame(frame)) {
        frames_out.push_back(frame);
        cnt ++;
    }
    return cnt;
}

bool JSONReader::has_errors() const {
    return errors_.size() > 0;
}

const std::vector<JSONResult>& JSONReader::errors() {
    return errors_;
}

void JSONReader::clear_errors() {
    errors_.clear();
}

bool JSONReader::process_result(std::optional<JSONResult>&& result) {
    if (result.has_value()) {
        if (result.value()) { // successful read
            return true;
        }
        else {
            errors_.emplace_back(result.value());
            return false;
        }
    }
    else { // could not read line
        // Return false but don't add error
        return false;
    }
}

void JSONReader::print_errors(std::ostream& out, std::string context) {
    for (auto& err : errors_) {
        if (context.empty()) {
            out << "JSON reader error: ";
        }
        else {
            out << "JSON reader error in '" << context << "': ";
        }
        out << err.error_msg << std::endl;
    }
}

}
