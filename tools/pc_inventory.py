#!/usr/bin/env python3
"""Inventory the unwrapped The Conquerors 1.0c PE image."""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
import math
import re
import struct
from collections import Counter, defaultdict
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Iterable

import capstone
import pefile

ASCII_STRING = re.compile(rb"[ -~]{4,}")
UTF16_STRING = re.compile(rb"(?:[ -~]\x00){4,}")
MSVC_DECORATED_NAME = re.compile(rb"^\.(\?[\x20-\x7e]{2,}?@@|[AHV][\x20-\x7e]{2,}?@@)\x00")


SEMANTIC_HINT_RULES: tuple[tuple[str, str], ...] = (
    ("World: end_of_new_game", "RGE_Game_World::new_game lifecycle"),
    ("World: after_players", "RGE_Game_World::new_game lifecycle"),
    ("World: after_gaia", "RGE_Game_World::new_game lifecycle"),
    ("World: after_new_map", "RGE_Game_World::new_game lifecycle"),
    ("World: new_game", "RGE_Game_World::new_game lifecycle"),
    ("World: after_player_update", "RGE_Game_World::new_game lifecycle"),
    ("World: after_player_random_start", "RGE_Game_World::new_game lifecycle"),
    ("World: after_map_gen", "RGE_Game_World::new_game lifecycle"),
    ("World: before_map_gen", "RGE_Game_World::new_game lifecycle"),
    ("World: before_map_gen", "RGE_Game_World::map_generation lifecycle"),
    ("World: after_map_gen", "RGE_Game_World::map_generation lifecycle"),
    ("World: after_player_update", "RGE_Game_World::map_generation lifecycle"),
    ("World: after_player_random_start", "RGE_Game_World::map_generation lifecycle"),
    ("RGE_RANDOM_MAP_MODULE::map startped", "RGE_RANDOM_MAP_MODULE lifecycle"),
    ("RGE_RANDOM_MAP_MODULE::module completed", "RGE_RANDOM_MAP_MODULE lifecycle"),
    ("Random Map land initilization", "random-map land initialization"),
    ("Random Map terrain initilization", "random-map terrain initialization"),
    ("Random Map object initilization", "random-map object initialization"),
    ("Random Map elevation initilization", "random-map elevation initialization"),
    ("Random Map shallows initilization", "random-map shallows initialization"),
    ("Initiating random map Script generation", "random-map script generation"),
    ("unrecognized command ignored", "random-map parser error handling"),
    ("Random Map calc land start", "random-map land-point calculation"),
    ("Invalid currentUpdateComputerPlayer", "tactical-AI computer-player update"),
    ("AIGroup ID=%d", "tactical-AI group-action trace"),
    ("AI Log file for Game Started", "AI game-log initialization"),
    ("Loading random game selected rule set", "random-game AI rule loading"),
    ("Computer Player, %s.", "AI player status reporting"),
    ("Human Player, %s.", "AI player status reporting"),
    ("ERROR DETASKING Unit #%d", "unit action detasking error"),
    ("Tasking Unit #%d to fish", "unit fishing-task planning"),
    ("Tasking group to attack targetID", "unit group attack-task planning"),
    ("Tasking group to random move", "unit group movement-task planning"),
    ("Gather Defense Units", "defense-group gathering"),
    ("Forward Builders", "forward-builder planning"),
    ("Buildlist Updating", "build-list update processing"),
    ("AI Script Error", "AI script error reporting"),
    ("Resource AI", "resource-AI subsystem"),
    ("Player #%d: Dislike", "diplomacy-AI attitude reporting"),
    ("view::view_function_terrain", "terrain-view function"),
    ("DATA\\FilterMaps.dat", "map filter-data loading"),
    ("DATA\\LightMaps.dat", "map light-data loading"),
    ("DATA\\LoqMaps.dat", "map opacity-data loading"),
    ("Full Map Buffer", "full-map buffer management"),
    ("Terrain Buffer", "terrain-buffer management"),
    ("send_zone_score_info", "zone score-information dispatch"),
    ("UNIT #%5d", "unit debug dump"),
    ("c:\\aoeunit.txt", "unit debug dump"),
    ("tpnl_obj::draw_score", "score-panel drawing"),
    ("health.shp", "unit health display asset loading"),
    ("Campaign Editor Screen", "campaign-editor screen"),
    ("Campaign Game Screen", "campaign-game screen"),
    ("Campaign Selection Screen", "campaign-selection screen"),
    ("Main Menu", "main-menu screen"),
    ("Scenario Editor Screen", "scenario-editor screen"),
    ("Scenario Editor Menu", "scenario-editor menu"),
    ("Scenario Difficulty Dialog", "scenario-difficulty dialog"),
    ("Multiplayer Save Game Screen", "multiplayer save-game screen"),
    ("Load Multiplayer Saved Game Screen", "multiplayer saved-game load screen"),
    ("One Button Tech Tree Screen", "one-button technology-tree screen"),
    ("Full Map Print Dialog", "full-map print dialog"),
    ("Full Map Print Status Dialog", "full-map print status dialog"),
    ("PlayerName Dialog", "player-name dialog"),
    ("Main Error Screen", "main error screen"),
    ("Terrain List Dialog", "terrain-list dialog"),
    ("TribeTechHelpScreen::draw_background_art", "technology-help screen drawing"),
    ("TribeTechHelpScreen::draw_highlight", "technology-help screen drawing"),
    ("TribeTechHelpScreen::draw_lines", "technology-help screen drawing"),
    ("TribeTechHelpScreen::draw_node_pic", "technology-help screen drawing"),
    ("TribeTechHelpScreen::draw_node_text", "technology-help screen drawing"),
    ("Screenshots\\MAP%03d.BMP", "map screenshot writing"),
    ("fps=%lu", "frame timing display"),
    ("Music Volume", "music-volume configuration"),
    ("Sound Volume", "sound-volume configuration"),
    ("MIDI MUSIC", "MIDI music configuration"),
    ("Default Age Of Empires Multiplayer Service", "default multiplayer service"),
    ("SESSIONS: Enumerate Available Sessions", "DirectPlay session enumeration"),
    ("ENUMPLAYER: DPID", "DirectPlay player enumeration"),
    ("DropDeadPlayer()", "dead-player removal"),
    ("Initialize Player List", "player-list initialization"),
    ("AddSelfPlayer", "self-player addition"),
    ("FastSend FAILED", "checked fast-send path"),
    ("MSGTYPE_MISSING_PLAYER", "missing-player message handling"),
    ("Highest commands per sec", "network command-rate reporting"),
    ("Attempting to retrieve multiplayer game options", "multiplayer option retrieval"),
    ("VoteDialog", "vote-dialog handling"),
    ("Strategy AI", "strategy-AI subsystem"),
    ("Emotional AI", "emotional-AI subsystem"),
    ("Diplomacy AI", "diplomacy-AI subsystem"),
    ("Common AI History File Started", "common-AI history logging"),
    ("Diamond Map Save Area", "diamond-map save area"),
    ("Tactical Commander", "tactical-commander interface"),
    ("commandlog - %d.%d.%d", "command-log handling"),
    ("%sgame\\campaign\\media\\", "campaign media path handling"),
    ("%sscenario.inf", "scenario metadata loading"),
    ("player%d.nfo", "player metadata handling"),
)


