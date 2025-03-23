#pragma once

#include <cassert>
#include <iostream>
#include <memory>

#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/HitMap.hpp"

namespace itksw::itkpix::endec {

class MultiEventCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    MultiEventCallback(
        std::vector<std::shared_ptr<itk::itkpix::endec::intf::EventCallback>> callbacks
    );
    ~MultiEventCallback() = default;

    void add_callback(std::shared_ptr<itk::itkpix::endec::intf::EventCallback> callback);
    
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

class HitMapCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    HitMapCallback(HitMap& map);
    ~HitMapCallback() = default;

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(itk::itkpix::endec::EventError error) override;
private:
    HitMap& map_;
};

class PrintEventCallback : public itk::itkpix::endec::intf::EventCallback {
public:
    ~PrintEventCallback() = default;

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(itk::itkpix::endec::EventError error) override;
};

}