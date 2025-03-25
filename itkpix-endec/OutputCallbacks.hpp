#pragma once

#include <vector>
#include <memory>
#include <cassert>
#include <iostream>

#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

// OutputCallbacks

class MultiOutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    MultiOutputCallback(
        std::vector<std::shared_ptr<itk::itkpix::endec::intf::OutputCallback>> callbacks
    );
    ~MultiOutputCallback() = default;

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
    PrintOutputCallback(bool data_only=false, bool roundtrip=false);
    ~PrintOutputCallback() = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
private:
    bool data_only_;
    bool roundtrip_;
};

class Vec64OutputCallback : public itk::itkpix::endec::intf::OutputCallback {
public:
    Vec64OutputCallback() = default;
    ~Vec64OutputCallback() = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
public:
    std::vector<uint64_t> frames_;
};
    
// StreamCallbacks

class PrintStreamCallback : public itk::itkpix::endec::intf::StreamCallback {
public:
    PrintStreamCallback() = default;
    ~PrintStreamCallback() = default;

    void stream_init() override;
    void stream_done() override;
    void stream_bits(uint64_t data, uint8_t num) override;
    uint8_t on_error(itk::itkpix::endec::OutputError error) override;
};

}