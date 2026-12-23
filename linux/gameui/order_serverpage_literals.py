#!/usr/bin/env python3
"""Restore original server-page PropertyPage literal order in a Scout object."""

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
    leading = b'vgui::PropertyPage\0'
    following = b'\0'.join((
        b'CheckButtonChecked', b'MapList', b'tutor_enable',
        b'#CStrike_Tutor_Enabled', b'CheckButtonTutor', b'Enable bots',
        b'EnableBotsCheck', b'Enable Steam Networking',
        b'EnableSteamNetworkingCheck', b''))
    old, end = 312, 490
    assert size == 502 and raw[old:end] == leading + following
    assert raw.count(leading) == 1
    data[start + old:start + end] = following + leading

    symbols = sections[symbol_index]
    assert symbols[9] == 16
    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])
    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    for delta in range(len(leading)):
        mapping[old + delta] = end - len(leading) + delta
    for position in range(old + len(leading), end):
        mapping[position] = position - len(leading)
    changed = 0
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
            if value in mapping:
                struct.pack_into('<I', data, address, mapping[value])
                referenced.add(value)
                changed += 1
    assert old in referenced and old + len(leading) in referenced
    assert changed >= 10 and source != output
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
        'moved_literal': 'vgui::PropertyPage',
        'literal_offset_before': old,
        'literal_offset_after': end - len(leading),
        'other_literals_shifted_by': -len(leading),
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout server-page literal order checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_serverpage_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
