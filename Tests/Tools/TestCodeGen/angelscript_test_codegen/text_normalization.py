"""UTF-8/BOM and newline normalization for fixture bytes."""

from __future__ import annotations


def utf8_bom_length(raw: bytes) -> int:
    return 3 if raw.startswith(b"\xef\xbb\xbf") else 0


def first_invalid_utf8_offset(raw: bytes, begin: int) -> int | None:
    try:
        raw[begin:].decode("utf-8")
        return None
    except UnicodeDecodeError:
        pass
    index = begin
    while index < len(raw):
        first = raw[index]
        if first <= 0x7F:
            index += 1
            continue
        if 0xC2 <= first <= 0xDF:
            length = 2
        elif 0xE0 <= first <= 0xEF:
            length = 3
        elif 0xF0 <= first <= 0xF4:
            length = 4
        else:
            return index
        if index + length > len(raw):
            return index
        for continuation in range(1, length):
            if not (0x80 <= raw[index + continuation] <= 0xBF):
                return index + continuation
        second = raw[index + 1]
        if (
            (first == 0xE0 and second < 0xA0)
            or (first == 0xED and second > 0x9F)
            or (first == 0xF0 and second < 0x90)
            or (first == 0xF4 and second > 0x8F)
        ):
            return index
        index += length
    return None


def normalize_container(raw: bytes) -> tuple[bytes, tuple[int, ...]]:
    begin = utf8_bom_length(raw)
    total = len(raw)
    cr = raw.find(0x0D, begin)
    if cr == -1:
        return raw[begin:], tuple(range(begin, total + 1))

    normalized = bytearray()
    raw_offsets: list[int] = []
    index = begin
    while cr != -1:
        if cr > index:
            normalized.extend(raw[index:cr])
            raw_offsets.extend(range(index, cr))
        normalized.append(0x0A)
        raw_offsets.append(cr)
        index = cr + 2 if cr + 1 < total and raw[cr + 1] == 0x0A else cr + 1
        cr = raw.find(0x0D, index)
    if index < total:
        normalized.extend(raw[index:total])
        raw_offsets.extend(range(index, total))
    raw_offsets.append(total)
    return bytes(normalized), tuple(raw_offsets)
