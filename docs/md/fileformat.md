# Endec file formats

The endec file formats are JSON-lines based.

## Hitmaps

- One-line = one hitmap
- Hitmap is a collection of [col,row,ToT] arrays (can also be empty)

```
{"version":4,"type":"Hitmaps"}
[[0,0,0],[1,2,3]]
[[300,100,14],[301,101,12]]
```

## Format

- Encodes the chip format
- chip_type may be "RD53B" or "RD53C"
- The other options are true/false

```
{"version":4,"type":"Format"}
{"chip_type":"RD53C","options":{"en_chip_id":true,"en_l1id":false,"en_bcid":false,"en_crc":false,"en_eos":true,"drop_tot":false,"raw_hitmap":false}}
```

## Events

- First element after header: the format associated with the events
- Afterwards either:
    - EventRecord including chip id, tag, hits and errors
    - Error not associated to event

```
{"version":4,"type":"Events"}
{"chip_type":"RD53C","options":{"en_chip_id":true,"en_l1id":false,"en_bcid":false,"en_crc":false,"en_eos":true,"drop_tot":false,"raw_hitmap":false}}
{"id":0,"tag":0,"hits":[[300,100,14],[301,101,12]],"errors":[{code="TRUNCATED_STREAM",qcol=0,qrow=0}]}
{"error":{code="TRUNCATED_STREAM",qcol=0,qrow=0}}
```

## Hit data

- Encoded data
- The first element after the header encodes the format
- Afterwards either:
    - List of uint64_t's. These correspond to one call to decode, so the splitting matters
    - OutputErrors

```
{"version":4,"type":"Hitdata"}
{"chip_type":"RD53C","options":{"en_chip_id":true,"en_l1id":false,"en_bcid":false,"en_crc":false,"en_eos":true,"drop_tot":false,"raw_hitmap":false}}
["0000c6e811e23940","0ba7948523986373","1295d0c3a4bb6b82"]
{"error":{code="QCOL_RANGE_ERROR",qcol=0,qrow=0}}
["105e47a8b5521319","8c29200000000000"]
```
