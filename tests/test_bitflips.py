import itksw.pix.endec as e

N = 1000
occ = 10
ber = 1e-3
options = e.Options()

enc_opt = e.EncoderOptions()
encoder = e.Encoder(options, enc_opt)

gen = e.FixedOccHitGen(0, occ)
map = e.HitMap()
for i in range(N):
    map.clear()
    gen.gen_next(map)
    encoder.initialize()
    encoder.encode(0, map)
    encoder.finalize()

data = encoder.get_data()
print(f"Encoded {N} hitmaps into {len(data)} frames")
# for dat in data:
#     print("%016x" % dat)

flipper = e.BitFlipper(10, ber)
data = flipper.flip(data)
print(f"Flipped {flipper.get_flip_count()}/{flipper.get_bit_count()} bits")
print(f"(Expected {len(data)*64*ber}/{len(data)*64})")

# print("AFTER:")
# for dat in data:
#     print("%016x" % dat)

callback = e.HitVecRecordCallback()
decoder = callback.make_decoder(options, e.ChipType.RD53C)
decoder.initialize()
decoder.decode(data)
decoder.finalize()

result = callback.take_all()
print(f"Decoded events: {len(result.records)}")
print(f"Decoder errors: {len(result.orphan_errors)}")
