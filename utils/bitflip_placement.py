import itksw.pix.endec as e
import time
import matplotlib.pyplot as plt
import numpy as np

options = e.Options()
options.en_chip_id = False
options.raw_hitmap = False
options.drop_tot = False
options.en_eos = False
Undefined_row = [0]
Undefined_col = [0]
Dropped_F_row = [0]
Dropped_F_col = [0]
No_zero_row = [0]
No_zero_col = [0]
Trunc_row = [0]
Trunc_col = [0]
Qcol_Range_row = [0]
Qcol_Range_col = [0]
Qrow_Range_row = [0]
Qrow_Range_col = [0]
Qrow_Not_row = [0]
Qrow_Not_col = [0]
Qrow_Order_row = [0]
Qrow_Order_col = [0]
Wrong_row = [0]
Wrong_col = [0]
Data_After_row = [0]
Data_After_col = [0]
ToT_No_row = [0]
ToT_No_col = [0]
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
    global Undefined_row 
    global Undefined_col 
    global Dropped_F_row 
    global Dropped_F_col 
    global No_zero_row 
    global No_zero_col 
    global Trunc_row 
    global Trunc_col 
    global Qcol_Range_row 
    global Qcol_Range_col 
    global Qrow_Range_row 
    global Qrow_Range_col 
    global Qrow_Not_row 
    global Qrow_Not_col 
    global Qrow_Order_row 
    global Qrow_Order_col 
    global Wrong_row 
    global Wrong_col 
    global Data_After_row 
    global Data_After_col 
    global ToT_No_row 
    global ToT_No_col 

    for i in range(len(records.records)):
        for j in range(len(records.records[i].errors)):
            if records.records[i].errors[j].code == e.EventErrorCode(0):
                Undefined_row += [records.records[i].errors[j].qrow]
                Undefined_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(1):
                Dropped_F_row += [(records.records[i].errors[j].qrow)%2]
                Dropped_F_col += [(records.records[i].errors[j].qcol)%8]
            elif records.records[i].errors[j].code == e.EventErrorCode(2):
                No_zero_row += [records.records[i].errors[j].qrow]
                No_zero_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(3):
                Trunc_row += [records.records[i].errors[j].qrow]
                Trunc_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(4):
                Qcol_Range_row += [records.records[i].errors[j].qrow]
                Qcol_Range_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(5):
                Qrow_Range_row += [records.records[i].errors[j].qrow]
                Qcol_Range_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(6):
                Qrow_Not_row += [records.records[i].errors[j].qrow]
                Qrow_Not_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(7):
                Qrow_Order_row += [(records.records[i].errors[j].qrow)]
                Qrow_Order_col += [(records.records[i].errors[j].qcol)]
            elif records.records[i].errors[j].code == e.EventErrorCode(8):
                Wrong_row += [records.records[i].errors[j].qrow]
                Wrong_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(9):
                Data_After_row += [records.records[i].errors[j].qrow]
                Data_After_col += [records.records[i].errors[j].qcol]
            elif records.records[i].errors[j].code == e.EventErrorCode(10):
                ToT_No_row += [records.records[i].errors[j].qrow]
                ToT_No_col += [records.records[i].errors[j].qcol]
        Total_Errors = Total_Errors + len(records.records[i].errors)
    return elapse/N, Total_Errors

Elapse, Total_Errors = test(1, 1)






fig, ax = plt.subplots()
#ax.scatter(Undefined_row, Undefined_col)
ax.scatter(Qrow_Order_col, Qrow_Order_row)
#ax.scatter(, )
#ax.set_ylabel('No.errors')
fig.set_size_inches(40, 25)
fig.savefig('placement.png')

error_type = ['Undefined', 'Dropped Frames', 'No Zero Ccol', 'Truncated Stream', 'Qcol Range Error', 'Qrow Range Error', 'Qrow Not Assigned', 'Qrow Order Error', 'Wrong State Error', 'Data After EOS', 'TOT No Hit Error']
#counts_row = [Undefined, Dropped_F, No_zero, Trunc, Qcol_Range, Qcol_Range, Qrow_Not, Qrow_Order, Wrong, Data_After, ToT_No]
#fig, ax = plt.subplots()
#ax.bar(error_type, counts)
#ax.set_ylabel('No.errors')
#fig.set_size_inches(25, 15)
#fig.savefig('bitflip.png')
