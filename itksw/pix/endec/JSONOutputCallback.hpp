#pragma once

#include <cassert>
#include <memory>
#include <vector>

#include "itksw/pix/endec/intf/outcallback.hpp"
#include "itksw/pix/endec/json_serdes.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that serializes output frames to JSON.
 */
class JSONOutputCallback : public intf::OutputCallback {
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
  uint8_t on_error(intf::OutputError error) override;

 private:
  JSONWriter out_;
  std::ostream& err_stream_;
};

}

#include "JSONOutputCallback.ipp"