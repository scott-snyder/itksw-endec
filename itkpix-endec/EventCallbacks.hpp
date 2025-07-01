#pragma once

#include <cassert>
#include <memory>

#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/json_serdes.hpp"

namespace itksw::itkpix::endec {

class MultiEventCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    explicit MultiEventCallback(
        std::vector<std::shared_ptr<itk::itkpix::endec::intf::EventCallback>> callbacks
    );
    ~MultiEventCallback() override = default;

    void add_callback(const std::shared_ptr<itk::itkpix::endec::intf::EventCallback>& callback);
    
    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(itk::itkpix::endec::EventError error) override;
private:
    std::vector<std::shared_ptr<itk::itkpix::endec::intf::EventCallback>> callbacks_;
};

class HitMapCallback {
public:
    explicit HitMapCallback(HitMap& map);
    ~HitMapCallback() = default;

    void evt_init(uint8_t tag);
    void evt_next(uint8_t tag);
    void evt_done();
    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
      map_(col, row) = tot;
    }
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);
    uint8_t on_error(itk::itkpix::endec::EventError error);
private:
    HitMap& map_;
};

enum class JSONEventCallbackMode {
    Hitmaps, // only output the hitmaps
    Events, // output the events (hitmaps + info)
    ChipEvents // output the evets as chip events
};

class JSONEventCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    JSONEventCallback(JSONEventCallbackMode mode, std::ostream& out, std::ostream& err_stream);
    ~JSONEventCallback() override = default;

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(itk::itkpix::endec::EventError error) override;

    // If writing ChipEvents, the EventCallback won't know service frames,
    // so they can be added manually here.
    void write_service_frame(const ServiceFrame& service);
private:
    JSONEventCallbackMode mode_;
    uint8_t cur_tag_;
    HitMap cur_hitmap_;
    JSONWriter out_;
    std::ostream& err_stream_;
};

class PrintEventCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    ~PrintEventCallback() override = default;

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(itk::itkpix::endec::EventError error) override;
};

}

#include "EventCallbacks.ipp"
