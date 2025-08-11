#pragma once

#include <vector>
#include <memory>
#include <cassert>

#include "pix/endec/intf/endec.hpp"
#include "pix/endec/json_serdes.hpp"

namespace itksw::pix::endec {

// OutputCallbacks

/**
 * @brief A callback that writes output to multiple other callbacks.
 */
class MultiOutputCallback : public itksw::pix::endec::intf::OutputCallback {
public:
    /**
     * @brief Construct a new MultiOutputCallback object
     * @param callbacks The callbacks to distribute output to
     */
    explicit MultiOutputCallback(
        std::vector<std::shared_ptr<itksw::pix::endec::intf::OutputCallback>> callbacks
    );
    /**
     * @brief Destroy the MultiOutputCallback object
     */
    ~MultiOutputCallback() override = default;

    /**
     * @brief Add a callback to the list of callbacks
     * @param callback The callback to add
     */
    void add_callback(std::shared_ptr<itksw::pix::endec::intf::OutputCallback> callback);
    
    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itksw::pix::endec::OutputError error) override;
private:
    std::vector<std::shared_ptr<itksw::pix::endec::intf::OutputCallback>> callbacks_;
};

/**
 * @brief A callback that prints the output to the console.
 */
class PrintOutputCallback : public itksw::pix::endec::intf::OutputCallback {
public:
    /**
     * @brief Construct a new PrintOutputCallback object
     * @param data_only If true, the output will only contain the data, not the init/done messages
     */
    explicit PrintOutputCallback(bool data_only=false);
    /**
     * @brief Destroy the PrintOutputCallback object
     */
    ~PrintOutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itksw::pix::endec::OutputError error) override;
private:
    bool data_only_;
};

/**
 * @brief A callback that collects output frames into a vector.
 */
class Vec64OutputCallback : public itksw::pix::endec::intf::OutputCallback {
public:
    Vec64OutputCallback() = default;
    ~Vec64OutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itksw::pix::endec::OutputError error) override;
private:
    std::vector<uint64_t> frames_;
};

/**
 * @brief A callback that serializes output frames to JSON.
 */
class JSONOutputCallback : public itksw::pix::endec::intf::OutputCallback {
public:
    /**
     * @brief Construct a new JSONOutputCallback object
     * @param out The output stream to write the JSON to
     * @param err_stream The output stream to write errors to
     * @param format The data format expected in the output, to be written as metadata
     */
    JSONOutputCallback(std::ostream& out, std::ostream& err_stream, const DataFormat& format);
    ~JSONOutputCallback() override = default;

    void out_init() override;
    void out_done() override;
    void out_data(uint64_t data) override;
    uint8_t on_error(itksw::pix::endec::OutputError error) override;
private:
    JSONWriter out_;
    std::ostream& err_stream_;
};
    
// StreamCallbacks

/**
 * @brief A callback that prints the stream data to the console.
 */
class PrintStreamCallback : public itksw::pix::endec::intf::StreamCallback {
public:
    PrintStreamCallback() = default;
    ~PrintStreamCallback() override = default;

    void stream_init() override;
    void stream_done() override;
    void stream_bits(uint64_t data, uint8_t num) override;
    uint8_t on_error(itksw::pix::endec::OutputError error) override;
};

}
#include "OutputCallbacks.ipp"
