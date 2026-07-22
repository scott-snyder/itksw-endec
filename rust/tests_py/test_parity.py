"""Python-level parity tests for the Rust bindings.

Run with: PYTHONPATH=<pkg> python -m pytest rust/tests_py/test_parity.py
Mirrors the behaviours exercised by the C++ tree's tests/*.py against the current
(make_decoder-based) binding surface.
"""

import io

import itksw.pix.defs as defs
import itksw.pix.ds as ds
import itksw.pix.endec as e


def test_defs_constants_and_functions():
    assert defs.ItkChip.nCol == 400
    assert defs.ItkChip.nRow == 384
    assert defs.ItkChip.nCCol == 50
    assert defs.ItkChip.nQRow == 192
    assert defs.ItkChip.ZeroToT == 15
    assert defs.mask(4) == 15
    assert defs.bit_extract(0xAA, 3, 0) == 0xA
    assert defs.global_to_qcore(10, 20) == (1, 10, 2, 0)
    assert defs.qcore_to_global(1, 10, 2, 0) == (10, 20)


def test_hitmap_basic():
    m = ds.HitMap()
    assert m.count_hits() == 0
    m.set_hit(10, 20, 5)
    assert m[10, 20] == 5
    assert m.count_hits() == 1


def test_encode_decode_roundtrip_hitmap():
    o = e.Options()
    m = ds.HitMap()
    m.set_hit(0, 0, 7)
    m.set_hit(10, 20, 5)
    m.set_hit(100, 200, 3)
    m.set_hit(399, 383, 14)

    enc = e.Encoder(o, e.EncoderOptions())
    enc.initialize()
    enc.encode(0xFF, m)
    enc.finalize()
    data = enc.get_data()
    assert len(data) > 0

    cb = e.HitMapRecordCallback()
    dec = cb.make_decoder(o, e.ChipType.RD53C)
    dec.initialize()
    dec.decode(data)
    dec.finalize()
    recs = cb.take_records()
    assert len(recs) == 1
    assert recs[0].hits == m


def test_encode_decode_roundtrip_hitvec():
    o = e.Options()
    v = ds.HitVec.from_tuples([(3, 1, 5), (3, 0, 6), (10, 20, 2)])

    enc = e.Encoder(o, e.EncoderOptions())
    enc.initialize()
    enc.encode(0x10, v)
    enc.finalize()

    cb = e.HitVecRecordCallback()
    dec = cb.make_decoder(o, e.ChipType.RD53C)
    dec.initialize()
    dec.decode(enc.get_data())
    dec.finalize()
    recs = cb.take_records()
    assert len(recs) == 1
    assert recs[0].hits == v


def test_generator_encode_bitflip_decode():
    o = e.Options()
    enc = e.Encoder(o, e.EncoderOptions())
    gen = e.FixedOccHitGen(0, 10)
    m = e.HitMap()
    n = 200
    for _ in range(n):
        m.clear()
        gen.gen_next(m)
        enc.initialize()
        enc.encode(0, m)
        enc.finalize()
    data = enc.get_data()
    assert len(data) > n  # each event is at least one frame

    flipper = e.BitFlipper(10, 1e-3)
    data = flipper.flip(data)
    assert flipper.get_bit_count() == len(data) * 64

    cb = e.HitVecRecordCallback()
    dec = cb.make_decoder(o, e.ChipType.RD53C)
    dec.initialize()
    dec.decode(data)
    dec.finalize()
    # Should decode roughly n events (corruption may split/merge a few).
    assert len(cb.take_records()) > 0


def test_histogram_decoder_hardcoded_frames():
    test_data = [
        0x0000C6E811E23940,
        0x0BA7948523986373,
        0x1295D0C3A4BB6B82,
        0x105E47A8B5521319,
        0x8C29200000000000,
    ]
    h = e.HistogramCallback(ds.PixelStorageMode.FULL)
    dec = h.make_decoder(e.Options(), e.ChipType.RD53C)
    dec.initialize()
    dec.decode(test_data)
    dec.finalize()
    hist = h.histograms
    assert hist.num_events == 1
    assert hist.global_hit_count() == 10
    assert abs(hist.global_tot_mean() - 6.4) < 1e-9
    assert hist.pixel_hists.shape == (defs.ItkChip.nRow, defs.ItkChip.nCol,
                                      hist.pixel_layout.channel_count())
    assert hist.tot_dist.array.sum() == hist.global_hit_count()


def test_serdes_hitmaps_roundtrip():
    maps = [ds.HitVec.from_tuples([(1, 2, 3), (4, 5, 6)]), ds.HitVec.from_tuples([(0, 0, 7)])]
    buf = io.StringIO()
    e.store_hitmaps(buf, maps)
    buf.seek(0)
    loaded = e.load_hitmaps(buf, ds.HitVec)
    assert len(loaded) == 2
    assert loaded[0] == maps[0]
    assert loaded[1] == maps[1]


def test_serdes_format_roundtrip():
    fmt = e.DataFormat(e.ChipType.RD53C, e.Options())
    s = e.format_to_string(fmt)
    assert s == "rd53c,eos,id"
    assert e.format_from_string(s) == fmt


def test_serdes_events_roundtrip():
    fmt = e.DataFormat(e.ChipType.RD53C, e.Options())
    rec = {"id": 0, "tag": 7, "hits": ds.HitVec.from_tuples([(1, 2, 3), (4, 5, 6)]), "errors": []}
    buf = io.StringIO()
    e.store_events(buf, fmt, [rec])
    buf.seek(0)
    loaded = e.load_events(buf, ds.HitVec)
    assert len(loaded["entries"]) == 1
    assert loaded["entries"][0]["tag"] == 7
    assert loaded["entries"][0]["hits"] == rec["hits"]
