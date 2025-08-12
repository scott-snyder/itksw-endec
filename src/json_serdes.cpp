#include "itksw/pix/endec/json_serdes.hpp"
#include "itksw/pix/endec/glaze_meta.hpp"

#include <sstream>

namespace itksw::pix::endec {

const int DATAFORMAT_VERSION = 2;

/**
 * @brief The values stored on top of an endec JSON lines file
 */
struct DataHeader {
    /**
     * @brief Serializer/format version
     */
    int version;
    /**
     * @brief The type of the data that is being stored
     */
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

void JSONWriter::write_service_frame(const ServiceFrame& service) {
    process_result(write_object<ServiceFrame>(out_, service));
}

void JSONWriter::write_chip_event(const ChipEvent& evt) {
    process_result(write_object<ChipEvent>(out_, evt));
}

void JSONWriter::write_event(const Event& evt) {
    process_result(write_object<Event>(out_, evt));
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
        out << err.error_msg() << std::endl;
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

bool JSONReader::read_event(Event& evt_out) {
    return process_result(read_object<Event>(in_, evt_out));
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
        out << err.error_msg() << std::endl;
    }
}

// Stand-alone functions
std::optional<DataFormat> read_format_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        std::cerr << "could not open format file " << filepath << std::endl;
        return {};
    }
    JSONReader reader(file);
    JSONFileType type;
    DataFormat format;
    if (!reader.read_filetype(type)) {
        reader.print_errors(std::cerr, "format file reading (header)");
        return {};
    }
    if (type != FILETYPE_FORMAT) {
        std::cerr << "invalid file type " << type << ", expected format" << std::endl;
    }
    if (!reader.read_format(format)) {
        reader.print_errors(std::cerr, "format file reading");
        return {};
    }
    return format;
}

std::optional<JSONFileHandle> open_file_or_stdin
    ( const std::string& maybe_filepath
    , const std::vector<JSONFileType>&& allowed_filetypes
    ) {
    JSONFileHandle handle;

    if (maybe_filepath.empty()) {
        handle.stream = std::make_unique<std::istream>(std::cin.rdbuf());
    }
    else {
        auto file_stream = std::make_unique<std::ifstream>(maybe_filepath);
        if (!(*file_stream)) {
            std::cerr << "Error: Could not open file " << maybe_filepath << std::endl;
            return {};
        }
        handle.stream = std::move(file_stream);
    }
    handle.reader = std::make_unique<JSONReader>(*handle.stream);

    // Check header
    JSONFileType type;
    (*handle.reader) >> type;
    if (handle.reader->has_errors()) {
        handle.reader->print_errors(std::cerr, "reading header");
        return {};
    }

    bool is_allowed = false;
    for (const auto& allowed_type : allowed_filetypes) {
        if (type == allowed_type) {
            is_allowed = true;
            break;
        }
    }
    if (!is_allowed) {
        std::cerr << "Input has unsupported filetype '" << type << "', allowed are ";
        for (const auto& allowed_type : allowed_filetypes) {
            std::cerr << "'" << allowed_type << "' ";
        }
        std::cerr << std::endl;
        return {};
    }
    handle.type = std::move(type);

    return handle;
}

}
