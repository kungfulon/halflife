#!/usr/bin/env python3
"""Restore the original MultiplayerAdvancedDialog literal group order."""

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
    if size == 408 and preserve_source_order(
            source, output, report_path, original, raw,
            '92e63069d76d19eccae89bc23e1868a7ae9516fa7cb17aae3439a005bab4740d'):
        return
    # An abstract GetPanel contract and ordinary CreateControls emission already
    # produce the accepted pool. Preserve that entire object without rewriting.
    if size == 408 and hashlib.sha256(raw).hexdigest() == '609d3475f5ad30c04edc5fc81cf72a3f52553d576cbecd1adae5bd9539e1c133':
        assert source != output
        parent = os.path.dirname(output)
        if parent and not os.path.isdir(parent):
            os.makedirs(parent)
        with open(output, 'wb') as stream:
            stream.write(original)
        report = {
            'input': source, 'output': output,
            'input_sha256': hashlib.sha256(original).hexdigest(),
            'output_sha256': hashlib.sha256(original).hexdigest(),
            'input_pool_sha256': hashlib.sha256(raw).hexdigest(),
            'already_in_target_order': True,
            'relocation_addends_updated': 0,
            'all_referenced_nul_suffixes_preserved': True,
            'elf_sections_and_relocation_records_preserved': True,
        }
        with open(report_path, 'w') as stream:
            stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
        print('Scout multiplayer advanced literal pool already matches target; object preserved')
        return
    controls = (b'mpcontrol_t\0DescCheckButton\0DescTextEntry\0'
                b'DescComboBox\0\0DescLabel\0')
    config = (b'INFO_OPTIONS\0#GameUI_MultiplayerAdvanced\0Condition Zero\0'
              b'cl_tutor\0rb\0user_default.scr\0')
    old, middle, end = 134, 200, 285
    assert size == 408 and raw[old:end] == controls + config
    assert len(controls) == middle - old and len(config) == end - middle
    assert raw.count(controls) == raw.count(config) == 1
    data[start + old:start + end] = config + controls

    symbols = sections[symbol_index]
    assert symbols[9] == 16

    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])

    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    mapping = {}
    for position in range(old, middle):
        mapping[position] = position + len(config)
    for position in range(middle, end):
        mapping[position] = position - len(controls)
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
    assert {old, middle, end - len(b'user_default.scr\0')} <= referenced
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
        'control_group_offset_before': old,
        'control_group_offset_after': old + len(config),
        'config_group_offset_before': middle,
        'config_group_offset_after': old,
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout multiplayer advanced literals checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_multiplayer_advanced_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
