"""JSON-lines serialization helpers for endec data files."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any, Iterable, TextIO

from itksw.pix.defs import ChipType
from itksw.pix.ds import HitMap, HitVec
from itksw.pix.endec._endec import (
    DataFormat,
    EventError,
    EventErrorCode,
    HitMapRecord,
    HitVecRecord,
    Options,
    OutputError,
    OutputErrorCode,
)

VERSION = 4

__all__ = [
    "VERSION",
    "chip_type_to_string",
    "chip_type_from_string",
    "options_to_dict",
    "options_from_dict",
    "format_to_string",
    "format_from_string",
    "format_chip_type",
    "format_options",
    "format_to_dict",
    "format_from_dict",
    "hit_container_to_list",
    "hit_container_from_list",
    "error_to_dict",
    "event_error_from_dict",
    "output_error_from_dict",
    "event_record_to_dict",
    "event_record_from_dict",
    "store_hitmaps",
    "load_hitmaps",
    "store_format",
    "load_format",
    "store_events",
    "load_events",
    "store_hitdata",
    "load_hitdata",
    "file_type",
    "load",
]

_EVENT_ERROR_NAMES = {name for name in dir(EventErrorCode) if name.isupper()}
_OUTPUT_ERROR_NAMES = {name for name in dir(OutputErrorCode) if name.isupper()}
_FORMAT_FLAG_TOKENS = {
    "id": "en_chip_id",
    "chip_id": "en_chip_id",
    "l1id": "en_l1id",
    "bcid": "en_bcid",
    "crc": "en_crc",
    "eos": "en_eos",
    "drop_tot": "drop_tot",
    "droptot": "drop_tot",
    "raw": "raw_hitmap",
    "raw_hitmap": "raw_hitmap",
}
_FORMAT_FLAG_ORDER = [
    ("eos", "en_eos"),
    ("id", "en_chip_id"),
    ("bcid", "en_bcid"),
    ("drop_tot", "drop_tot"),
    ("l1id", "en_l1id"),
    ("raw", "raw_hitmap"),
    ("crc", "en_crc"),
]


def _code_name(code: Any) -> str:
    return getattr(code, "name", str(code))


JsonSource = str | Path | TextIO
JsonSink = str | Path | TextIO
FormatLike = DataFormat | dict[str, Any]


def _read_json_lines(source: JsonSource) -> list[Any]:
    if hasattr(source, "read"):
        return [json.loads(line) for line in source if line.strip()]
    with Path(source).open("r", encoding="utf-8") as stream:
        return [json.loads(line) for line in stream if line.strip()]


def _write_json_lines(sink: JsonSink, lines: Iterable[Any]) -> None:
    if hasattr(sink, "write"):
        for line in lines:
            json.dump(line, sink, separators=(",", ":"))
            sink.write("\n")
        return
    with Path(sink).open("w", encoding="utf-8") as stream:
        _write_json_lines(stream, lines)


def _header(kind: str) -> dict[str, Any]:
    return {"version": VERSION, "type": kind}


def _check_header(header: Any, kind: str) -> None:
    if not isinstance(header, dict):
        raise ValueError("First line must be a JSON object header")
    if header.get("version") != VERSION:
        raise ValueError(f"Unsupported file format version {header.get('version')!r}")
    if header.get("type") != kind:
        raise ValueError(f"Expected {kind!r} file, got {header.get('type')!r}")


def chip_type_to_string(chip_type: ChipType | str) -> str:
    if isinstance(chip_type, str):
        chip_type = chip_type.upper()
        if chip_type not in {"RD53B", "RD53C"}:
            raise ValueError(f"Unknown chip type {chip_type!r}")
        return chip_type
    name = getattr(chip_type, "name", None)
    if name in {"RD53B", "RD53C"}:
        return name
    raise ValueError(f"Unknown chip type {chip_type!r}")


def chip_type_from_string(name: str) -> ChipType:
    name = name.upper()
    if name == "RD53B":
        return ChipType.RD53B
    if name == "RD53C":
        return ChipType.RD53C
    raise ValueError(f"Unknown chip type {name!r}")


def options_to_dict(options: Options | dict[str, Any]) -> dict[str, bool]:
    if isinstance(options, dict):
        return {
            "en_chip_id": bool(options["en_chip_id"]),
            "en_l1id": bool(options["en_l1id"]),
            "en_bcid": bool(options["en_bcid"]),
            "en_crc": bool(options["en_crc"]),
            "en_eos": bool(options["en_eos"]),
            "drop_tot": bool(options["drop_tot"]),
            "raw_hitmap": bool(options["raw_hitmap"]),
        }
    return {
        "en_chip_id": bool(options.en_chip_id),
        "en_l1id": bool(options.en_l1id),
        "en_bcid": bool(options.en_bcid),
        "en_crc": bool(options.en_crc),
        "en_eos": bool(options.en_eos),
        "drop_tot": bool(options.drop_tot),
        "raw_hitmap": bool(options.raw_hitmap),
    }


def options_from_dict(data: dict[str, Any]) -> Options:
    options = Options()
    options.en_chip_id = bool(data["en_chip_id"])
    options.en_l1id = bool(data["en_l1id"])
    options.en_bcid = bool(data["en_bcid"])
    options.en_crc = bool(data["en_crc"])
    options.en_eos = bool(data["en_eos"])
    options.drop_tot = bool(data["drop_tot"])
    options.raw_hitmap = bool(data["raw_hitmap"])
    return options


def format_chip_type(fmt: FormatLike) -> ChipType:
    if isinstance(fmt, dict):
        return chip_type_from_string(chip_type_to_string(fmt["chip_type"]))
    return fmt.chip_type


def format_options(fmt: FormatLike) -> Options:
    if isinstance(fmt, dict):
        return options_from_dict(options_to_dict(fmt["options"]))
    return fmt.options


def format_to_string(fmt: FormatLike) -> str:
    option_values = options_to_dict(format_options(fmt))
    tokens = [chip_type_to_string(format_chip_type(fmt)).lower()]
    tokens.extend(token for token, field in _FORMAT_FLAG_ORDER if option_values[field])
    return ",".join(tokens)


def format_from_string(data: str) -> DataFormat:
    chip_type = ChipType.RD53C
    option_values = {
        "en_chip_id": False,
        "en_l1id": False,
        "en_bcid": False,
        "en_crc": False,
        "en_eos": False,
        "drop_tot": False,
        "raw_hitmap": False,
    }

    for raw_token in data.split(","):
        token = raw_token.strip().lower()
        if not token:
            continue
        if token in {"rd53b", "rd53c"}:
            chip_type = chip_type_from_string(token)
            continue
        field = _FORMAT_FLAG_TOKENS.get(token)
        if field is None:
            raise ValueError(f"Unknown format token {raw_token!r}")
        option_values[field] = True

    return DataFormat(chip_type, options_from_dict(option_values))


def format_to_dict(fmt: FormatLike) -> dict[str, Any]:
    return {"chip_type": chip_type_to_string(format_chip_type(fmt)), "options": options_to_dict(format_options(fmt))}


def format_from_dict(data: dict[str, Any]) -> DataFormat:
    return DataFormat(chip_type_from_string(data["chip_type"]), options_from_dict(data["options"]))


def hit_container_to_list(hits: HitMap | HitVec | Iterable[Iterable[int]]) -> list[list[int]]:
    if isinstance(hits, (HitMap, HitVec)):
        return hits.to_list()
    return [[int(col), int(row), int(tot)] for col, row, tot in hits]


def hit_container_from_list(data: Iterable[Iterable[int]], container_type: type = HitVec) -> HitMap | HitVec:
    hits = container_type()
    for col, row, tot in data:
        hits.set_hit(int(col), int(row), int(tot))
    return hits


def error_to_dict(error: EventError | OutputError | dict[str, Any]) -> dict[str, Any]:
    if isinstance(error, dict):
        return {"code": _code_name(error["code"]), "qcol": int(error["qcol"]), "qrow": int(error["qrow"])}

    return {"code": error.code.name, "qcol": int(error.qcol), "qrow": int(error.qrow)}


def event_error_from_dict(data: dict[str, Any]) -> EventError:
    code = str(data["code"])
    if code not in _EVENT_ERROR_NAMES:
        raise ValueError(f"Unknown event error code {code!r}")
    error = EventError()
    error.code = getattr(EventErrorCode, code)
    error.qcol = int(data["qcol"])
    error.qrow = int(data["qrow"])
    return error


def output_error_from_dict(data: dict[str, Any]) -> OutputError:
    code = str(data["code"])
    if code not in _OUTPUT_ERROR_NAMES:
        raise ValueError(f"Unknown output error code {code!r}")
    error = OutputError()
    error.code = getattr(OutputErrorCode, code)
    error.qcol = int(data["qcol"])
    error.qrow = int(data["qrow"])
    return error


def event_record_to_dict(record: HitMapRecord | HitVecRecord | dict[str, Any]) -> dict[str, Any]:
    if isinstance(record, dict):
        return {
            "id": int(record.get("id", 0)),
            "tag": int(record["tag"]),
            "hits": hit_container_to_list(record["hits"]),
            "errors": [error_to_dict(error) for error in record.get("errors", [])],
        }
    return {
        "id": int(getattr(record, "id", 0)),
        "tag": int(record.tag),
        "hits": hit_container_to_list(record.hits),
        "errors": [error_to_dict(error) for error in record.errors],
    }


def event_record_from_dict(data: dict[str, Any], container_type: type = HitVec) -> dict[str, Any]:
    return {
        "id": int(data.get("id", 0)),
        "tag": int(data["tag"]),
        "hits": hit_container_from_list(data["hits"], container_type),
        "errors": [event_error_from_dict(error) for error in data.get("errors", [])],
    }


def _load_hitmaps_from_lines(lines: list[Any], container_type: type = HitVec) -> list[HitMap | HitVec]:
    if not lines:
        raise ValueError("Empty file")
    _check_header(lines[0], "Hitmaps")
    return [hit_container_from_list(line, container_type) for line in lines[1:]]


def store_hitmaps(sink: JsonSink, hitmaps: Iterable[HitMap | HitVec | Iterable[Iterable[int]]]) -> None:
    _write_json_lines(sink, [_header("Hitmaps"), *(hit_container_to_list(hits) for hits in hitmaps)])


def load_hitmaps(source: JsonSource, container_type: type = HitVec) -> list[HitMap | HitVec]:
    return _load_hitmaps_from_lines(_read_json_lines(source), container_type)


def _load_format_from_lines(lines: list[Any]) -> DataFormat:
    if len(lines) != 2:
        raise ValueError("Format files must contain exactly a header and one format object")
    _check_header(lines[0], "Format")
    return format_from_dict(lines[1])


def store_format(sink: JsonSink, fmt: FormatLike) -> None:
    _write_json_lines(sink, [_header("Format"), format_to_dict(fmt)])


def load_format(source: JsonSource) -> DataFormat:
    return _load_format_from_lines(_read_json_lines(source))


def store_events(
    sink: JsonSink,
    fmt: FormatLike,
    entries: Iterable[HitMapRecord | HitVecRecord | dict[str, Any]],
) -> None:
    lines: list[Any] = [_header("Events"), format_to_dict(fmt)]
    for entry in entries:
        if isinstance(entry, dict) and "error" in entry:
            lines.append({"error": error_to_dict(entry["error"])})
        else:
            lines.append(event_record_to_dict(entry))
    _write_json_lines(sink, lines)


def _load_events_from_lines(lines: list[Any], container_type: type = HitVec) -> dict[str, Any]:
    if len(lines) < 2:
        raise ValueError("Events files must contain a header and format object")
    _check_header(lines[0], "Events")
    entries = []
    for line in lines[2:]:
        if "error" in line:
            entries.append({"error": event_error_from_dict(line["error"])})
        else:
            entries.append(event_record_from_dict(line, container_type))
    return {"format": format_from_dict(lines[1]), "entries": entries}


def load_events(source: JsonSource, container_type: type = HitVec) -> dict[str, Any]:
    return _load_events_from_lines(_read_json_lines(source), container_type)


def store_hitdata(
    sink: JsonSink,
    fmt: FormatLike,
    entries: Iterable[Iterable[int | str] | dict[str, Any]],
) -> None:
    lines: list[Any] = [_header("Hitdata"), format_to_dict(fmt)]
    for entry in entries:
        if isinstance(entry, dict) and "error" in entry:
            lines.append({"error": error_to_dict(entry["error"])})
        else:
            lines.append([f"{int(word):016x}" for word in entry])
    _write_json_lines(sink, lines)


def _load_hitdata_from_lines(lines: list[Any]) -> dict[str, Any]:
    if len(lines) < 2:
        raise ValueError("Hitdata files must contain a header and format object")
    _check_header(lines[0], "Hitdata")
    entries = []
    for line in lines[2:]:
        if isinstance(line, dict) and "error" in line:
            entries.append({"error": output_error_from_dict(line["error"])})
        else:
            entries.append([int(word, 16) for word in line])
    return {"format": format_from_dict(lines[1]), "entries": entries}


def load_hitdata(source: JsonSource) -> dict[str, Any]:
    return _load_hitdata_from_lines(_read_json_lines(source))


def file_type(source: JsonSource) -> str:
    lines = _read_json_lines(source)
    if not lines:
        raise ValueError("Empty file")
    kind = lines[0].get("type") if isinstance(lines[0], dict) else None
    if kind not in {"Hitmaps", "Format", "Events", "Hitdata"}:
        raise ValueError(f"Unknown endec file type {kind!r}")
    return kind


def load(source: JsonSource, container_type: type = HitVec) -> Any:
    lines = _read_json_lines(source)
    if not lines:
        raise ValueError("Empty file")
    kind = lines[0].get("type") if isinstance(lines[0], dict) else None
    if kind == "Hitmaps":
        return _load_hitmaps_from_lines(lines, container_type)
    if kind == "Format":
        return _load_format_from_lines(lines)
    if kind == "Events":
        return _load_events_from_lines(lines, container_type)
    if kind == "Hitdata":
        return _load_hitdata_from_lines(lines)
    raise ValueError(f"Unknown endec file type {kind!r}")
