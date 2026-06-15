import itksw.pix.endec as e
import time
import matplotlib.pyplot as plt
import numpy as np

options = e.Options()
options.en_chip_id = False
options.raw_hitmap = False
options.drop_tot = False
options.en_eos = False
N = 1000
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
        if flip == 0:
            data += (encoder.get_data())
        else:
            new_data = bitflip.flip(encoder.get_data())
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

    Total_Errors = 0
    Undefined = 0
    Dropped_F = 0
    No_zero = 0
    Trunc = 0
    Qcol_Range = 0
    Qrow_Range = 0
    Qrow_Not = 0
    Qrow_Order = 0
    Wrong = 0
    Data_After = 0
    ToT_No = 0
    for i in range(len(records.records)):
        for j in range(len(records.records[i].errors)):
            if records.records[i].errors[j].code == e.EventErrorCode(0):
                Undefined = Undefined + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(1):
                Dropped_F = Dropped_F + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(2):
                No_zero = No_zero + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(3):
                Trunc = Trunc + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(4):
                Qcol_Range = Qcol_Range + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(5):
                Qrow_Range = Qrow_Range + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(6):
                Qrow_Not = Qrow_Not + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(7):
                Qrow_Order = Qrow_Order + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(8):
                Wrong = Wrong + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(9):
                Data_After = Data_After + 1
            elif records.records[i].errors[j].code == e.EventErrorCode(10):
                ToT_No = ToT_No + 1
        Total_Errors = Total_Errors + len(records.records[i].errors)
    print(elapse)
    print(Total_Errors)
    return elapse/N, Undefined, Dropped_F, No_zero, Trunc, Qcol_Range, Qcol_Range, Qrow_Not, Qrow_Order, Wrong, Data_After, ToT_No 

Elapse, Undefined, Dropped_F, No_zero, Trunc, Qcol_Range, Qcol_Range, Qrow_Not, Qrow_Order, Wrong, Data_After, ToT_No = test(1000, 1)
error_type = ['Undefined', 'Dropped Frames', 'No Zero Ccol', 'Truncated Stream', 'Qcol Range Error', 'Qrow Range Error', 'Qrow Not Assigned', 'Qrow Order Error', 'Wrong State Error', 'Data After EOS', 'TOT No Hit Error']
counts = [Undefined, Dropped_F, No_zero, Trunc, Qcol_Range, Qcol_Range, Qrow_Not, Qrow_Order, Wrong, Data_After, ToT_No]
fig, ax = plt.subplots()
ax.bar(error_type, counts)
ax.set_ylabel('No.errors')
fig.set_size_inches(25, 15)
fig.savefig('bitflip.png')
