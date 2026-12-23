#!/usr/bin/env python3
"""Restore hash-guarded mergeable-float emission orders."""

import hashlib
import binascii
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, word


SPECS = {
    'taskbar': ('/Taskbar.first.ordered.o', 104, 12,
                (0, 1, 3, 2, 5, 4, 7, 6),
                'ef34d2be4852f29bc1fd6c11d899fc537b487f1a5709464c7840a7dc3e360f53'),
    'multiplayer': ('/OptionsSubMultiplayer.o', 36, 20, (2, 0, 1),
                    'c3a2f0d187088e9280ae62e092cff76e89198eac2873b543e656aba1cbf318df'),
}


def reorder(key, source, output, report_path):
    suffix, pool_size, start, order, span_sha256 = SPECS[key]
    count = len(order)
    assert source.endswith(suffix) and set(order) == set(range(count))
    before = bytearray(open(source, 'rb').read())
    after = bytearray(before)
    sections, names = elf_sections(after)
    assert names.count('.rodata.cst4') == names.count('.symtab') == 1
    pool_index = names.index('.rodata.cst4')
    symbols = sections[names.index('.symtab')]
    pool = sections[pool_index]
    assert pool[5] == pool_size and pool[8] == 4 and symbols[9] == 16
    base = pool[4]
    old = bytes(after[base + start:base + start + count * 4])
    if key == 'multiplayer' and hashlib.sha256(old).hexdigest() == (
            'ec93a1dd5c0e6a46151e254d8e8d3be1e99ed849ebdf304b2b5d02d975751c2a'):
        # Recovered hue-sector source now emits the accepted 180/300/360 order
        # directly. Keep a closed identity case, including the entire pool.
        assert hashlib.sha256(after[base:base + pool_size]).hexdigest() == (
            '5b1c48a1ce75fa7961d8f6000b313f2a5831a6ae9113900e507364100dc42d14')
        order = (0, 1, 2)
        span_sha256 = 'ec93a1dd5c0e6a46151e254d8e8d3be1e99ed849ebdf304b2b5d02d975751c2a'
    source_emitted_original_order = False
    if key == 'taskbar' and hashlib.sha256(after[base:base + pool_size]).hexdigest() == (
            'f7cd9c47a04250d46fa696b311540709734dc12d350df2d3d593b79c92197ad4'):
        # Full-duration logo locals now emit the entire original float pool.
        # Keep this exact guarded source-emission case allocation-neutral.
        order = tuple(range(count))
        span_sha256 = hashlib.sha256(old).hexdigest()
        source_emitted_original_order = True
    assert hashlib.sha256(old).hexdigest() == span_sha256
    values = [old[i * 4:i * 4 + 4] for i in range(count)]
    assert len(set(values)) == count
    after[base + start:base + start + count * 4] = b''.join(values[i] for i in order)
    if key == 'taskbar':
        # Keep the complete accepted float pool fixed as source control flow changes.
        assert hashlib.sha256(after[base:base + pool_size]).hexdigest() == (
            'f7cd9c47a04250d46fa696b311540709734dc12d350df2d3d593b79c92197ad4')
    mapping = {start + old_index * 4: start + new_index * 4
               for new_index, old_index in enumerate(order)}

    def symbol(index):
        return struct.unpack_from('<IIIBBH', after, symbols[4] + index * symbols[9])

    assert all(symbol(i)[5] != pool_index or symbol(i)[1] == 0
               for i in range(symbols[5] // symbols[9]))
    changes = []
    for section in sections:
        if section[1] != 9:
            continue
        assert section[9] == 8 and section[6] == names.index('.symtab')
        target = sections[section[7]]
        for rel_pos in range(section[4], section[4] + section[5], section[9]):
            offset, info = struct.unpack_from('<II', after, rel_pos)
            if symbol(info >> 8)[5] != pool_index:
                continue
            assert info & 255 == 1 and offset + 4 <= target[5]
            location = target[4] + offset
            old_addend = word(after, location)
            if old_addend not in mapping:
                continue
            new_addend = mapping[old_addend]
            assert before[base + old_addend:base + old_addend + 4] == after[base + new_addend:base + new_addend + 4]
            struct.pack_into('<I', after, location, new_addend)
            changes.append({'section': names[section[7]], 'offset': offset,
                            'old_addend': old_addend, 'new_addend': new_addend,
                            'float_bits': binascii.hexlify(values[(old_addend - start) // 4]).decode('ascii')})
    assert len(changes) >= count and len({x['old_addend'] for x in changes}) == count
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, 'wb') as stream:
        stream.write(after)
    report = {'key': key, 'input': source, 'output': output,
              'input_sha256': hashlib.sha256(before).hexdigest(),
              'output_sha256': hashlib.sha256(after).hexdigest(),
              'span_sha256': span_sha256, 'order': order,
              'identity': before == after,
              'changed_addends': changes,
              'float_targets_preserved': True,
              'taskbar_source_emitted_original_order': source_emitted_original_order,
              'elf_sections_and_relocation_records_preserved': True}
    with open(report_path, 'w') as stream:
        json.dump(report, stream, indent=2, sort_keys=True)
        stream.write('\n')
    print('Scout %s float order checked: %d REL addends checked, %d changed' %
          (key, len(changes), sum(x['old_addend'] != x['new_addend'] for x in changes)))


if __name__ == '__main__':
    assert len(sys.argv) == 5
    reorder(*sys.argv[1:])
