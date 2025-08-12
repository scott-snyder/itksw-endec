#pragma once

#include <cassert>
#include <memory>

#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"

namespace itksw::pix::endec {

/**
 * @brief A class for distributing event callbacks to multiple callbacks.
 */
class MultiEventCallback : public intf::EventCallback {
public:
    /**
     * @brief Construct a new MultiEventCallback object
     * @param callbacks The callbacks to distribute events to
     */
    explicit MultiEventCallback(
        std::vector<std::shared_ptr<intf::EventCallback>> callbacks
    );
    /**
     * @brief Destroy the MultiEventCallback object
     */
    ~MultiEventCallback() override = default;

    /**
     * @brief Add a callback to the list of callbacks
     * @param callback The callback to add
     */
    void add_callback(const std::shared_ptr<intf::EventCallback>& callback);

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(intf::EventError error) override;
private:
    /**
     * @brief The callbacks to distribute events to
     */
    std::vector<std::shared_ptr<intf::EventCallback>> callbacks_;
};

/**
 * @brief A callback that writes hits to a HitMap.
 */
class HitMapCallback {
public:
    /**
     * @brief Construct a new HitMapCallback object
     * @param map The HitMap to write hits to
     */
    explicit HitMapCallback(HitMap& map);
    /**
     * @brief Destroy the HitMapCallback object
     */
    ~HitMapCallback() = default;

    void evt_init(uint8_t tag);
    void evt_next(uint8_t tag);
    void evt_done();
    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
      map_(col, row) = tot;
    }
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);
    uint8_t on_error(intf::EventError error);
private:
    HitMap& map_;
};

/**
 * @brief A callback that prints the events to the console.
 */
class PrintEventCallback : public intf::EventCallback {
public:
    /**
    * @brief Destroy the PrintEventCallback object
    */
    ~PrintEventCallback() override = default;

    void evt_init(uint8_t tag) override;
    void evt_next(uint8_t tag) override;
    void evt_done() override;
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override;
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override;
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override;
    uint8_t on_error(intf::EventError error) override;
};

}

#include "EventCallbacks.ipp"
