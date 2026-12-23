#!/usr/bin/env python3
"""Restore original Taskbar mergeable-string order.

The original control flow tests notmulti before notsingle. Accept either
emitted pool order and retain that original linked order; this derived object
adjusts only the pool entries and their section-relative REL addends.
The original linked pool also places EditablePanel after the menu-button
names, so that existing suffix is permuted within the same object.
"""

import hashlib
import json
import itertools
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
    literals = [('notmulti', b'notmulti\0'), ('notsingle', b'notsingle\0'),
                ('notsteam', b'notsteam\0')]
    old = 496
    replacement = b''.join(value for name, value in literals)
    assert size == 1685 and all(raw.count(value) == 1 for name, value in literals)
    assert raw[old:old + len(replacement)] in {
        b''.join(values) for values in itertools.permutations(value for name, value in literals)
    }, 'expected the three complete menu-filter strings in the guarded pool range'
    data[start + old:start + old + len(replacement)] = replacement
    tail_start, tail_end = 1616, 1685
    panel = b'vgui::EditablePanel\0'
    controls = b'ActivateGameUI\0GameMenuButton\0PlatformMenuButton\0'
    assert raw[tail_start:tail_end] == panel + controls
    assert raw.count(panel) == 1
    data[start + tail_start:start + tail_end] = controls + panel

    symbols = sections[symbol_index]
    assert symbols[9] == 16
    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])
    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    before = {name: raw.index(value) for name, value in literals}
    after = {}
    position = old
    for name, value in literals:
        after[name] = position
        position += len(value)
    mapping = {}
    for name, value in literals:
        for delta in range(len(value)):
            mapping[before[name] + delta] = after[name] + delta
    for delta in range(len(panel)):
        mapping[tail_start + delta] = tail_end - len(panel) + delta
    for position in range(tail_start + len(panel), tail_end):
        mapping[position] = position - len(panel)
    changed = 0
    checked = 0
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
                checked += 1
                changed += mapping[value] != value
    assert set(before.values()) | {tail_start, tail_start + len(panel)} <= referenced
    assert checked >= 6 and changed >= 4 and source != output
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
        'relocation_references_checked': checked,
        'string_offsets_before': before,
        'string_offsets_after': after,
        'tail_literal_offset_before': tail_start,
        'tail_literal_offset_after': tail_end - len(panel),
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout Taskbar literals checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_taskbar_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
