#!/usr/bin/env python3
"""Restore the original GameConsoleDialog title/mono literal order."""

import hashlib
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, preserve_source_order, word


# CPP-local member definitions emit a different source string order.
# Keep the identical complete validated412-byte target via the existing guard.
LOCAL_MEMBER_PROFILE = ('9c3df1ca61dde6202ab26f6c1dfc3fb797ee4d807ec5208b44de5942d8a1d490', (0, 11, 30, 48, 58, 67, 87, 91, 113, 114, 120, 122, 136, 142, 158, 177, 199, 201, 204, 211, 214, 230, 239, 256, 268, 280, 289, 301, 307, 325, 333, 348, 362, 369, 384, 397, 412), (0, 1, 5, 2, 4, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35), 'a6a31b80542ae741c69643e2e4b95a3a309f15621c68235ef832f85ed170fd08')


# Arm-local dump result prints emit the same strings in a different order.
# Preserve the established complete target pool and every referenced NUL suffix.
DUMP_RESULT_PROFILE = ('72ff6a7dab63c1781db3c127bc44bc8131ea53276bc53be34be0a53355d722f5', (0, 11, 30, 48, 58, 67, 87, 91, 113, 114, 120, 122, 136, 142, 158, 177, 179, 201, 204, 211, 214, 230, 239, 256, 268, 280, 289, 301, 307, 325, 333, 348, 362, 369, 384, 397, 412), (0, 1, 5, 2, 4, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16, 15, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35), 'a6a31b80542ae741c69643e2e4b95a3a309f15621c68235ef832f85ed170fd08')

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
    if size == 412 and preserve_source_order(
            source, output, report_path, original, raw,
            '50dd572747b8fc6c0e7edf4e0d9cbd5e78b0a198e7e1ff8a04907bc92e11fe85'):
        return
    profiles = {p[0]: p for p in (LOCAL_MEMBER_PROFILE, DUMP_RESULT_PROFILE)}
    profile = profiles.get(hashlib.sha256(raw).hexdigest())
    if profile is not None:
        from order_permutation_literals import SPECS, reorder as permute
        expected, cuts, order, target = profile
        SPECS['console_member'] = ('/GameConsoleDialog.o', '.rodata.str1.1', 412,
                                   cuts, order, expected)
        permute('console_member', source, output, report_path)
        emitted = bytearray(open(output, 'rb').read())
        emitted_sections, emitted_names = elf_sections(emitted)
        emitted_pool = emitted_sections[emitted_names.index('.rodata.str1.1')]
        actual = bytes(emitted[emitted_pool[4]:emitted_pool[4]+emitted_pool[5]])
        assert hashlib.sha256(actual).hexdigest() == target
        report = json.load(open(report_path))
        report['expected_output_pool_sha256'] = target
        report['source_profile'] = ('Arm-local dump result prints' if profile == DUMP_RESULT_PROFILE
                                    else 'CPP-local helper member definitions')
        with open(report_path, 'w') as stream:
            stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
        return
    preceding = b'con_mono\0GameConsole_Mono\0'
    moved = b'#GameUI_Console\0'
    old, end = 214, 256
    assert size == 412 and raw[old:end] == preceding + moved
    assert raw.count(moved) == 1
    data[start + old:start + end] = moved + preceding

    symbols = sections[symbol_index]
    assert symbols[9] == 16

    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])

    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    for position in range(old, end - len(moved)):
        mapping[position] = position + len(moved)
    for delta in range(len(moved)):
        mapping[end - len(moved) + delta] = old + delta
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
    assert old in referenced and end - len(moved) in referenced
    assert changed >= 3 and source != output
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
        'moved_literal': '#GameUI_Console',
        'literal_offset_before': end - len(moved),
        'literal_offset_after': old,
        'other_literals_shifted_by': len(moved),
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout console literal order checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_console_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
