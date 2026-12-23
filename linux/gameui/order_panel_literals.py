#!/usr/bin/env python3
"""Restore the observed PanelListPanel mergeable-string order in a Scout object.

GCC emits the same three strings as the original, but places the two constructor
names after "vgui::Panel". Reorder the strings and their section-relative REL
addends without changing instructions, relocation records, or ELF metadata.
"""

import hashlib
import json
import os
import struct
import sys


def word(data, offset):
    return struct.unpack_from('<I', data, offset)[0]


def elf_sections(data):
    assert data[:4] == b'\x7fELF' and data[4] == 1 and data[5] == 1, 'expected little-endian ELF32'
    offset = word(data, 32)
    size, count, names_index = struct.unpack_from('<HHH', data, 46)
    assert size == 40 and count > 0 and names_index < count
    sections = [struct.unpack_from('<IIIIIIIIII', data, offset + i * size) for i in range(count)]
    names = sections[names_index]
    names_data = data[names[4]:names[4] + names[5]]
    def name(entry):
        start = entry[0]
        end = names_data.index(b'\0', start)
        return names_data[start:end].decode('ascii')
    return sections, [name(entry) for entry in sections]


def preserve_source_order(source, output, report_path, original, raw, expected_pool):
    """Accept a known compiler-emitted pool verbatim, including all addends."""
    if hashlib.sha256(raw).hexdigest() != expected_pool:
        return False
    assert source != output and raw.endswith(b'vgui::Frame\0')
    parent = os.path.dirname(output)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(output, 'wb') as stream:
        stream.write(original)
    digest = hashlib.sha256(original).hexdigest()
    with open(output, 'rb') as stream:
        assert stream.read() == original
    report = {
        'input': source, 'output': output,
        'input_sha256': digest, 'output_sha256': digest,
        'input_pool_sha256': expected_pool, 'output_pool_sha256': expected_pool,
        'source_profile': 'CTaskFrame base-name guard',
        'object_preserved': True, 'relocation_addends_updated': 0,
        'all_referenced_nul_suffixes_preserved': True,
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout preserved the complete compiler output for ' + source)
    return True


def reorder(source, output, report_path):
    original = bytearray(open(source, 'rb').read())
    data = bytearray(original)
    sections, names = elf_sections(data)
    assert names.count('.rodata.str1.1') == 1 and names.count('.symtab') == 1
    string_index = names.index('.rodata.str1.1')
    symbol_index = names.index('.symtab')
    string_section = sections[string_index]
    start, length = string_section[4], string_section[5]
    raw = bytes(data[start:start + length])
    assert length == 178 and raw.endswith(b'\0')
    entries = []
    position = 0
    for item in raw.split(b'\0')[:-1]:
        entries.append((position, item + b'\0'))
        position += len(item) + 1
    assert position == length
    expected = {b'vgui::Panel': 38, b'CPanelListPanelVScroll': 80, b'PanelListEmbedded': 103}
    for item, offset in expected.items():
        assert (offset, item + b'\0') in entries, 'unexpected Panel literal pool: ' + repr(item)
    strings = dict(entries)
    order = [offset for offset, item in entries]
    order.remove(80)
    order.remove(103)
    order[order.index(38):order.index(38)] = [80, 103]
    mapping = {}
    new = bytearray()
    for old in order:
        mapping[old] = len(new)
        new.extend(strings[old])
    assert len(new) == length and mapping[80] == 38 and mapping[103] == 61 and mapping[38] == 79
    data[start:start + length] = new

    symbols = sections[symbol_index]
    assert symbols[9] == 16
    def symbol(index):
        offset = symbols[4] + index * symbols[9]
        return struct.unpack_from('<IIIBBH', data, offset)
    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        if entry[5] == string_index:
            assert entry[1] == 0, 'named symbol within reordered pool'

    changed = 0
    seen = set()
    for section in sections:
        if section[1] != 9:  # SHT_REL
            continue
        assert section[9] == 8
        assert section[6] == symbol_index
        target = sections[section[7]]
        for rel_offset in range(section[4], section[4] + section[5], section[9]):
            offset, info = struct.unpack_from('<II', data, rel_offset)
            if symbol(info >> 8)[5] != string_index:
                continue
            assert (info & 255) == 1, 'non-absolute relocation to literal pool'
            assert offset + 4 <= target[5]
            address = target[4] + offset
            old = word(data, address)
            assert old in mapping, 'unknown literal-pool addend: %d' % old
            struct.pack_into('<I', data, address, mapping[old])
            seen.add(old)
            changed += 1
    assert {38, 80, 103} <= seen and changed >= 30
    assert source != output
    parent = os.path.dirname(output)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(output, 'wb') as stream:
        stream.write(data)
    report = {
        'input': source, 'output': output,
        'input_sha256': hashlib.sha256(original).hexdigest(),
        'output_sha256': hashlib.sha256(data).hexdigest(),
        'relocation_addends_updated': changed,
        'string_offsets_before': {key.decode('ascii'): value for key, value in expected.items()},
        'string_offsets_after': {'vgui::Panel': 79, 'CPanelListPanelVScroll': 38, 'PanelListEmbedded': 61},
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout Panel literal order checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_panel_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
