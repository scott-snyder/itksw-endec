import itksw.pix.endec as e
import time
import matplotlib.pyplot as plt
import numpy as np

options = e.Options()
N = 10
def test(hit, flip):
    data = []
    gen = e.FixedOccHitGen(0, hit)
    enc_opt = e.EncoderOptions()
    enc_opt.chip_type = e.ChipType.RD53C
    enc_opt.chip_id = 0
    encoder = e.Encoder(options, enc_opt)
    bitflip = e.BitFlipper(0, 0.2)
    for i in range(N):
        map = e.HitMap()
        gen.gen_next(map)

        encoder.initialize()
        encoder.encode(0, map)
        encoder.finalize()
        new_data = bitflip.flip(encoder.get_data())
        if flip == 0:
            data += (encoder.get_data())
        else:
            data += (new_data)
        encoder.clear()
    records = e.HitMapRecordCallback()
    start = time.time()  
    decoder = records.make_decoder(options, e.ChipType.RD53C)
    decoder.initialize()
    
    decoder.decode(data)
    decoder.finalize()
    end = time.time()
    elapse = (end - start)
    
    return elapse/N

# Creating a 4x4 grid of plots
Hitpoints = 20
xpoint = np.linspace(1, 1000, Hitpoints, dtype = int)
Zeros = np.zeros((len(xpoint), 1), dtype = np.int_)
Ones = np.ones((len(xpoint), 1), dtype = np.int_)
fig, axs = plt.subplots(4, 4, sharex=True, sharey=True)
baseline = [1, (0.725178/1000)] #has an occupancy of 0.2

for i in range(16):
    options.drop_tot = (i&0b0001) != 0
    options.en_chip_id = (i&0b0010) != 0
    options.raw_hitmap = (i&0b0100) != 0
    options.en_eos = (i&0b1000) != 0
    ypoint_norm = (list(map(test, xpoint, Zeros)))
    ypoint_flip = (list(map(test, xpoint, Ones)))
    axs[i%4, i//4].scatter(xpoint, ypoint_norm, c = 'k', marker = '.')
    axs[i%4, i//4].scatter(xpoint, ypoint_flip, c = 'r', marker = '.')
    axs[i%4, i//4].set_title(f'd t ={options.drop_tot}, chip = {options.en_chip_id}, hitmap = {options.raw_hitmap}, eos = {options.en_eos}', fontsize = 13)
    axs[i%4, i//4].axline(baseline, slope = 0)

for ax in axs.flat:
    ax.set(xlabel='Hit points', ylabel='Time to decode')
for ax in axs.flat:
    ax.label_outer()
plt.subplots_adjust(bottom = 0.08, top = 0.9, left = 0.05 , right = 0.95) #hspace=0.5, wspace=0.5
fig.set_size_inches(25, 15)
plt.figlegend(['d t = Drop ToT, Chip = Enable chip ID, hitmap = raw hitmap, eos = eneable EOS'], loc = 'lower left', fontsize = 14)
plt.suptitle('graph', fontsize = 17)
fig.savefig('better.png', dpi=200)


