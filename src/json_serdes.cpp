#include "glaze/glaze.hpp"
#include "itkpix-endec/json_serdes.hpp"

#include <fstream>
#include <sstream>

// Declare temporary data types for reading some objects
// (Reading f.e. HitVec directly does not seem to be possible,
// probably because of the constructors)
namespace itksw::itkpix::endec {
    struct HitVecData {
        std::vector<Hit> hits;
    };
}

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

// HitVecData (our storage type internal to this class)
template <>
struct glz::meta<itksw::itkpix::endec::HitVecData> {
    static constexpr auto value = &itksw::itkpix::endec::HitVecData::hits;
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
    auto maybe_val = glz::read_json<T>(in);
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

JSONResult unwrap(std::optional<JSONResult> result) {
    return result.value_or(JSONResult("could not read line from input stream"));
}

// Reading/writing the header/meta information (internal)

JSONResult write_header(std::ostream& out, DataType type) {
    DataHeader header{.version = DATAFORMAT_VERSION, .type = type};
    return write_object<DataHeader>(out, header);
}

JSONResult check_header(std::istream& in, DataType expected_type) {
    DataHeader header;
    JSONResult result = unwrap(read_object<DataHeader>(in, header));
    if (result) {
        if (header.version != DATAFORMAT_VERSION) {
            return JSONResult("unexpected data format version");
        }
        if (header.type != expected_type) {
            return JSONResult("unexpected data type");
        }
        return JSONResult();
    }
    else {
        return result;
    }
}

// Functions in header

JSONResult read_header(std::istream& in, DataHeader& header_out) {
    return unwrap(read_object<DataHeader>(in, header_out));
}

JSONResult write_format(std::ostream& out, const DataFormat& format) {
    JSONResult result{};
    if (!(result = write_header(out, DataType::Format))) { return result; }
    if (!(result = write_object<DataFormat>(out, format))) { return result; }
    return result;
}

JSONResult read_format(std::istream& in, DataFormat& format_out) {
    JSONResult result{};
    if (!(result = check_header(in, DataType::Format))) { return result; }
    if (!(result = unwrap(read_object<DataFormat>(in, format_out)))) { return result; }
    return result;
}

JSONResult write_hitvecs(std::ostream& out, const std::vector<HitVec>& hitvecs) {
    JSONResult result{};
    if (!(result = write_header(out, DataType::Hitmaps))) { return result; }
    for (auto& elem : hitvecs) {
        if (!(result = write_object<HitVec>(out, elem))) { return result; }
    }
    return result;
}

JSONResult read_hitvecs(std::istream& in, std::vector<HitVec>& hitvecs_out) {
    JSONResult header_result{};
    if (!(header_result = check_header(in, DataType::Hitmaps))) {
        return header_result;
    }

    while (true) {
        HitVecData obj;
        std::optional<JSONResult> line_result = read_object<HitVecData>(in, obj);
        if (line_result.has_value()) { // line was read (with or without error)
            if (!line_result.value()) {
                return line_result.value();
            }
            else {
                hitvecs_out.emplace_back(std::move(obj.hits));
            }
        }
        else { // EOS
            break;
        }
    }
    return JSONResult();
}

JSONResult write_hitmaps(std::ostream& out, const std::vector<HitMap>& hitmaps) {
    JSONResult result{};
    if (!(result = write_header(out, DataType::Hitmaps))) { return result; }
    for (auto& elem : hitmaps) {
        // convert hitmap to hitvec, because storing all ToT values
        // (including zero) of the chip is not desirable in most cases
        HitVec vec(elem);
        if (!(result = write_object<HitVec>(out, vec))) { return result; }
    }
    return result;
}

JSONResult read_hitmaps(std::istream& in, std::vector<HitMap>& hitmaps_out) {
    JSONResult header_result{};
    if (!(header_result = check_header(in, DataType::Hitmaps))) {
        return header_result;
    }

    while (true) {
        HitVecData obj;
        std::optional<JSONResult> line_result = read_object<HitVecData>(in, obj);
        if (line_result.has_value()) { // line was read (with or without error)
            if (!line_result.value()) {
                return line_result.value();
            }
            else {
                // Convert to HitMap and put to output
                HitMap map(HitVec(std::move(obj.hits)));
                hitmaps_out.emplace_back(map);
            }
        }
        else { // EOS
            break;
        }
    }
    return JSONResult();
}

// Generic for both data and chip frames
template <typename TFrame>
JSONResult write_frames
    (std::ostream& out
    , const DataFormat& format
    , const std::vector<TFrame>& frames
    , const DataType type) {
    JSONResult result{};
    if (!(result = write_header(out, type))) { return result; }
    if (!(result = write_object<DataFormat>(out, format))) { return result; }
    for (auto& frame : frames) {
        if (!(result = write_object<TFrame>(out, frame))) { return result; }
    }
    return result;
}

// Generic for both data and chip frames
template <typename TFrame>
JSONResult read_frames
    (std::istream& in
    , DataFormat& format_out
    , std::vector<TFrame>& frames_out
    , const DataType type
    ) {
    JSONResult result{};
    if (!(result = check_header(in, type))) {
        return result;
    }

    if (!(result = unwrap(read_object<DataFormat>(in, format_out)))) {
        return result;
    }
    
    while (true) {
        TFrame val;
        std::optional<JSONResult> line_result = read_object<TFrame>(in, val);
        if (line_result.has_value()) { // line was read (with or without error)
            if (!line_result.value()) {
                return line_result.value();
            }
            else {
                frames_out.emplace_back(std::move(val));
            }
        }
        else { // EOS
            break;
        }
    }
    return JSONResult();
}

JSONResult write_data_frames
    (std::ostream& out
    , const DataFormat& format
    , const std::vector<uint64_t>& data_frames) {
    return write_frames<uint64_t>(out, format, data_frames, DataType::DataFrames);
}

JSONResult append_data_frames
    ( std::ostream& out
    , const std::vector<uint64_t>& data_frames) {
    JSONResult result;
    for (auto& frame : data_frames) {
        result = write_object<uint64_t>(out, frame);
        if (!result) {
            return result;
        }
    }
    return result;
}

JSONResult read_data_frames
    (std::istream& in
    , DataFormat& format_out
    , std::vector<uint64_t>& data_frames_out
    ) {
    return read_frames<uint64_t>(in, format_out, data_frames_out, DataType::DataFrames);
}

JSONResult write_chip_frames
    (std::ostream& out
    , const DataFormat& format
    , const std::vector<ChipFrame>& chip_frames
    ) {
    return write_frames<ChipFrame>(out, format, chip_frames, DataType::ChipFrames);
}

JSONResult append_data_frames
    ( std::ostream& out
    , const std::vector<ChipFrame>& chip_frames) {
    JSONResult result;
    for (auto frame : chip_frames) {
        result = write_object<ChipFrame>(out, frame);
        if (!result) {
            return result;
        }
    }
    return result;
}

JSONResult read_chip_frames
    (std::istream& in
    , DataFormat& format_out
    , std::vector<ChipFrame>& chip_frames_out
    ) {
    return read_frames<ChipFrame>(in, format_out, chip_frames_out, DataType::ChipFrames);
}

}
