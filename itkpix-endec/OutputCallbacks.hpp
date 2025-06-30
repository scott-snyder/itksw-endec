#pragma once

#include <vector>
#include <memory>
#include <cassert>

#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/json_serdes.hpp"

namespace itksw::itkpix::endec {

// OutputCallbacks

class MultiOutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    explicit MultiOutputCallback(
        std::vector<std::shared_ptr<itk::itkpix::endec::intf::OutputCallback>> callbacks
    );
    ~MultiOutputCallback() override = default;

    void add_callback(std::shared_ptr<itk::itkpix::endec::intf::OutputCallback> callback);
    
    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
private:
    std::vector<std::shared_ptr<itk::itkpix::endec::intf::OutputCallback>> callbacks_;
};

class PrintOutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    explicit PrintOutputCallback(bool data_only=false);
    ~PrintOutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
private:
    bool data_only_;
};

class Vec64OutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    Vec64OutputCallback() = default;
    ~Vec64OutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
private:
    std::vector<uint64_t> frames_;
};

class JSONOutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    JSONOutputCallback(std::ostream& out, std::ostream& err_stream, const DataFormat& format);
    ~JSONOutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
private:
    JSONWriter out_;
    std::ostream& err_stream_;
};
    
// StreamCallbacks

class PrintStreamCallback : public itk::itkpix::endec::intf::StreamCallback {
public:
    PrintStreamCallback() = default;
    ~PrintStreamCallback() override = default;

    void stream_init() override;
    void stream_done() override;
    void stream_bits(uint64_t data, uint8_t num) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
};

}
#include "OutputCallbacks.ipp"
