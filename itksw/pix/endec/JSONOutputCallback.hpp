#pragma once

#include <cassert>
#include <memory>
#include <vector>

#include "itksw/pix/endec/intf/outcallback.hpp"
#include "itksw/pix/endec/json_serdes.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that serializes output frames to JSON.
 */
class JSONOutputCallback : public intf::OutputCallback {
public:
    /**
     * @brief Construct a new JSONOutputCallback object
     * @param out The output stream to write the JSON to
     * @param err_stream The output stream to write errors to
     * @param format The data format expected in the output, to be written as metadata
     */
    JSONOutputCallback(std::ostream& out, std::ostream& err_stream, const DataFormat& format)
        : out_(JSONWriter(out)), err_stream_(err_stream) {
        out_ << FILETYPE_DATA_FRAMES << format;
    }

    ~JSONOutputCallback() override = default;

    void out_init() override {}

    void out_done() override {}

    void out_data(uint64_t data) override {
        out_ << data;
        if (out_.has_errors()) {
            out_.print_errors(err_stream_, "JSONOutputCallback");
        }
    }

    uint8_t on_error(intf::OutputError error) override {
        err_stream_ << "JSONOutputCallback: " << out_error_to_string(error) << std::endl;
        return 0;
    }

private:
    JSONWriter out_;
    std::ostream& err_stream_;
};

}
