#pragma once

#include <array>
#include <cassert>
#include <cstdint>

#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

/**
 * @brief Object for decoding the ITkPix bit-stream. Stream refers to the part of the event data which is
 * stored in the reserved 63 or 61 bits of an Aurora frame.
 *
 * To decode a **single** ITkPix stream, the calls to this object need to be done in a specific order:
 * 1. initialize()
 * 2. decode_all() / decode_next()
 * 3. finalize()
 * If you want to decode data containing multiple ITkPix streams, this process needs to be repeated (starting
 * from initialize() again)
 *
 * @tparam TStreamProvider The input callback type, from which the bits of the stream is retrieved.
 * @tparam TCallback The output callback type, to which the decoded information is given.
 */
template <DecStreamProvider TStreamProvider,
          concepts::EventCallback TCallback = intf::EventCallback>  // make generic virtual interface default
class DecStream {
public:
    using EventCallback = TCallback;

    /**
     * @brief Destroy the DecStream object
     */
    ~DecStream() = default;
    /**
     * @brief Construct a new DecStream object.
     *
     * @param opt The ITkPix format options to be used in the decoding
     * @param cb The output callback object to which the result is given
     * @param source The input callback object supplying the data
     * @param cb_behav Selects the function that is called in the output callback. See DecCBType for more
     * information.
     * @param token_out A callback for retrieving the tokens of the stream for information/debugging. Accepts
     * nullptr
     */
    DecStream(intf::Options opt, EventCallback& cb, TStreamProvider* source, DecCBType cb_behav,
              TokenOutput* token_out = nullptr  // null for no output
              );

    /**
     * @brief Initialize the stream decoder. This will reset the internal decoding state.
     */
    void initialize();
    /**
     * @brief Finalize the stream decoder. This will perform a check if the data is complete.
     */
    void finalize();

    /**
     * @brief Decode a single token of the stream.
     *
     * @return true The stream contained a single token, which was successfully decoded
     * @return false There was no decoding done to the stream, because there is no more input data or the
     * decoding already reached end of stream state.
     */
    inline bool decode_next();

    /**
     * @brief Decode all available tokens until the end of the stream
     */
    void decode_all();

    // ----
    // This function was implemented to check the performance impact of keeping
    // track of the decoding state in this class, instead of
    // just writing logic to decode the tokens in the right order.
    // But it didn't seem to make much of a difference.
    // I don't want to leave the code in, so that there is only one
    // decoding logic to be debugged/extended.
    // Still, I don't want to throw away the code, so it's just commented.
    // Maybe it will be useful later.
    // ----
    // decode until stream ends, but requires full stream to be present
    // bool decode_full_stream();

    /**
     * @brief Change the input source of the decoder object
     *
     * @param source The new input provider
     */
    void set_source(TStreamProvider* source);

private:
    /**
     * @brief Fetch a number of bits from the input, consuming them from the stream.
     *
     * @param N_bits The number of bits to be read.
     * @param out Pointer to which the bit value is written. The value is aligned to LSB, so f.e. reading the
     * bits '110' will lead to out = 0b0000....00110
     * @return true The requested amount of bits could be read.
     * @return false The requested amount of bits could not be read, because there is not enough data left.
     */
    inline bool fetch_internal(size_t N_bits, uint64_t* out);

    /**
     * @brief Peek the stream for a number of bits. These bits are not consumed from the stream.
     *
     * @param N_bits The number of bits to be read.
     * @param out Pointer to which the bit value is written. The value is aligned to LSB, so f.e. reading the
     * bits '110' will lead to out = 0b0000....00110
     * @param pad If there are less bits available then request, succeed anyway and pad with '0's. (Required for
     * hitmap decoding)
     * @return true The operation was performed successfully
     * @return false The operation could not be performed, because there are not enough bits left in the input
     */
    inline bool peek_internal(size_t N_bits, uint64_t* out, bool pad = false);

    /**
     * @brief Function for notifying that a token has been decoded from the stream
     *
     * @param val The token value
     * @param N The number of valid bits the token/value has
     * @param tt The type of the token that was decoded
     */
    inline void token_out(uint64_t val, size_t N, TokenType tt);

    /**
     * @brief Helper function for calling the error callback.
     *
     * @param code Code of the error that has happened.
     */
    inline void throw_error(intf::EventError::error_t code);

    /**
     * @brief Reset the internal decoding state
     */
    inline void reset_state();

    /**
     * @brief Decode a hitmap from the stream
     *
     * @return true The hitmap could be decoded
     * @return false The hitmap could not be decoded
     */
    inline bool decode_hitmap();

    /**
     * @brief Decode ToT values from the stream (as many as expected from the current decoding state).
     * @param hitmap_only ToTs have been dropped, so consider only the hit/no hit information
     *
     * @return true The ToT values could be decoded
     * @return false The ToT values could not be decoded
     */
    inline bool decode_tots(bool hitmap_only);

    /**
     * @brief The decoding options used
     */
    intf::Options opt_;

    /**
     * @brief The output callback
     */
    EventCallback& cb_;
    /**
     * @brief The input/source (in callback format).
     */
    TStreamProvider* source_;
    /**
     * @brief Selects which function is called in the output callback to report the hits.
     */
    DecCBType cb_behav_;
    /**
     * @brief The token output callback, or nullptr if there is none.
     */
    TokenOutput* token_out_;

    /**
     * @brief Has evt_next/evt_init been called
     */
    bool started_evt_;

    /**
     * @brief The current decoding state
     */
    DecState state_;
    /**
     * @brief Are we decoding data from an internal tag right now? Meaning we are decoding the second or later
     * events of the ITkPix stream.
     */
    bool internal_tag_;
    /**
     * @brief The current quarter core column
     */
    int cur_qcol_;
    /**
     * @brief The current quarter core row
     */
    int cur_qrow_;
    /**
     * @brief The last quarter core row location processed, which needs to be kept track of individually for
     * each quarter core column. Or -1 in case the CCol has not been visited yet.
     */
    std::array<int, ItkChip::nCCol> last_q_row_;
    /**
     * @brief Is the is_last bit set for the current data?
     */
    bool cur_is_last_;
    /**
     * @brief Is the is_neighbour bit set for the current data?
     */
    bool cur_is_neighbour_;
    /**
     * @brief The current hitmap to be used for decoding ToTs
     */
    uint32_t cur_hitmap_;
    /**
     * @brief The number of hits to be decoded still.
     */
    int cur_hits_;
};

}  // namespace itksw::pix::endec

#include "DecStream.ipp"