@dataclass
class FunctionRecord:
    address: int
    end: int
    size: int
    evidence: str
    call_targets: list[str]
    imports: list[str]
    strings: list[str]
    semantic_hints: list[str]


@dataclass
class StringRecord:
    address: int
    encoding: str
    length: int
    text: str


@dataclass
class TypeDescriptorRecord:
    address: int
    raw_name: str
    name: str
    hierarchy_addresses: list[str]
    vtable_addresses: list[str]


@dataclass
class VtableRecord:
    address: int
    class_address: str
    type_name: str
    size: int
    methods: list[str]


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    total = len(data)
    return -sum(value / total * math.log2(value / total) for value in Counter(data).values())


def decode_ascii(raw: bytes) -> str:
    return raw.decode("ascii", errors="replace")


def decode_utf16(raw: bytes) -> str:
    return raw.decode("utf-16le", errors="replace")


def normalize_newlines(text: str) -> str:
    return "".join("\r" if char == "\n" else char for char in text)


def undecorate_msvc_name(raw: str) -> str:
    value = raw[1:] if raw.startswith(".") else raw
    match = re.match(r"\?AV([\w$]+)@@", value)
    if match:
        return match.group(1)
    match = re.match(r"\?AW\d*@([\w$]+)@@", value)
    if match:
        return match.group(1)
    return value[:-2] if value.endswith("@@") else value


