#include <CLI/CLI.hpp>
#include <fstream>
#include <iostream>

#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/callbacks/JSONEventCallback.hpp"
#include "itksw/pix/endec/callbacks/PrintTokenOutput.hpp"
#include "itksw/pix/endec/callbacks/MultiEventCallback.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"
#include "itksw/pix/endec/json_serdes.hpp"
// #include "itksw/pix/endec/intf/endec.hpp"

using namespace itksw::pix::endec;
using namespace itksw::pix::ds;

int main(int argc, char** argv) {
    // Read arguments
    CLI::App app{"ITkPix file decoder"};
    std::string input_file;
    bool pretty_print = false;
    app.add_option("input_file", input_file, "Path to input file");
    app.add_flag("--pretty-print", pretty_print, "Enable pretty-printing of output");
    CLI11_PARSE(app, argc, argv);

    // Open file or stdin
    std::optional<JSONFileHandle> maybe_handle =
        open_file_or_stdin(input_file, {FILETYPE_DATA_FRAMES, FILETYPE_CHIP_FRAMES});
    if (!maybe_handle.has_value()) {
        return 1;
    }
    JSONFileHandle handle = std::move(maybe_handle.value());
    std::unique_ptr<JSONReader> reader = std::move(handle.reader);

    // Read format
    DataFormat format;
    reader->read_format(format);
    if (reader->has_errors()) {
        reader->print_errors(std::cerr, "decode_file, reading format");
        return 2;
    }

    // Prepare DecCore
    MultiEventCallback cb({});
    PrintTokenOutput token_printer;
    TokenOutput* token_out = nullptr;
    std::shared_ptr<JSONEventCallback> json_cb;
    JSONEventCallbackMode cb_mode;
    if (handle.type == FILETYPE_DATA_FRAMES) {
        cb_mode = JSONEventCallbackMode::Events;
    } else {  // ChipEvents
        cb_mode = JSONEventCallbackMode::ChipEvents;
    }
    json_cb = std::make_shared<JSONEventCallback>(cb_mode, std::cout, std::cerr);
    cb.add_callback(json_cb);
    if (pretty_print) {
        token_out = &token_printer;
    }
    // cb.add_callback(std::make_shared<PrintEventCallback>());
    DecCore core(format, cb, token_out);

    // Decode

    core.initialize();

    if (handle.type == FILETYPE_DATA_FRAMES) {
        uint64_t data;
        while (reader->read_data_frame(data)) {
            core.decode(data);
        }
    } else if (handle.type == FILETYPE_CHIP_FRAMES) {
        ChipFrame cframe;
        while (reader->read_chip_frame(cframe)) {
            if (cframe.is_service) {
                ServiceFrame service = decode_service_frame(cframe.frame, format.chip_type);
                json_cb->write_service_frame(service);
            } else {  // data
                core.decode(cframe.frame);
            }
        }
    }

    core.finalize();
    if (reader->has_errors()) {
        reader->print_errors(std::cerr, "reading data");
    }

    if (pretty_print) {
        std::cout << std::endl;
    }

    return 0;
}
