#include "itkpix-endec/OutputCallbacks.hpp"
#include "itkpix-endec/print_utils.hpp"

namespace itksw::itkpix::endec {

// MultiOutputCallback

MultiOutputCallback::MultiOutputCallback(
    std::vector<std::shared_ptr<itk::itkpix::endec::intf::OutputCallback>> callbacks
) : callbacks_(std::move(callbacks)) {}

void MultiOutputCallback::add_callback
    (std::shared_ptr<itk::itkpix::endec::intf::OutputCallback> callback) {
    callbacks_.push_back(std::move(callback));
}

void MultiOutputCallback::out_init() {
    for (auto& callback : callbacks_) {
        callback->out_init();
    }
}

void MultiOutputCallback::out_done() {
    for (auto& callback : callbacks_) {
        callback->out_done();
    }
}

void MultiOutputCallback::out_data(uint64_t data) {
    for (auto& callback : callbacks_) {
        callback->out_data(data);
    }
}

uint8_t MultiOutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    uint8_t result = 0;
    for (auto& callback : callbacks_) {
        result |= callback->on_error(error);
    }
    return result;
}

// PrintOutputCallback

PrintOutputCallback::PrintOutputCallback(bool data_only)
    : data_only_(data_only) {}

void PrintOutputCallback::out_init() {
    if (!data_only_) {
        std::cout << "out_init()" << std::endl;
    }
}

void PrintOutputCallback::out_done() {
    if (!data_only_) {
        std::cout << "out_done()" << std::endl;
    }
}

void PrintOutputCallback::out_data(uint64_t data) {
    if (data_only_) {
        std::cout << HexFmt(data) << std::endl;
    }
    else {
        std::cout << "out_data(" << HexFmt(data) << ")" << std::endl;
    }
}

uint8_t PrintOutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    std::cerr << "on_error(" << out_error_to_string(error) << ")" << std::endl;
    return 0;
}

// Vec64OutputCallback

void Vec64OutputCallback::out_init() {}
void Vec64OutputCallback::out_done() {}

void Vec64OutputCallback::out_data(uint64_t data) {
    frames_.push_back(data);
}

uint8_t Vec64OutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    (void)error;
    return 0;
}

// JSONOutputCallback

JSONOutputCallback::JSONOutputCallback
    (std::ostream& out, std::ostream& err_stream, const DataFormat& format)
    : out_(JSONWriter(out)), err_stream_(err_stream) {
    out_ << FILETYPE_DATA_FRAMES << format;
}

void JSONOutputCallback::out_init() {
    
}

void JSONOutputCallback::out_done() {
    
}

void JSONOutputCallback::out_data(uint64_t data) {
    out_ << data;
    if (out_.has_errors()) {
        out_.print_errors(err_stream_, "JSONOutputCallback");
    }
}

uint8_t JSONOutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    err_stream_ << "JSONOutputCallback: " << out_error_to_string(error) << std::endl;
    return 0;
}

// PrintStreamCallback

void PrintStreamCallback::stream_init() {
    std::cout << "stream_init()" << std::endl;
}

void PrintStreamCallback::stream_done() {
    std::cout << "stream_done()" << std::endl;
}

void PrintStreamCallback::stream_bits(uint64_t data, uint8_t num) {
    std::cout << "out_data(" << HexFmt(data) << ", " << num << ")" << std::endl;
}

uint8_t PrintStreamCallback::on_error(itk::itkpix::endec::OutputError error) {
    std::cout << "on_error(" << out_error_to_string(error) << ")" << std::endl;
    return 0;
}

}
