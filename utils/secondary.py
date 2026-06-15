import itksw.pix.endec as e
import time
import matplotlib.pyplot as plt
import numpy as np

options = e.Options()

def test(hit):
    global id
    map = e.HitMap()
    gen = e.FixedOccHitGen(0, hit) #FixedProbHitGen(0, 0.2) much lower as 0.2 is the occupancy of the chip
    gen.gen_next(map)

    records = e.HitMapRecordCallback()

    enc_opt = e.EncoderOptions()
    enc_opt.chip_type = chip_version 
    enc_opt.chip_id = id
    encoder = e.Encoder(options, enc_opt)
    encoder.initialize()
    encoder.encode(0, map)
    encoder.finalize()

    start = time.time()  
    decoder = records.make_decoder(options, chip_version)
    decoder.initialize()
    decoder.decode(encoder.get_data())
    decoder.finalize()
    end = time.time()
    elapse = (end - start)

    return elapse

# Try also setting the options
id = 0


# Creating a 2x2 grid of plots
Hitpoints = 1000
xpoint = np.linspace(1, Hitpoints, Hitpoints, dtype = int)
a = np.zeros((len(xpoint), 1))

#changing the chip id
id = 0
chip_version  = e.ChipType.RD53C
options.drop_tot = False
options.en_chip_id = True
options.raw_hitmap = False
options.en_eos = False
y_0 = list(map(test, xpoint))

id = 1
y_1 = list(map(test, xpoint))

id = 2
y_2 = list(map(test, xpoint))

id = 3
y_3 = list(map(test, xpoint))

#changing the chip type
id = 0
chip_version  = e.ChipType.RD53B
y_0B = list(map(test, xpoint))

id = 1
y_1B = list(map(test, xpoint))

id = 2
y_2B = list(map(test, xpoint))

id = 3
y_3B = list(map(test, xpoint))

fig, axs = plt.subplots(2, 4, sharex=True, sharey=True)

axs[0, 0].scatter(xpoint, y_0, c = 'g', marker = '.')
axs[0, 0].set_title('0')

axs[0, 1].scatter(xpoint, y_1, c = 'g', marker = '.')
axs[0, 1].set_title('1')

axs[1, 0].scatter(xpoint, y_2, c = 'g', marker = '.')
axs[1, 0].set_title('2')

axs[1, 1].scatter(xpoint, y_3, c = 'g', marker = '.')
axs[1, 1].set_title('3')

axs[0, 2].scatter(xpoint, y_0B, c = 'g', marker = '.')
axs[0, 2].set_title('0 B')

axs[0, 3].scatter(xpoint, y_1B, c = 'g', marker = '.')
axs[0, 3].set_title('1 B')

axs[1, 2].scatter(xpoint, y_2B, c = 'g', marker = '.')
axs[1, 2].set_title('2 B')

axs[1, 3].scatter(xpoint, y_3B, c = 'g', marker = '.')
axs[1, 3].set_title('3 B')

for ax in axs.flat:
    ax.set(xlabel='Hit points', ylabel='Time to decode')

for ax in axs.flat:
    ax.label_outer()

plt.subplots_adjust(hspace=0.5, wspace=0.01)
fig.set_size_inches(25, 15)
fig.savefig('id.png', dpi=200)