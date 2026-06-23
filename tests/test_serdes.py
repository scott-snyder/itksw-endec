from io import StringIO

import itksw.pix.endec as e
from itksw.pix.endec import serdes


class RecordingHits:
    def __init__(self):
        self.hits = []

    def set_hit(self, col, row, tot):
        self.hits.append((col, row, tot))


def test_hit_container_from_list_streams_into_container():
    data = ([value, value + 1, value + 2] for value in range(0, 6, 3))

    hits = serdes.hit_container_from_list(data, RecordingHits)

    assert hits.hits == [(0, 1, 2), (3, 4, 5)]


def test_hit_containers_accept_python_hit_lists():
    hitvec = e.HitVec([[1, 2, 3], [4, 5, 6]])
    hitmap = e.HitMap([[1, 2, 3], [4, 5, 6]])

    assert hitvec.count_hits() == 2
    assert hitmap.count_hits() == 2
    assert hitvec.get_hit(1, 2) == 3
    assert hitmap.get_hit(4, 5) == 6


def test_format_from_string_is_case_insensitive_and_defaults_false():
    fmt = serdes.format_from_string("RD53C,EoS,ID,drop_tot,L1ID,raw,CRC")

    assert isinstance(fmt, e.DataFormat)
    assert serdes.chip_type_to_string(fmt.chip_type) == "RD53C"
    assert fmt.options.en_eos is True
    assert fmt.options.en_chip_id is True
    assert fmt.options.drop_tot is True
    assert fmt.options.en_l1id is True
    assert fmt.options.raw_hitmap is True
    assert fmt.options.en_crc is True
    assert fmt.options.en_bcid is False


def test_format_string_defaults_to_rd53c_with_no_flags():
    fmt = serdes.format_from_string("")

    assert serdes.chip_type_to_string(fmt.chip_type) == "RD53C"
    assert serdes.format_to_string(fmt) == "rd53c"


def test_format_to_string_uses_stable_token_order():
    fmt = serdes.format_from_string("crc,raw,rd53b,id,eos")

    assert serdes.format_to_string(fmt) == "rd53b,eos,id,raw,crc"


def test_store_and_load_support_text_streams():
    output = StringIO()
    serdes.store_hitmaps(output, [e.HitVec([[1, 2, 3]])])

    loaded = serdes.load(StringIO(output.getvalue()), e.HitVec)

    assert len(loaded) == 1
    assert loaded[0].get_hit(1, 2) == 3


def test_file_type_reads_text_stream_header():
    stream = StringIO('{"version":4,"type":"Events"}\n{"chip_type":"RD53C","options":{}}\n')

    assert serdes.file_type(stream) == "Events"
