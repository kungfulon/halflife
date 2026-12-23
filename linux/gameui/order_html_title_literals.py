#!/usr/bin/env python3
"""Restore the original HTML OnSetHTMLTitle literal pool position."""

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
    moved = b'OnSetHTMLTitle\0'
    member_expression_profile = hashlib.sha256(raw).hexdigest() == 'be6e97e8aebf3852115a1d974c30c91f1936e25500b6e03f16a7be8853afb818'
    if member_expression_profile:
        assert size == 867
        old, end = 48, 261
        cuts, order = (48, 54, 69, 261), (1, 2, 0)
        data[start + old:start + end] = b''.join(raw[cuts[i]:cuts[i+1]] for i in order)
        assert hashlib.sha256(data[start:start + size]).hexdigest() == '4f82b0d271a68ff58dd4d842af53a40513199fb76d5299405f54f47badec918e'
    else:
        old, end = 48, 277
        assert size == 867 and raw[old:end].startswith(b'status\0')
        assert raw[old:end].endswith(moved) and raw.count(moved) == 1
        assert hashlib.sha256(raw[old:end]).hexdigest() == \
            'dc30c0280aa2e2e3b671b6922ee0d960b37b489837bed193ca923e689377172c'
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
    if member_expression_profile:
        cursor = old
        for index in order:
            for position in range(cuts[index], cuts[index+1]):
                mapping[position] = cursor + position - cuts[index]
            cursor += cuts[index+1] - cuts[index]
        assert cursor == end
    else:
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
    assert ({48, 54} if member_expression_profile else {old, end - len(moved)}) <= referenced
    assert changed >= 15 and source != output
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
        'moved_literal': 'OnSetHTMLTitle',
        'literal_offset_before': 54 if member_expression_profile else end - len(moved),
        'literal_offset_after': old,
        'other_literals_shifted_by': None if member_expression_profile else len(moved),
        'elf_sections_and_relocation_records_preserved': True,
    }
    if member_expression_profile:
        report.update(segment_cuts_before=cuts, segment_order_after=order,
                      input_pool_sha256=hashlib.sha256(raw).hexdigest(),
                      expected_output_pool_sha256='4f82b0d271a68ff58dd4d842af53a40513199fb76d5299405f54f47badec918e')
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout HTML title literal order checked: %d REL addends updated' % changed)


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_html_title_literals.py input.o output.o report.json'
    reorder(sys.argv[1], sys.argv[2], sys.argv[3])
