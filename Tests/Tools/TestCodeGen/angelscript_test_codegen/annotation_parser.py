"""Strip typed fixture annotations and project compact authored-origin spans."""

from __future__ import annotations

from dataclasses import dataclass, replace

from .model import (
    CodegenDiagnostic,
    CodegenError,
    OriginSpan,
    ParsedAnnotations,
    ParsedBreakpoint,
    ParsedPoint,
    ParsedRange,
    ParsedVersion,
)


@dataclass
class _OpenRange:
    name: str
    begin: int
    marker_offset: int


def _matches(data: bytes, offset: int, text: bytes) -> bool:
    return 0 <= offset <= len(data) - len(text) and data[offset : offset + len(text)] == text


def _find_marker_end(data: bytes, begin: int) -> int | None:
    index = data.find(b" */", begin)
    return None if index == -1 else index


def _parse_marker_words(data: bytes, begin: int, end: int) -> tuple[str, str] | None:
    separator = -1
    for index in range(begin, end):
        if data[index] == 0x20:
            separator = index
            break
        if data[index] < 0x21 or data[index] > 0x7E:
            return None
    if separator <= begin or separator + 1 >= end:
        return None
    for index in range(separator + 1, end):
        if data[index] < 0x21 or data[index] > 0x7E:
            return None
    directive = data[begin:separator].decode("ascii")
    name = data[separator + 1 : end].decode("ascii")
    return directive, name


def _body_offsets(version: ParsedVersion) -> tuple[int, ...]:
    if len(version.authored_offsets) == len(version.body) + 1:
        return version.authored_offsets
    begin = version.authored_body_offset
    return tuple(range(begin, begin + len(version.body) + 1))


def _make_error(
    code: str,
    message: str,
    version: ParsedVersion,
    authored_offset: int,
) -> CodegenDiagnostic:
    return CodegenDiagnostic(
        code=code,
        source_path="",
        line=version.authored_body_line,
        byte_offset=authored_offset,
        version_tag=version.tag or None,
        message=message,
    )


def _compress_spans(pairs: list[tuple[int, int]]) -> tuple[OriginSpan, ...]:
    if not pairs:
        return ()
    spans: list[OriginSpan] = []
    clean_begin, authored_begin = pairs[0]
    length = 1
    for clean_offset, authored_offset in pairs[1:]:
        if (
            clean_offset == clean_begin + length
            and authored_offset == authored_begin + length
        ):
            length += 1
            continue
        spans.append(OriginSpan(clean_begin, authored_begin, length))
        clean_begin = clean_offset
        authored_begin = authored_offset
        length = 1
    spans.append(OriginSpan(clean_begin, authored_begin, length))
    return tuple(spans)


def _append_span_range(
    spans: list[OriginSpan],
    clean_start: int,
    offsets: tuple[int, ...],
    body_start: int,
    body_end: int,
) -> None:
    count = body_end - body_start
    if count <= 0:
        return
    first_authored = offsets[body_start]
    if offsets[body_end - 1] - first_authored == count - 1:
        if spans:
            prev = spans[-1]
            if (
                prev.clean_begin + prev.length == clean_start
                and prev.authored_begin + prev.length == first_authored
            ):
                spans[-1] = OriginSpan(prev.clean_begin, prev.authored_begin, prev.length + count)
                return
        spans.append(OriginSpan(clean_start, first_authored, count))
        return

    run_clean = clean_start
    run_authored = first_authored
    run_len = 1
    for step in range(1, count):
        next_authored = offsets[body_start + step]
        if next_authored == run_authored + run_len:
            run_len += 1
        else:
            if spans:
                prev = spans[-1]
                if (
                    prev.clean_begin + prev.length == run_clean
                    and prev.authored_begin + prev.length == run_authored
                ):
                    spans[-1] = OriginSpan(prev.clean_begin, prev.authored_begin, prev.length + run_len)
                else:
                    spans.append(OriginSpan(run_clean, run_authored, run_len))
            else:
                spans.append(OriginSpan(run_clean, run_authored, run_len))
            run_clean = clean_start + step
            run_authored = next_authored
            run_len = 1
    if spans:
        prev = spans[-1]
        if (
            prev.clean_begin + prev.length == run_clean
            and prev.authored_begin + prev.length == run_authored
        ):
            spans[-1] = OriginSpan(prev.clean_begin, prev.authored_begin, prev.length + run_len)
            return
    spans.append(OriginSpan(run_clean, run_authored, run_len))


