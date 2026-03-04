import itksw.pix.endec as e

options = e.Options()
print(options)

decoder = e.Decoder(options)
decoder.initialize()
decoder.decode(
    [0x000102ca8faa60c0,
    0x1a35115883fa7335,
    0x06a22058538ecac8])
decoder.finalize()

print(f"Decoder result: {decoder.get_hitvecs()}")
print(f"Decoder errors: {decoder.get_errors()}")