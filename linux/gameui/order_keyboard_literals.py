#!/usr/bin/env python3
"""Check the canonical keyboard pool or restore the legacy wheel literal order."""

import hashlib
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, word


def reorder(source, output, report_path):
    original = bytearray(open(source, 'rb').read())
    data = bytearray(original)
    sections, names = elf_sections(data)
    assert names.count('.rodata.str1.1') == names.count('.symtab') == 1
    pool_index = names.index('.rodata.str1.1')
    symbol_index = names.index('.symtab')
    pool = sections[pool_index]
    start, size = pool[4], pool[5]
    raw = bytes(data[start:start + size])
    moved = b'MWHEELUP\0MWHEELDOWN\0'
    old, end = 389, 547
    canonical_identity = hashlib.sha256(raw).hexdigest() == '76e4a46893ec026e1ce8f7494d9f78c41753bd09db04528f5377160308da07e3'
    assert size == 547
    if canonical_identity:
        assert raw[389:409] == moved
    else:
        assert raw[old:end].startswith(b'%s/kb_act.lst\0')
        assert raw[old:end].endswith(moved) and raw.count(moved) == 1
        preceding = raw[old:end - len(moved)]
        data[start + old:start + end] = moved + preceding

    symbols = sections[symbol_index]
    assert symbols[9] == 16

    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])

    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    if not canonical_identity:
        for position in range(old, end - len(moved)):
            mapping[position] = position + len(moved)
        for delta in range(len(moved)):
            mapping[end - len(moved) + delta] = old + delta
    changed = 0
    literal_relocations_checked = 0
    referenced = set()
    for section in sections:
        if section[1] != 9:  # SHT_REL
            continue
        assert section[9] == 8 and section[6] == symbol_index
        target = sections[section[7]]
        for rel_offset in range(section[4], section[4] + section[5], section[9]):
            offset, info = struct.unpack_from('<II', data, rel_offset)
            if symbol(info >> 8)[5] != pool_index:
                continue
            assert info & 255 == 1, 'unexpected literal relocation type'
            assert offset + 4 <= target[5]
            address = target[4] + offset
            value = word(data, address)
            if canonical_identity:
                assert value < size, 'out-of-pool literal addend'
                referenced.add(value)
                literal_relocations_checked += 1
            if value in mapping:
                struct.pack_into('<I', data, address, mapping[value])
                referenced.add(value)
                changed += 1
    if canonical_identity:
        assert {389,398} <= referenced and literal_relocations_checked >= 8
        assert data == original and changed == 0
    else:
        assert {old, end - len(moved), end - len(b'MWHEELDOWN\0')} <= referenced
        assert changed >= 8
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
        'moved_literals': [] if canonical_identity else ['MWHEELUP', 'MWHEELDOWN'],
        'profile': 'canonical-identity' if canonical_identity else 'legacy-wheel-rotation',
        'literal_relocations_checked': literal_relocations_checked,
        'input_pool_sha256': hashlib.sha256(raw).hexdigest(),
        'output_pool_sha256': hashlib.sha256(bytes(data[start:start+size])).hexdigest(),
        'whole_object_unchanged': data == original,
        'literal_offsets_before': [389,398] if canonical_identity else [end - len(moved), end - len(b'MWHEELDOWN\0')],
        'literal_offsets_after': [old, old + len(b'MWHEELUP\0')],
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout keyboard literals checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_keyboard_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