def pretty_value(address: int) -> str:
    return f"0x{address:08X}"


def section_payload(section: pefile.SectionStruct, data: bytes) -> bytes:
    return data[section.PointerToRawData : section.PointerToRawData + section.SizeOfRawData]


def section_for_rva(pe: pefile.PE, rva: int) -> pefile.SectionStruct | None:
    for section in pe.sections:
        if section.VirtualAddress <= rva < section.VirtualAddress + max(section.Misc_VirtualSize, section.SizeOfRawData):
            return section
    return None


def rva_to_offset(pe: pefile.PE, rva: int) -> int | None:
    section = section_for_rva(pe, rva)
    if section is None or rva - section.VirtualAddress >= section.SizeOfRawData:
        return None
    return section.PointerToRawData + (rva - section.VirtualAddress)


def rva_to_va(pe: pefile.PE, rva: int) -> int:
    return pe.OPTIONAL_HEADER.ImageBase + rva


def va_to_rva(pe: pefile.PE, va: int) -> int | None:
    image_base = pe.OPTIONAL_HEADER.ImageBase
    if va < image_base:
        return None
    return va - image_base


def section_name(section: pefile.SectionStruct) -> str:
    return section.Name.rstrip(b"\0").decode("ascii", errors="replace")


def get_section(pe: pefile.PE, name: str) -> pefile.SectionStruct | None:
    return next((section for section in pe.sections if section_name(section) == name), None)


def executable_sections(pe: pefile.PE) -> list[pefile.SectionStruct]:
    return [section for section in pe.sections if section.Characteristics & 0x00000020]


def section_data_at_va(pe: pefile.PE, data: bytes, va: int, size: int) -> bytes | None:
    rva = va_to_rva(pe, va)
    if rva is None:
        return None
    offset = rva_to_offset(pe, rva)
    if offset is None:
        return None
    return data[offset : offset + size]


def import_records(pe: pefile.PE) -> list[dict[str, object]]:
    records: list[dict[str, object]] = []
    if not hasattr(pe, "DIRECTORY_ENTRY_IMPORT"):
        return records
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        for import_item in entry.imports:
            name = import_item.name.decode("ascii", errors="replace") if import_item.name else f"ordinal_{import_item.ordinal}"
            records.append({"dll": entry.dll.decode("ascii", errors="replace"), "name": name, "iat_address": pretty_value(import_item.address)})
    return records


