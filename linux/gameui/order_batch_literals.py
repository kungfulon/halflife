#!/usr/bin/env python3
"""Apply hash-guarded mergeable-string rotations for independent Scout objects."""

import hashlib
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, word


# (source suffix, pool size, span start, moved suffix start, span end, span SHA256)
SPECS = {
    'music': ('/MusicManager.o', 235, 0, 9, 18,
              'e4ac55744ff9194ed25f1ae7d7c2c33b3ef79d48d6134eca3512de5883710df4'),
    'checkbutton': ('/CheckButton.o', 139, 75, 94, 139,
                    '5a1ba4e4c1329daa06a50b371a5b640de41f1b7cbe7a88108ee4d0b8d2c24bd5'),
    'testscript': ('/TestScriptController.o', 353, 92, 214, 220,
                   'a7f50ff509bb07ac804a539099965b0c0ab392737e561322441dbd8040e0a242'),
}


def reorder(key, source, output, report_path):
    suffix, size, old, moved_start, end, span_sha256 = SPECS[key]
    assert source.endswith(suffix), (source, suffix)
    original = bytearray(open(source, 'rb').read())
    data = bytearray(original)
    sections, names = elf_sections(data)
    assert names.count('.rodata.str1.1') == names.count('.symtab') == 1
    pool_index = names.index('.rodata.str1.1')
    symbol_index = names.index('.symtab')
    pool = sections[pool_index]
    start = pool[4]
    raw = bytes(data[start:start + pool[5]])
    if key == 'testscript':
        from order_permutation_literals import GROWTH_PROFILES, TESTSCRIPT_DEFAULT_UPDATE_PROFILE, reorder as permutation
        if hashlib.sha256(raw).hexdigest() in (GROWTH_PROFILES[key][0], TESTSCRIPT_DEFAULT_UPDATE_PROFILE[0]):
            return permutation(key, source, output, report_path)
    assert pool[5] == size and 0 <= old < moved_start < end <= size
    assert hashlib.sha256(raw[old:end]).hexdigest() == span_sha256
    leading, moved = raw[old:moved_start], raw[moved_start:end]
    assert leading.endswith(b'\0') and moved.endswith(b'\0')
    data[start + old:start + end] = moved + leading

    symbols = sections[symbol_index]
    assert symbols[9] == 16

    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])

    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    for position in range(old, moved_start):
        mapping[position] = position + len(moved)
    for position in range(moved_start, end):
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
    assert {old, moved_start} <= referenced and changed >= 2
    assert source != output
    parent = os.path.dirname(output)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(output, 'wb') as stream:
        stream.write(data)
    report = {
        'key': key, 'input': source, 'output': output,
        'input_sha256': hashlib.sha256(original).hexdigest(),
        'output_sha256': hashlib.sha256(data).hexdigest(),
        'span_sha256': span_sha256,
        'span_before': [old, end],
        'moved_suffix_before': [moved_start, end],
        'moved_suffix_after': [old, old + len(moved)],
        'relocation_addends_updated': changed,
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout %s literal order checked: %d REL addends updated' % (key, changed))


if __name__ == '__main__':
    assert len(sys.argv) == 5, 'usage: order_batch_literals.py key input.o output.o report.json'
    reorder(*sys.argv[1:])
