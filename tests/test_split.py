import itksw.pix.endec as e

options = e.Options()
print(options)

decoder = e.Decoder(options)
decoder.initialize()
decoder.decode(0x0000c6e811e23940)
decoder.decode(0x0ba7948523986373)
decoder.decode(0x1295d0c3a4bb6b82)
decoder.decode(0x105e47a8b5521319)
decoder.decode(0x8c29200000000000)
decoder.finalize()

print(f"Decoder result: {decoder.get_hitvecs()}")
print(f"Decoder errors: {decoder.get_errors()}")