def find_strings(pe: pefile.PE, data: bytes) -> list[StringRecord]:
    strings: list[StringRecord] = []
    seen: set[int] = set()
    for section in pe.sections:
        if not section.Characteristics & 0x40000000:
            continue
        payload = section_payload(section, data)
        for pattern, encoding, decoder in (
            (ASCII_STRING, "ascii", decode_ascii),
            (UTF16_STRING, "utf16le", decode_utf16),
        ):
            for match in pattern.finditer(payload):
                raw = match.group(0)
                if len(raw) < 4:
                    continue
                address = rva_to_va(pe, section.VirtualAddress + match.start())
                if address in seen:
                    continue
                seen.add(address)
                strings.append(StringRecord(address=address, encoding=encoding, length=len(raw) if encoding == "ascii" else len(raw)//2, text=normalize_newlines(decoder(raw))))
    strings.sort(key=lambda item: item.address)
    return strings


def read_dwords_at(offset: int, data: bytes, count: int) -> tuple[int, ...]:
    if offset < 0 or offset + count * 4 > len(data):
        return ()
    return struct.unpack_from(f"<{count}I", data, offset)


def parse_type_descriptors(pe: pefile.PE, data: bytes) -> list[tuple[int, str, str]]:
    records: list[tuple[int, str, str]] = []
    executable_ranges = [(section.VirtualAddress, section.VirtualAddress + section.Misc_VirtualSize) for section in executable_sections(pe)]
    data_sections = [section for section in pe.sections if not section.Characteristics & 0x00000020]
    for section in data_sections:
        end = min(section.Misc_VirtualSize, section.SizeOfRawData)
        for offset in range(0, end - 8, 4):
            words = read_dwords_at(section.PointerToRawData + offset, data, 3)
            if len(words) != 3 or words[1] != 0:
                continue
            vtable_pointer_rva = words[0] - pe.OPTIONAL_HEADER.ImageBase
            if not any(start <= vtable_pointer_rva < end_rva for start, end_rva in executable_ranges):
                continue
            name_offset = section.PointerToRawData + offset + 8
            name_end = data.find(b"\0", name_offset, min(len(data), name_offset + 512))
            if name_end < 0:
                continue
            raw_name = data[name_offset:name_end]
            if not MSVC_DECORATED_NAME.match(raw_name):
                continue
            records.append((
                rva_to_va(pe, section.VirtualAddress + offset),
                raw_name.decode("ascii"),
                undecorate_msvc_name(raw_name.decode("ascii")),
            ))
    return records


def scan_referencing_addresses(pe: pefile.PE, data: bytes, target: int, search_sections: Iterable[pefile.SectionStruct]) -> list[int]:
    result: list[int] = []
    for section in search_sections:
        end = min(section.Misc_VirtualSize, section.SizeOfRawData)
        for offset in range(0, end - 4, 4):
            if struct.unpack_from("<I", data, section.PointerToRawData + offset)[0] != target:
                continue
            result.append(rva_to_va(pe, section.VirtualAddress + offset))
    return result


def in_executable(pe: pefile.PE, address: int) -> bool:
    rva = va_to_rva(pe, address)
    if rva is None:
        return False
    return any(section.VirtualAddress <= rva < section.VirtualAddress + section.Misc_VirtualSize for section in executable_sections(pe))


def complete_object_locator_records(pe: pefile.PE, data: bytes, type_descriptors: list[tuple[int, str, str]]) -> list[tuple[int, int, str]]:
    """Return approximate MSVC complete-object locators referring a type descriptor."""
    records: list[tuple[int, int, str]] = []
    data_sections = [section for section in pe.sections if not section.Characteristics & 0x00000020]
    for type_address, _, normalized_name in type_descriptors:
        for address in scan_referencing_addresses(pe, data, type_address, data_sections):
            offset = rva_to_offset(pe, address)
            if offset is None or offset < 12:
                continue
            header = read_dwords_at(offset - 12, data, 5)
            if len(header) != 5 or header[0] != 0:
                continue
            if header[4] == 0 or not in_executable(pe, header[4]):
                continue
            records.append((address, type_address, normalized_name))
    return records


def find_vtables(pe: pefile.PE, data: bytes, locators: list[tuple[int, int, str]]) -> list[VtableRecord]:
    records: list[VtableRecord] = []
    data_sections = [section for section in pe.sections if not section.Characteristics & 0x00000020]
    for locator_address, type_address, type_name in locators:
        for reference in scan_referencing_addresses(pe, data, locator_address, data_sections):
            offset = rva_to_offset(pe, reference)
            if offset is None:
                continue
            methods: list[int] = []
            cursor = offset + 4
            while True:
                value = struct.unpack_from("<I", data, cursor)[0]
                if not in_executable(pe, value):
                    break
                methods.append(value)
                cursor += 4
            if len(methods) < 1:
                continue
            records.append(VtableRecord(address=reference, class_address=pretty_value(type_address), type_name=type_name, size=len(methods), methods=[pretty_value(value) for value in methods]))
    records.sort(key=lambda item: item.address)
    return records


def infer_functions(pe: pefile.PE, data: bytes, strings: list[StringRecord], imports: list[dict[str, object]]) -> list[FunctionRecord]:
    starts_by_evidence: dict[int, set[str]] = defaultdict(set)
    starts_by_evidence[pe.OPTIONAL_HEADER.AddressOfEntryPoint + pe.OPTIONAL_HEADER.ImageBase].add("image_entry")

    import_names = {int(record["iat_address"], 16): f"{record['dll']}!{record['name']}" for record in imports}
    strings_by_address = {record.address: record.text for record in strings}
    semantic_hints_by_string = {text_value: (hint,) for text_value, hint in SEMANTIC_HINT_RULES}

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    for section in executable_sections(pe):
        start_va = rva_to_va(pe, section.VirtualAddress)
        end_va = start_va + section.Misc_VirtualSize
        payload = section_payload(section, data)[: section.Misc_VirtualSize]
        for instruction in md.disasm(payload, start_va):
            mnemonic = instruction.mnemonic.lower()
            if mnemonic != "call":
                continue
            if not instruction.operands or instruction.op_str.count(",") != 0:
                continue
            if instruction.op_str.startswith("#"):
                continue
            match = re.match(r"^(?:dword ptr \[)?(?:cs:)?([0-9a-fA-Fx]+)", instruction.op_str)
            if not match:
                continue
            try:
                target = int(match.group(1), 16)
            except ValueError:
                continue
            if start_va <= target < end_va and (mnemonic == "call" or abs(target - instruction.address) > 16):
                starts_by_evidence[target].add("direct_call")

    # Pointer-sized data words aimed into executable sections recover callback
    # and vtable-style entry points that do not appear as direct E8 targets.

    for section in pe.sections:
        if section.Characteristics & 0x00000020:
            continue
        section_end = min(section.Misc_VirtualSize, section.SizeOfRawData)
        for offset in range(0, section_end - 4, 4):
            value = struct.unpack_from('<I', data, section.PointerToRawData + offset)[0]
            if in_executable(pe, value):
                starts_by_evidence[value].add('data_pointer')
    # Common MSVC prologues provide additional evidence when a direct call is missed.
    for section in executable_sections(pe):
        start_va = rva_to_va(pe, section.VirtualAddress)
        payload = section_payload(section, data)[: section.Misc_VirtualSize]
        for pattern, evidence in (
            (b"\x55\x8b\xec", "msvc_push_ebp_mov_ebp_esp"),
            (b"\x56\x8b\xf1", "msvc_push_esi_mov_esi_ecx"),
        ):
            cursor = payload.find(pattern)
            while cursor >= 0:
                boundary = cursor
                while boundary > 0 and payload[boundary - 1] == 0x90:
                    boundary -= 1
                if (
                    boundary == 0
                    or payload[boundary - 1] == 0xC3
                    or payload[boundary - 1] == 0xCC
                    or (boundary >= 3 and payload[boundary - 3] == 0xC2)
                ):
                    starts_by_evidence[start_va + cursor].add(evidence)
                cursor = payload.find(pattern, cursor + 1)

    ordered_starts = sorted(starts_by_evidence)
    function_records: list[FunctionRecord] = []

    for index, start in enumerate(ordered_starts):
        section = section_for_rva(pe, start - pe.OPTIONAL_HEADER.ImageBase)
        if section is None or not section.Characteristics & 0x00000020:
            continue
        section_end_va = rva_to_va(pe, section.VirtualAddress + section.Misc_VirtualSize)
        end = ordered_starts[index + 1] if index + 1 < len(ordered_starts) else section_end_va
        end = min(end, section_end_va)
        if end <= start:
            continue
        offset = rva_to_offset(pe, start - pe.OPTIONAL_HEADER.ImageBase)
        if offset is None:
            continue
        payload = data[offset : min(len(data), offset + (end - start))]
        call_targets: set[str] = set()
        imports_used: set[str] = set()
        referenced_strings: set[str] = set()
        semantic_hints: set[str] = set()
        for instruction in md.disasm(payload, start):
            mnemonic = instruction.mnemonic.lower()
            op_text = instruction.op_str
            if mnemonic in {"call", "jmp"}:
                if op_text.startswith("0x"):
                    try:
                        target = int(op_text.split()[0], 16)
                    except ValueError:
                        continue
                    if in_executable(pe, target):
                        call_targets.add(pretty_value(target))
                elif op_text.startswith("dword ptr [0x"):
                    match = re.search(r"\[0x([0-9a-fA-F]+)", op_text)
                    if match:
                        address = int(match.group(1), 16)
                        if address in import_names:
                            imports_used.add(import_names[address])

            for operand in instruction.operands:
                if operand.type == capstone.x86.X86_OP_IMM:
                    value = operand.imm
                elif operand.type == capstone.x86.X86_OP_MEM:
                    value = operand.mem.disp
                else:
                    continue

                if value in strings_by_address:
                    referenced_text = strings_by_address[value]
                    referenced_strings.add(referenced_text)
                    semantic_hints.update(semantic_hints_by_string.get(referenced_text, ()))
                    for needle, hint in SEMANTIC_HINT_RULES:
                        if needle in referenced_text:
                            semantic_hints.add(hint)
        function_records.append(FunctionRecord(
            address=start,
            end=end,
            size=end - start,
            evidence=",".join(sorted(starts_by_evidence[start])),
            call_targets=[pretty_value(target) for target in sorted(int(value, 16) for value in call_targets)],
            imports=sorted(imports_used),
            strings=sorted(referenced_strings),
            semantic_hints=sorted(semantic_hints),
        ))

    return function_records


def write_json(path: Path, value: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def write_csv(path: Path, records: list[object], fieldnames: list[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fieldnames)
        writer.writeheader()
        for record in records:
            writer.writerow(asdict(record))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", nargs="?", type=Path, default=Path("orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe"))
    parser.add_argument("--output-dir", type=Path, default=Path("artifacts/pc"))
    args = parser.parse_args()

    data = args.binary.read_bytes()
    pe = pefile.PE(str(args.binary))

    imports = import_records(pe)
    strings = find_strings(pe, data)
    type_descriptors = parse_type_descriptors(pe, data)
    locators = complete_object_locator_records(pe, data, type_descriptors)
    vtables = find_vtables(pe, data, locators)
    functions = infer_functions(pe, data, strings, imports)
    evidence_histogram: Counter[str] = Counter()
    for record in functions:
        for evidence_name in record.evidence.split(","):
            evidence_histogram[evidence_name] += 1

    semantic_anchor_records = [
        {
            "address": pretty_value(record.address),
            "end": pretty_value(record.end),
            "size": record.size,
            "evidence": record.evidence,
            "call_targets": record.call_targets,
            "imports": record.imports,
            "strings": record.strings,
            "semantic_hints": record.semantic_hints,
        }
        for record in functions
        if record.semantic_hints
    ]

    sections = []
    for section in pe.sections:
        payload = section_payload(section, data)
        sections.append({
            "name": section_name(section),
            "virtual_address": pretty_value(rva_to_va(pe, section.VirtualAddress)),
            "virtual_size": section.Misc_VirtualSize,
            "raw_size": section.SizeOfRawData,
            "raw_offset": f"0x{section.PointerToRawData:X}",
            "characteristics": f"0x{section.Characteristics:08X}",
            "entropy": round(entropy(payload), 6),
        })

    manifest = {
        "schema_version": 1,
        "binary": args.binary.name,
        "byte_size": len(data),
        "sha256": sha256(args.binary),
        "image_base": pretty_value(pe.OPTIONAL_HEADER.ImageBase),
        "entry_point": pretty_value(rva_to_va(pe, pe.OPTIONAL_HEADER.AddressOfEntryPoint)),
        "machine": "i386",
        "sections": sections,
        "import_count": len(imports),
        "string_count": len(strings),
        "function_candidate_count": len(functions),
        "high_confidence_function_count": sum(
            "direct_call" in record.evidence or "image_entry" in record.evidence
            for record in functions
        ),
        "function_candidate_string_reference_count": sum(
            bool(record.strings) for record in functions
        ),
        "semantic_function_candidate_count": sum(
            bool(record.semantic_hints) for record in functions
        ),
        "semantic_anchor_count": len(semantic_anchor_records),
        "semantic_anchor_artifact": "semantic_anchors.json",
        "referenced_string_count": sum(len(record.strings) for record in functions),
        "semantic_hint_count": sum(len(record.semantic_hints) for record in functions),
        "evidence_histogram": dict(sorted(evidence_histogram.items())),
        "rtti_detection_status": "no MSVC type descriptors were found by the heuristic scanner",
        "rtti_type_descriptor_count": len(type_descriptors),
        "rtti_complete_object_locator_count": len(locators),
        "rtti_vtable_count": len(vtables),
    }

    semantic_anchor_document = {
        "schema_version": 1,
        "binary": args.binary.name,
        "sha256": sha256(args.binary),
        "candidate_count": len(semantic_anchor_records),
        "records": semantic_anchor_records,
    }
    semantic_anchor_path = args.output_dir / "semantic_anchors.json"
    write_json(semantic_anchor_path, semantic_anchor_document)
    manifest["semantic_anchor_sha256"] = sha256(semantic_anchor_path)

    output_dir = args.output_dir
    write_json(output_dir / "manifest.json", manifest)

    function_rows = [
        {
            "address": pretty_value(record.address),
            "end": pretty_value(record.end),
            "size": record.size,
            "evidence": record.evidence,
            "call_targets": ";".join(record.call_targets),
            "imports": ";".join(record.imports),
            "strings": json.dumps(record.strings, ensure_ascii=False),
            "semantic_hints": json.dumps(record.semantic_hints, ensure_ascii=False),
        }
        for record in functions
    ]
    with (output_dir / "functions.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=[
            "address",
            "end",
            "size",
            "evidence",
            "call_targets",
            "imports",
            "strings",
            "semantic_hints",
        ])
        writer.writeheader()
        writer.writerows(function_rows)

    string_rows = [
        {
            "address": pretty_value(record.address),
            "encoding": record.encoding,
            "length": record.length,
            "text": record.text,
        }
        for record in strings
    ]
    with (output_dir / "strings.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["address", "encoding", "length", "text"])
        writer.writeheader()
        writer.writerows(string_rows)

    rtti_rows = [
        {
            "address": pretty_value(type_address),
            "raw_name": raw_name,
            "normalized_name": normalized_name,
        }
        for type_address, raw_name, normalized_name in type_descriptors
    ]
    with (output_dir / "rtti_types.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["address", "raw_name", "normalized_name"])
        writer.writeheader()
        writer.writerows(rtti_rows)

    vtable_rows = [
        {
            "address": pretty_value(record.address),
            "class_address": record.class_address,
            "type_name": record.type_name,
            "size": record.size,
            "methods": ";".join(record.methods),
        }
        for record in vtables
    ]
    with (output_dir / "rtti_vtables.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=["address", "class_address", "type_name", "size", "methods"])
        writer.writeheader()
        writer.writerows(vtable_rows)

    write_json(output_dir / "imports.json", imports)

    print(json.dumps(manifest, indent=2))


if __name__ == "__main__":
    main()
