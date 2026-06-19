import itksw.pix.endec as e

options = e.Options()
print(options)

callback = e.HitVecRecordCallback()
decoder = callback.make_decoder(options, e.ChipType.RD53C)
decoder.initialize()
decoder.decode(0x0000c6e811e23940)
decoder.decode(0x0ba7948523986373)
decoder.decode(0x1295d0c3a4bb6b82)
decoder.decode(0x105e47a8b5521319)
decoder.decode(0x8c29200000000000)
decoder.finalize()

result = callback.take_all()
print(f"Decoder result: {result.records}")
print(f"Decoder errors: {result.orphan_errors}")