def parse_annotations(version: ParsedVersion) -> ParsedVersion:
    data = version.body
    offsets = _body_offsets(version)
    first_marker = data.find(b"/** @")
    if first_marker == -1:
        spans: list[OriginSpan] = []
        _append_span_range(spans, 0, offsets, 0, len(data))
        return replace(
            version,
            authored_offsets=offsets,
            clean_source=data,
            annotations=ParsedAnnotations(points=(), breakpoints=(), ranges=()),
            origin_spans=tuple(spans),
            authored_end=offsets[-1],
        )

    clean = bytearray()
    spans = []
    points: list[ParsedPoint] = []
    breakpoints: list[ParsedBreakpoint] = []
    ranges: list[ParsedRange] = []
    open_ranges: list[_OpenRange] = []
    point_names: set[str] = set()
    breakpoint_names: set[str] = set()
    range_names: set[str] = set()
    errors: list[CodegenDiagnostic] = []
    index = 0
    total = len(data)
    marker = first_marker

    while index < total:
        if marker == -1:
            _append_span_range(spans, len(clean), offsets, index, total)
            clean.extend(data[index:total])
            break
        if marker > index:
            _append_span_range(spans, len(clean), offsets, index, marker)
            clean.extend(data[index:marker])
            index = marker

        if index + 6 <= total and data[index + 5] == 0x40:  # b"/** @@"
            marker_end = _find_marker_end(data, index + 6)
            if marker_end is None:
                errors.append(
                    _make_error(
                        "MalformedAnnotationMarker",
                        "Escaped annotation text must end with ' */'.",
                        version,
                        offsets[index],
                    )
                )
                break
            after_marker = marker_end + 3
            _append_span_range(spans, len(clean), offsets, index, index + 5)
            clean.extend(data[index : index + 5])
            _append_span_range(spans, len(clean), offsets, index + 6, after_marker)
            clean.extend(data[index + 6 : after_marker])
            index = after_marker
            marker = data.find(b"/** @", index)
            continue

        marker_end = _find_marker_end(data, index + 5)
        if marker_end is None:
            errors.append(
                _make_error(
                    "MalformedAnnotationMarker",
                    "Annotation markers must end with ' */'.",
                    version,
                    offsets[index],
                )
            )
            break

        words = _parse_marker_words(data, index + 5, marker_end)
        if words is None:
            errors.append(
                _make_error(
                    "MalformedAnnotationMarker",
                    "Annotation markers require one directive and one non-whitespace name.",
                    version,
                    offsets[index],
                )
            )
            index = marker_end + 3
            marker = data.find(b"/** @", index)
            continue

        directive, name = words
        clean_offset = len(clean)
        if directive == "point":
            if name in point_names:
                errors.append(
                    _make_error(
                        "DuplicatePoint",
                        "Point names must be unique within one source version.",
                        version,
                        offsets[index],
                    )
                )
            else:
                point_names.add(name)
                points.append(ParsedPoint(name, clean_offset))
        elif directive == "breakpoint":
            if name in breakpoint_names:
                errors.append(
                    _make_error(
                        "DuplicateBreakpoint",
                        "Breakpoint names must be unique within one source version.",
                        version,
                        offsets[index],
                    )
                )
            else:
                breakpoint_names.add(name)
                breakpoints.append(ParsedBreakpoint(name, clean_offset))
        elif directive == "range-begin":
            if name in range_names or any(item.name == name for item in open_ranges):
                errors.append(
                    _make_error(
                        "DuplicateRange",
                        "Range names must be unique within one source version.",
                        version,
                        offsets[index],
                    )
                )
            else:
                open_ranges.append(_OpenRange(name, clean_offset, offsets[index]))
        elif directive == "range-end":
            matching = next(
                (position for position, item in enumerate(open_ranges) if item.name == name),
                None,
            )
            if matching is None:
                errors.append(
                    _make_error(
                        "MissingRangeBegin",
                        "A range end must match an earlier open range.",
                        version,
                        offsets[index],
                    )
                )
            elif matching != len(open_ranges) - 1:
                errors.append(
                    _make_error(
                        "CrossingRange",
                        "Ranges may nest but must not cross.",
                        version,
                        offsets[index],
                    )
                )
                open_ranges.pop(matching)
            else:
                opened = open_ranges.pop()
                range_names.add(opened.name)
                ranges.append(ParsedRange(opened.name, opened.begin, clean_offset))
        else:
            errors.append(
                _make_error(
                    "UnknownAnnotationDirective",
                    "The annotation directive is not supported by v1.",
                    version,
                    offsets[index],
                )
            )
        index = marker_end + 3
        marker = data.find(b"/** @", index)

    for opened in open_ranges:
        errors.append(
            _make_error(
                "MissingRangeEnd",
                "Every range begin must have a matching range end.",
                version,
                offsets[-1],
            )
        )

    if errors:
        raise CodegenError("Fixture annotation protocol is invalid.", tuple(errors))

    authored_end = offsets[-1]
    return replace(
        version,
        authored_offsets=offsets,
        clean_source=bytes(clean),
        annotations=ParsedAnnotations(
            points=tuple(points),
            breakpoints=tuple(breakpoints),
            ranges=tuple(ranges),
        ),
        origin_spans=tuple(spans),
        authored_end=authored_end,
    )
