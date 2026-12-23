#!/usr/bin/env python3
"""Restore BitmapImagePanel's observed read-only input-section order.

Reindex ELF section metadata only. Code, literals, jump-table addends and every
relocation record are preserved; references through ELF section indexes follow
the same sections. The final whole-.rodata gate independently checks the layout.
"""
import hashlib
import json
import os
import struct
import sys
from order_panel_literals import elf_sections, word


def reorder(source, output, report):
    assert source.endswith('/BitmapImagePanel.o') and source != output
    original = open(source,'rb').read()
    data = bytearray(original)
    sections, names = elf_sections(data)
    assert struct.unpack_from('<H', data, 16)[0] == 1  # ET_REL
    assert struct.unpack_from('<H', data, 18)[0] == 3  # EM_386
    assert not any(s[1] == 18 for s in sections)  # SHT_SYMTAB_SHNDX unsupported
    first, second = names.index('.rodata.str1.1'), names.index('.rodata')
    assert first < second
    assert sections[second][5] == 132 and sections[second][8] == 32
    assert sections[first][5] == 141
    assert hashlib.sha256(original[sections[first][4]:sections[first][4]+141]).hexdigest() == '909dd093097e6e5a0ada5b833873ead655708d16ee0613e27c7a8328b882836a'
    order = list(range(len(sections)))
    order.remove(second)
    order.insert(first, second)
    mapping = {old:new for new, old in enumerate(order)}
    table_offset = word(data, 32)
    groups = symbols = 0
    for old, section in enumerate(sections):
        kind, offset, size, stride = section[1], section[4], section[5], section[9]
        if kind in [2, 11]:  # SHT_SYMTAB, SHT_DYNSYM
            assert stride == 16 and size % stride == 0
            for at in range(offset, offset+size, stride):
                index = struct.unpack_from('<H', data, at+14)[0]
                if 0 < index < 0xff00:
                    assert index in mapping
                    struct.pack_into('<H', data, at+14, mapping[index])
                    symbols += 1
        elif kind == 17:  # SHT_GROUP: first word is flags, rest are section indexes
            assert size % 4 == 0 and size >= 4
            for at in range(offset+4, offset+size, 4):
                index = word(data, at)
                assert index in mapping
                struct.pack_into('<I', data, at, mapping[index])
            groups += 1
    for new, old in enumerate(order):
        section = list(sections[old])
        if section[6]:
            section[6] = mapping[section[6]]  # sh_link always a section index
        if section[1] in [4, 9] or section[2] & 0x40:  # REL/A or SHF_INFO_LINK
            if section[7]:
                section[7] = mapping[section[7]]
        struct.pack_into('<10I', data, table_offset+new*40, *section)
    struct.pack_into('<H', data, 50, mapping[struct.unpack_from('<H', original, 50)[0]])
    new_sections, new_names = elf_sections(data)
    preserved = []
    for old, section in enumerate(sections):
        new = mapping[old]
        assert new_names[new] == names[old]
        assert new_sections[new][4:6] == section[4:6]
        if section[1] in [0, 8]:
            continue
        before = original[section[4]:section[4]+section[5]]
        after = data[section[4]:section[4]+section[5]]
        if section[1] not in [2, 11, 17]:
            assert before == after, names[old]
            preserved.append({'old_index':old, 'new_index':new, 'name':names[old],
                              'sha256':hashlib.sha256(before).hexdigest()})
    parent = os.path.dirname(output)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(output,'wb') as stream:
        stream.write(data)
    with open(report,'w') as stream:
        stream.write(json.dumps({'input':str(source),'output':str(output),
        'input_sha256':hashlib.sha256(original).hexdigest(),
        'output_sha256':hashlib.sha256(data).hexdigest(),
        'order':order,'section_index_map':mapping,'symbol_section_indexes_updated':symbols,
        'group_sections_updated':groups,'preserved_section_payloads':preserved,
        'code_literal_jump_addend_and_relocation_records_unchanged':True,
        'limits':'ELF metadata permutation only; final original-vs-rebuilt raw/masked section and reference gates remain separate.'},indent=2)+'\n')
    print('Bitmap read-only section order restored; metadata indexes updated, all code/literal/REL bytes preserved')


if __name__ == '__main__':
    assert len(sys.argv) == 4, 'usage: order_bitmap_sections.py input.o output.o report.json'
    reorder(*sys.argv[1:])
