#pragma once

#include <cstdint>

#include "itksw/pix/endec/PrintUtils.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/json_serdes.hpp"

namespace itksw::pix::endec {

/**
 * @brief The mode of the JSON event callback.
 * This defines how the events are serialized and what information is included.
 */
enum class JSONEventCallbackMode {
    /**
     * @brief Only output the hitmaps of the events.
     */
    Hitmaps,
    /**
     * @brief Output the events (hitmaps + info).
     */
    Events,
    /**
     * @brief Output the events as chip events.
     */
    ChipEvents
};

/**
 * @brief A JSON event callback that writes events to a JSON stream.
 *
 * This callback can be used to write events in a JSON format, either as hitmaps or as full events.
 */
class JSONEventCallback : public intf::EventCallback {
public:
    /**
     * @brief Construct a new JSONEventCallback object
     * @param mode The mode of the callback, defining how the events are serialized
     * @param out The output stream to write the JSON to
     * @param err_stream The output stream to write errors to
     */
    JSONEventCallback(JSONEventCallbackMode mode, std::ostream& out, std::ostream& err_stream)
        : mode_(mode), out_(JSONWriter(out)), err_stream_(err_stream) {
        if (mode == JSONEventCallbackMode::Hitmaps) {
            out_ << FILETYPE_HITMAPS;
        } else if (mode == JSONEventCallbackMode::Events) {
            out_ << FILETYPE_EVENTS;
        } else if (mode == JSONEventCallbackMode::ChipEvents) {
            out_ << FILETYPE_CHIP_EVENTS;
        }
    }

    /**
     * @brief Destroy the JSONEventCallback object
     */
    ~JSONEventCallback() override = default;

    void evt_init(uint8_t tag) override {
        cur_tag_ = tag;
        cur_hitmap_ = ds::HitMap();
    }

    void evt_next(uint8_t tag) override {
        cur_tag_ = tag;
        cur_hitmap_ = ds::HitMap();
    }

    void evt_done() override {
        if (mode_ == JSONEventCallbackMode::Hitmaps) {
            out_ << cur_hitmap_;
        } else if (mode_ == JSONEventCallbackMode::Events) {
            out_ << ds::Event{cur_tag_, ds::HitVec(cur_hitmap_)};
        } else if (mode_ == JSONEventCallbackMode::ChipEvents) {
            out_ << ChipEvent::event(ds::Event{cur_tag_, ds::HitVec(cur_hitmap_)});
        }

        if (out_.has_errors()) {
            out_.print_errors(err_stream_, "JSONEventCallback");
            out_.clear_errors();
        }
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        cur_hitmap_.set_hit(col, row, tot);
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        (void)qcol;
        (void)qrow;
        (void)hmap;
        (void)tots;
        assert(false);
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        cur_hitmap_.set_qcore(qcol, qrow, qtot);
    }

    uint8_t on_error(intf::EventError error) override {
        err_stream_ << "JSONEventCallback: " << evt_error_to_string(error) << std::endl;
        return 0;
    }

    /**
     * @brief Write a service frame to the JSON output.
     * This is called externally to add service frames to the output.
     * @param service The service frame to write.
     */
    void write_service_frame(const ServiceFrame& service){
        // Doesn't fit the other modes
        assert(mode_ == JSONEventCallbackMode::ChipEvents);
        out_ << ChipEvent::service(service);
    }

private:
    JSONEventCallbackMode mode_;
    uint8_t cur_tag_;
    ds::HitMap cur_hitmap_;
    JSONWriter out_;
    std::ostream& err_stream_;
};
}  // namespace itksw::pix::endec
