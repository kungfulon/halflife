#!/usr/bin/env python3
"""Restore the original OptionsSubAdvanced mergeable literal pool.

Preserve the legacy adjacent-pair profile. The exact command-first pool has a
separate full-hash-pinned permutation yielding the same canonical pool. Only
string storage and actual section-relative REL address addends are adjusted;
all complete NUL targets, ELF records and other bytes must remain unchanged.
"""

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
    first = b'ContentlockButton\0'
    second = b'ContentControl\0'
    new_profile = hashlib.sha256(raw).hexdigest() == 'faefbca042ab80ce87834580642180c3cb386d09976b5f49dba803110322bf5a'
    if new_profile:
        assert size == 379
        assert raw[99:114] == second and raw[208:226] == first
        assert raw[98] == raw[113] == raw[207] == 0
        replacement = raw[:99] + raw[114:208] + raw[99:114] + raw[208:]
        assert hashlib.sha256(replacement).hexdigest() == '3c2d8f3d9ee9a2a8038b49d39beee57148b94204f79e2f80c6e47b53fa939068'
        data[start:start + size] = replacement
        mapping = dict((99+i,193+i) for i in range(15))
        mapping.update(dict((114+i,99+i) for i in range(94)))
        before_offsets = {'ContentlockButton':208,'ContentControl':99}
        after_offsets = {'ContentlockButton':208,'ContentControl':193}
    else:
        old = raw.index(first + second)
        assert old == 193 and size == 379
        assert raw.count(first) == raw.count(second) == 1
        replacement = second + first
        assert len(replacement) == len(first + second)
        data[start + old:start + old + len(replacement)] = replacement
        mapping = {}
        for delta in range(len(first)):
            mapping[old + delta] = old + len(second) + delta
        for delta in range(len(second)):
            mapping[old + len(first) + delta] = old + delta
        before_offsets = {'ContentlockButton':old,'ContentControl':old + len(first)}
        after_offsets = {'ContentControl':old,'ContentlockButton':old + len(second)}

    symbols = sections[symbol_index]
    assert symbols[9] == 16
    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])
    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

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
            if new_profile:
                assert value < size, 'out-of-pool literal addend'
            if value in mapping:
                struct.pack_into('<I', data, address, mapping[value])
                referenced.add(value)
                changed += 1
    if new_profile:
        assert 99 in referenced and any(114 <= x < 208 for x in referenced)
    else:
        assert old in referenced and old + len(first) in referenced
    assert changed >= 2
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
        'string_offsets_before': before_offsets,
        'string_offsets_after': after_offsets,
        'profile': 'command-first-exact' if new_profile else 'legacy-adjacent',
        'input_pool_sha256': hashlib.sha256(raw).hexdigest(),
        'output_pool_sha256': hashlib.sha256(bytes(data[start:start+size])).hexdigest(),
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout Options literals checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_options_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
