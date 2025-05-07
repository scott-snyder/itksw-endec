#include "itkpix-endec/glaze_meta.hpp"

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

// Declare how they are to be serialized
template <>
struct glz::meta<itksw::itkpix::endec::HitVecData> {
    static constexpr auto value = &itksw::itkpix::endec::HitVecData::hits;
};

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

}
