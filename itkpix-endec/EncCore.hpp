#pragma once

#include <cstdint>
#include <cassert>

#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/EncStream.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief Class for encoding ITkPix frames from hit data.
 *
 * The calls to this function to encode one stream need to be given in a fixed order:
 * 1. initialize()
 * 2. For each event in the stream:
 * 2.1 evt_init(uint8_t tag) for first event OR evt_next(uint8_t tag) for internal events
 * 2.2 add_hit(), add_hmap() or add_qcore()
 * 2.3 evt_done()
 * 3. finalize()
 *
 * The hits need to be given in a way that doesn't violate the ITkPix protocol,
 * meaning they need to be in ascending QRow order for each QColumn individually.
 * 
 * @tparam TOutputCallback The output callback to which the encoded frames are passed.
 */
template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback
    = itk::itkpix::endec::intf::OutputCallback> // make generic virtual interface default
class EncCore : itk::itkpix::endec::intf::StreamCallback {
public:
    using OutputCallback = TOutputCallback;
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    /**
     * @brief Destroy the EncCore object
     */
    ~EncCore() override = default;
    /**
     * @brief Construct a new EncCore object
     * 
     * @param opt The ITkPix options used for encoding the data
     * @param cb The callback to which the result is written
     * @param enc_opt Other encoding-related options not present in the normal chip options
     */
    EncCore(Options opt, OutputCallback& cb, EncoderOptions enc_opt=EncoderOptions{});

    /**
     * @brief Initialize the encoder
     */
    void initialize();
    /**
     * @brief Finalize the encoder (flushing all buffers).
     */
    void finalize();

    /**
     * @brief Start the event with the given tag.
     * 
     * @param tag The tag used to identify the event.
     */
    void evt_init(uint8_t tag);
    /**
     * @brief Start an internal event with the given tag.
     * 
     * @param tag The tag used to identify the event.
     */
    void evt_next(uint8_t tag);
    /**
     * @brief End the event.
     */
    void evt_done();

    /**
     * @brief Add a hit to the current event.
     * 
     * @param col Pixel column
     * @param row Pixel row
     * @param tot Pixel tot
     */
    void add_hit(uint16_t col, uint16_t row, uint16_t tot);

    /**
     * @brief Add hits for a quarter core based on a hitmap
     * 
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap of the quarter core (16 pixels = 16 bits)
     * @param tots The ToTs of the quarter core. Exactly the ones whose bits are 1 in the hitmap are considered (even if their value is 0xf/empty).
     */
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);

    /**
     * @brief Add hits for a quarter core based on the QToT.
     * 
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The ToTs of the quarter core. Only the non-empty (non-0xf) ToTs are added to the stream.
     */
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);

private:
    // StreamCallback overrides
    /**
     * @brief Init. callback of the internal EncStream.
     */
    void stream_init() override;
    /**
     * @brief End callback of the internal EncStream.
     */
    void stream_done() override;
    /**
     * @brief Output callback of the internal EncStream.
     */
    void stream_bits(uint64_t bits, uint8_t num) override;
    /**
     * @brief Error callback of the internal EncStream.
     */
    uint8_t on_error(OutputError error) override;

    /**
     * @brief Empty the buffer used for building a frame
     */
    void clear_buffer();
    /**
     * @brief Write what is in the frame buffer to the output
     */
    void flush_buffer();
    /**
     * @brief Push a new token to the stream, which can also be larger than the current buffer
     * 
     * @param token The token, aligned to LSB
     * @param bits The number of bits the token has
     */
    void push_token(uint64_t token, size_t bits);
    /**
     * @brief Push a new token to the stream, which is not allowed to be larger than space left in buffer.
     * 
     * @param token The token, aligned to LSB
     * @param bits The number of bits the token has
     */
    void push_partial(uint64_t token, size_t bits);

    /**
     * @brief The number of bits left in buffer
     */
    inline int bits_left() {
        return 64 - buf_used_;
    }

    /**
     * @brief The ITkPix options used for encoding.
     */
    Options opt_;
    /**
     * @brief The output callback.
     */
    OutputCallback& cb_;
    /**
     * @brief The encoding-specific options.
     */
    EncoderOptions enc_opt_;
    /**
     * @brief Stores how many bits are reserved in the output frame (1 or 3)
     */
    int reserved_bits_;
    /**
     * @brief The EncStream object encoding the bitstream.
     */
    EncStream<itk::itkpix::endec::intf::StreamCallback> enc_stream_;

    /**
     * @brief A buffer holding the current ITkPix frame while it is being built.
     */
    uint64_t buf_;
    /**
     * @brief Number of used bits within current buffer/frame.
     */
    int buf_used_;
    /**
     * @brief Is the current frame the end of a stream?
     */
    bool es_{false};
    /**
     * @brief Is the current frame the start of a stream?
     */
    bool ns_{false};
};

}

#include "EncCore.ipp"
