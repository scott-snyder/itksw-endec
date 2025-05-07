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
        printf("out_init()\n");
    }
}

void PrintOutputCallback::out_done() {
    if (!data_only_) {
        printf("out_done()\n");
    }
}

void PrintOutputCallback::out_data(uint64_t data) {
    if (data_only_) {
        printf("%lx\n", data);
    }
    else {
        printf("out_data(%016lx)\n", data);
    }
}

uint8_t PrintOutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    fprintf(stderr, "on_error(%s)\n", out_error_to_string(error).c_str());
    return 0;
}

// Vec64OutputCallback

void Vec64OutputCallback::out_init() {}
void Vec64OutputCallback::out_done() {}

void Vec64OutputCallback::out_data(uint64_t data) {
    frames_.push_back(data);
}

uint8_t Vec64OutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    // printf("on_error: %s\n", out_error_to_string(error));
    return 0;
}

// JSONOutputCallback

JSONOutputCallback::JSONOutputCallback(std::ostream& out_stream, std::ostream& err_stream, const DataFormat& format)
    : out_stream_(out_stream), err_stream_(err_stream) {
    JSONResult result = write_data_frames(out_stream, format, {});
    if (!result) {
        err_stream << "JSONOutputCallback: " << result.error_msg << std::endl;
    }
}

void JSONOutputCallback::out_init() {
    
}

void JSONOutputCallback::out_done() {
    
}

void JSONOutputCallback::out_data(uint64_t data) {
    JSONResult result = append_data_frames(out_stream_, {data});
    if (!result) {
        err_stream_ << "JSONOutputCallback: " << result.error_msg << std::endl;
    }
}

uint8_t JSONOutputCallback::on_error(itk::itkpix::endec::OutputError error) {
    err_stream_ << "JSONOutputCallback: " << out_error_to_string(error) << std::endl;
    return 0;
}

// PrintStreamCallback

void PrintStreamCallback::stream_init() {
    printf("stream_init()\n");
}

void PrintStreamCallback::stream_done() {
    printf("stream_done()\n");
}

void PrintStreamCallback::stream_bits(uint64_t data, uint8_t num) {
    printf("out_data(%016lx, %d)\n", data, num);
}

uint8_t PrintStreamCallback::on_error(itk::itkpix::endec::OutputError error) {
    printf("on_error(%s)\n", out_error_to_string(error).c_str());
    return 0;
}

}
