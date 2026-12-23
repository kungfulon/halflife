#!/usr/bin/env python3
"""Move the existing CD-key Frame literal to its original linked pool position."""

import hashlib
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, preserve_source_order, word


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
    # The base-name guard puts vgui::Frame last. The linker merges the
    # shared string and the final read-only section already matches.
    if size == 338 and preserve_source_order(
            source, output, report_path, original, raw,
            '324f019b9876eddb2b8eedb8b382b9c8b327420000809aa075aab847845c6e94'):
        return
    # MessageBox now precedes TextEntry in compiler and exception record order.
    if size == 338 and preserve_source_order(
            source, output, report_path, original, raw,
            '5544c802db3f2b67c415d751781e76787ebcbfa52678f530ba992101aa3433d8'):
        return
    leading = b'vgui::Frame\0'
    following = b'\0'.join((
        b'TextChanged', b'panel', b'-forcevalve', b'#GameUI_OK',
        b'OKButton', b'#GameUI_Quit', b'CancelButton', b'Entry1', b'Entry2',
        b'Entry3', b'Entry4', b'Entry5',
        b'Resource/CDKeyEntryDialog.res', b''))
    old = 185
    assert size == 338 and raw[old:] == leading + following
    assert raw.count(leading) == 1
    data[start + old:start + size] = following + leading

    symbols = sections[symbol_index]
    assert symbols[9] == 16
    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])
    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    for delta in range(len(leading)):
        mapping[old + delta] = size - len(leading) + delta
    for position in range(old + len(leading), size):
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
        'moved_literal': 'vgui::Frame',
        'literal_offset_before': old,
        'literal_offset_after': size - len(leading),
        'other_literals_shifted_by': -len(leading),
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout CD-key literal order checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_cdkey_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
