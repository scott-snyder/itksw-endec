import itksw.pix.endec as e

def print_options(opt):
    print("--- OPTIONS ---")
    print(f"en_chip_id = {opt.en_chip_id}")
    print(f"en_l1id = {opt.en_l1id}")
    print(f"en_bcid = {opt.en_bcid}")
    print(f"en_crc = {opt.en_crc}")
    print(f"en_eos = {opt.en_eos}")
    print(f"drop_tot = {opt.drop_tot}")
    print(f"raw_hitmap = {opt.raw_hitmap}")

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
print_options(options)

map = e.HitMap()
print(e.count_hits(map))
gen = e.FixedOccHitGen(0, 10)
gen.gen_next(map)
print(e.count_hits(map))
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


decoder = e.Decoder(options)
decoder.initialize()
decoder.decode(encoder.get_data())
decoder.finalize()

print(f"Decoder result: {decoder.get_hitvecs()}")
print(f"Decoder errors: {decoder.get_errors()}")

vec = e.HitVec(map)
assert(len(decoder.get_hitvecs()) == 1)
assert(len(decoder.get_errors()) == 0)
assert(decoder.get_hitvecs()[0] == vec)
