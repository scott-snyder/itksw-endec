import itksw.pix.endec as e

def print_itkchip_params():
    print("--- ITkChip PARAMS ---")
    print(f"nCol       = {e.ItkChip.nCol}")
    print(f"nRow       = {e.ItkChip.nRow}")
    print(f"nColInCCol = {e.ItkChip.nColInCCol}")
    print(f"nRowInQRow = {e.ItkChip.nRowInQRow}")
    print(f"nCCol      = {e.ItkChip.nCCol}")
    print(f"nQRow      = {e.ItkChip.nQRow}")
    print(f"ZeroToT    = {e.ItkChip.ZeroToT}")

options = e.Options()

# Try also setting the options
options.en_chip_id = False
options.raw_hitmap = False
options.drop_tot = False
print(options)

map = e.HitMap()
print(e.count_hits(map))
gen = e.FixedOccHitGen(0, 10)
gen.gen_next(map)
print(e.count_hits(map))
print(map)

records = e.EventRecordCallback()

enc_opt = e.EncoderOptions()
enc_opt.chip_type = e.ChipType.RD53C
enc_opt.chip_id = 0
encoder = e.Encoder(options, enc_opt)
encoder.initialize()
encoder.encode(0, map)
encoder.finalize()

print(f"Data: {encoder.get_data()}")
print(f"Errors: {encoder.get_errors()}")

decoder = records.make_decoder(options, e.ChipType.RD53C)
decoder.initialize()
decoder.decode(encoder.get_data())
decoder.finalize()

print(f"Decoder result: {records.records}")
# print(f"Decoder errors: {decoder.get_errors()}")

print(f"{e.count_hits(records.records[0].hits)}")

# vec = e.HitVec(map)
# assert(len(decoder.get_hitvecs()) == 1)
# assert(len(decoder.get_errors()) == 0)
# assert(decoder.get_hitvecs()[0] == vec)
