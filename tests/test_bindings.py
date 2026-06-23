import itksw.pix.endec as e

def print_itkchip_params():
    print("--- ITkChip PARAMS ---")
    print(f"nCol       = {endec.ItkChip.nCol}")
    print(f"nRow       = {endec.ItkChip.nRow}")
    print(f"nColInCCol = {endec.ItkChip.nColInCCol}")
    print(f"nRowInQRow = {endec.ItkChip.nRowInQRow}")
    print(f"nCCol      = {endec.ItkChip.nCCol}")
    print(f"nQRow      = {endec.ItkChip.nQRow}")
    print(f"ZeroToT    = {endec.ItkChip.ZeroToT}")

options = e.Options()

# Try also setting the options
options.en_chip_id = False
options.raw_hitmap = False
options.drop_tot = False
print(options)

map = e.HitMap()
print(map.count_hits())
gen = e.FixedOccHitGen(0, 10)
gen.gen_next(map)
print(map.count_hits())
print(map)

enc_opt = e.EncoderOptions()
enc_opt.chip_type = e.ChipType.RD53C
enc_opt.chip_id = 0
encoder = e.Encoder(options, enc_opt)
encoder.initialize()
encoder.encode(0, map)
encoder.finalize()

print(f"Data: {encoder.get_data()}")
print(f"Errors: {encoder.get_errors()}")


callback = e.HitVecRecordCallback()
decoder = callback.make_decoder(options, e.ChipType.RD53C)
decoder.initialize()
decoder.decode(encoder.get_data())
decoder.finalize()

result = callback.take_all()
print(f"Decoder result: {result.records}")
print(f"Decoder errors: {result.orphan_errors}")

vec = e.HitVec(map)
assert(len(result.records) == 1)
assert(len(result.orphan_errors) == 0)
assert(result.records[0].hits == vec)
