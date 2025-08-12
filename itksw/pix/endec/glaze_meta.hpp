#pragma once

#include <sstream>
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"
#include "itksw/pix/endec/json_serdes.hpp"
#include "glaze/glaze.hpp"

// ChipType
template <>
struct glz::meta<itksw::pix::endec::ChipType> {
    using enum itksw::pix::endec::ChipType;
    static constexpr auto value
        = enumerate(RD53B, RD53C);
};

// Hit
template <>
struct glz::meta<itksw::pix::endec::Hit> {
    using T = itksw::pix::endec::Hit;
    static constexpr auto value = array(&T::col, &T::row, &T::tot);
};

// HitVec
template <>
struct glz::meta<itksw::pix::endec::HitVec> {
    static constexpr auto value = &itksw::pix::endec::HitVec::hits;
};

// uint64_t
namespace glz
{
   template <>
   struct from<JSON, uint64_t>
   {
      template <auto Opts>
      static void op(uint64_t& value, auto&&... args) {
         // Read
         std::string buf;
         parse<JSON>::op<Opts>(buf, std::forward<decltype(args)>(args)...);

         // Convert from hex
         std::stringstream ss(buf);
         ss >> std::hex >> value;
      }
   };

   template <>
   struct to<JSON, uint64_t>
   {
      template <auto Opts>
      static void op(const uint64_t value, auto&&... args) noexcept {
         // Convert to hex
         std::stringstream ss;
         ss << std::hex << std::setw(16) << std::setfill('0') << value;
         
         // Write
         serialize<JSON>::op<Opts>(ss.str(), std::forward<decltype(args)>(args)...);
      }
   };
}

// ChipFrame
namespace glz
{
   template <>
   struct from<JSON, itksw::pix::endec::ChipFrame>
   {
      template <auto Opts>
      static void op(itksw::pix::endec::ChipFrame& value, auto&&... args) {
         // Read
         std::string buf;
         parse<JSON>::op<Opts>(buf, std::forward<decltype(args)>(args)...);

         // Convert from hex
         if (buf.size() != 17) {
             throw std::runtime_error("ChipFrame does not have 17 hex digits");
         }
         if (buf[0] != '1' and buf[0] != '2') {
             throw std::runtime_error("ChipFrame does not start with 1 or 2");
         }
         value.is_service = (buf[0] == '2');
         std::stringstream ss(buf.substr(1));
         ss >> std::hex >> value.frame;
      }
   };

   template <>
   struct to<JSON, itksw::pix::endec::ChipFrame>
   {
      template <auto Opts>
      static void op(const itksw::pix::endec::ChipFrame value, auto&&... args) noexcept {
         // Convert to hex
         std::stringstream ss;
         ss << (value.is_service ? "2" : "1")
             << std::hex << std::setw(16) << std::setfill('0') << value.frame;
         
         // Write
         serialize<JSON>::op<Opts>(ss.str(), std::forward<decltype(args)>(args)...);
      }
   };
}

// AuroraKWord
template <>
struct glz::meta<itksw::pix::endec::AuroraKWord> {
    using enum itksw::pix::endec::AuroraKWord;
    static constexpr auto value
        = enumerate(Idle,
           RegBothAutoRead,
           RegFirstAutoRead,
           RegSecondAutoRead,
           RegNoAutoRead,
           Error,
           Unknown);
};

// ServiceFrameType
template <>
struct glz::meta<itksw::pix::endec::ServiceFrameType> {
    using enum itksw::pix::endec::ServiceFrameType;
    static constexpr auto value
        = enumerate(RegisterFrame, RegisterFrameError, IdleFrame, Unknown);
};

// ChipEventType
template <>
struct glz::meta<itksw::pix::endec::ChipEventType> {
    using enum itksw::pix::endec::ChipEventType;
    static constexpr auto value
        = enumerate(Service, Event);
};
