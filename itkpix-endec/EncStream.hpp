#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/QCoreHitInclusive.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief Class for encoding the ITkPix bit stream from the hits.
 *
 * The user needs to make sure to call the functions in a way where
 * for a given QCol, the QRow values only ever increase.
 * One shall also input the data only QCore by QCore
 * (so don't return to a QCore that was already processed).
 * 
 * @tparam TStreamCallback The stream output callback
 */
template <itk::itkpix::endec::concepts::StreamCallback TStreamCallback
    = itk::itkpix::endec::intf::StreamCallback> // make generic virtual interface default
class EncStream {
public:
    using OutputCallback = TStreamCallback;
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    /**
     * @brief Construct a new EncStream object
     */
    EncStream() = delete;
    /**
     * @brief Destroy the EncStream object
     */
    ~EncStream() = default;
    /**
     * @brief Construct a new EncStream object
     * 
     * @param opt The encoding options used
     * @param cb The output callback
     * @param enable_tag True for adding tag in the output (which is the case for ITkPix)
     */
    EncStream(Options opt, OutputCallback& cb, bool enable_tag=true);

    /**
     * @brief Initialize the encoder
     */
    void initialize();
    /**
     * @brief Finalize the encoder
     */
    void finalize();

    /**
     * @brief Start the first event of the stream.
     * 
     * @param tag The tag of the event.
     */
    void evt_init(uint8_t tag);
    /**
     * @brief Start the second event of the stream.
     * 
     * @param tag The tag of the event.
     */
    void evt_next(uint8_t tag);
    /**
     * @brief End the current event.
     */
    void evt_done();

    /**
     * @brief Add a hit to the output.
     * 
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    void add_hit(uint16_t col, uint16_t row, uint16_t tot);

    /**
     * @brief Add hits of a QCore by hitmap
     * 
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap (1 bit for each pixel)
     * @param tots The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid exactly if the hitmap is 1 for that pixel.
     */
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);
    /**
     * @brief Add hits of a QCore
     * 
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid if it is not 0xf.
     */
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);

private:
    void reset_state();
    bool throw_error(uint8_t qcol, uint8_t qrow, OutputError::error_t code); // returns ABORT
    void add_hit_internal(uint16_t col, uint16_t row, uint16_t tot);
    void flush_current_qcore();
    bool flush_buffered_qcore(int new_qcol); // return success

    Options opt_;
    OutputCallback& cb_;
    bool enable_tag_; // custom setting to drop tag

    /**
     * @brief Memory for keeping track of the last processed QRow for each QCol,
     * as required by ITkPix protocol. (affects the is_neighbour bit)
     */
    std::array<int, ItkChip::nCCol> last_q_row_{-1};
    /**
     * @brief The QCol that was last sent (affects the is_last bit)
     */
    int last_sent_qcol_{-1};
    /**
     * @brief Do we have valid data in the buffered QCore?
     */
    bool buffered_valid_{false};
    /**
     * @brief The previous qcore that is buffered while the current one is being processed.
     * We need this two-level buffering to determine the 2 status bits (is_last, is_neighbour)
     */
    QCoreHitInclusive buffered_qcore_;
    /**
     * @brief Collect hits of the current QCore.
     */
    QCoreHitInclusive current_qcore_;
    /**
     * @brief Do we have valid data in the current QCore.
     * 
     */
    bool current_qcore_valid_ = false;
};

}

#include "EncStream.ipp"
