#!/usr/bin/env python3
"""Permute guarded mergeable-string groups without changing their targets."""

import hashlib
import json
import os
import struct
import sys

from order_panel_literals import elf_sections, word


# (source suffix, pool section, pool size, cut offsets, new order, span SHA256)
SPECS = {
    'panelcontrols': ('/Panel.o', '.rodata.str1.1', 580,
                      (217, 234, 243, 253, 260, 265, 279, 281, 283, 302, 317, 326, 339),
                      (9, 10, 11, 0, 1, 2, 3, 4, 5, 6, 7, 8),
                      'e169cb156352e76a4c8a059a0012047e3250d58f2419402aeefbc022f90beb17'),
    'sectioned': ('/SectionedListPanel.o', '.rodata.str1.1', 485, (124, 160, 179), (1, 0),
                  'cdb8df1be1adcf9dc816ad538d0ca41ecc2c3b90a8e6c00ad86534814edd1417'),
    'textentry': ('/TextEntry.o', '.rodata.str1.1', 498, (10, 31, 162), (1, 0),
                  '37a12100dc42bfaa6b7bc464b272aace14f572ea841757b3172b5c77f2391fb2'),
    'buildmode': ('/BuildModeDialog.o', '.rodata.str1.1', 865, (47, 76, 80, 323, 351, 374), (1, 4, 0, 2, 3),
                  '04c77f8fa1901f7e1086fd4ee8b474ee7da6a626109de1d67e80267bc321fb42'),
    'listpanel': ('/ListPanel.o', '.rodata.str1.1', 448, (40, 54, 66, 100, 114, 142, 158), (5, 1, 2, 0, 3, 4),
                  'd033389b7c382feac0ac26662fe6246eae85c376de49e61c4c5fbb304e2f8a36'),
    'director': ('/DirectorCmd.o', '.rodata.str1.1', 194, (21, 50, 83), (1, 0),
                 'f2619d25f0ebcea5d16078898015d49e78783a7d024e7c0c9500871580a3d1b2'),
    'testscript_aligned': ('/TestScriptController.first.ordered.o', '.rodata.str1.4', 330,
                           (120, 180, 236), (1, 0),
                           '14e9075aaaa8f268b65b2e1310f85e8389d2e8c84ef8a7407d00e52ce15f8039'),
}


# Alternate emissions after recovering default memory growth and vector requests.
# Entire input/output pools are pinned; legacy profiles remain valid.
GROWTH_PROFILES = {'listpanel': ('3ffb893d74c2afd9aa342cfcb7b60486e1461ec9e9d2a85626ce368b380d6cd5',
               (0,
                10,
                17,
                40,
                54,
                66,
                70,
                90,
                100,
                106,
                113,
                114,
                135,
                149,
                171,
                189,
                211,
                223,
                237,
                258,
                271,
                279,
                288,
                301,
                308,
                326,
                340,
                361,
                375,
                381,
                396,
                406,
                419,
                435,
                448),
               (0,
                1,
                2,
                32,
                4,
                5,
                6,
                7,
                3,
                8,
                9,
                10,
                11,
                23,
                12,
                13,
                14,
                15,
                16,
                17,
                18,
                19,
                20,
                21,
                22,
                31,
                24,
                25,
                26,
                27,
                28,
                29,
                30,
                33),
               '15d6654e93f93745d138d7515b5a28c2586d50e250a25db58eb74f254c9cecfd'),
 'testscript': ('00dec5d7975aa89a9ca08e9a18d7e568f0e14a9ef31c5950e96dde298866e5ea',
                (0,
                 21,
                 33,
                 38,
                 68,
                 92,
                 96,
                 97,
                 103,
                 107,
                 114,
                 123,
                 135,
                 140,
                 168,
                 173,
                 186,
                 191,
                 203,
                 209,
                 214,
                 231,
                 238,
                 247,
                 256,
                 261,
                 266,
                 272,
                 275,
                 283,
                 291,
                 300,
                 315,
                 318,
                 348,
                 353),
                (0,
                 1,
                 2,
                 3,
                 4,
                 7,
                 10,
                 11,
                 12,
                 13,
                 14,
                 15,
                 16,
                 17,
                 18,
                 19,
                 20,
                 5,
                 6,
                 8,
                 9,
                 21,
                 22,
                 23,
                 24,
                 25,
                 26,
                 27,
                 28,
                 29,
                 30,
                 31,
                 32,
                 33,
                 34),
                'c2d1cc824f46c98ff74411ec8ad0ff1d04d0b64385d538ea67ff4e0b47ddfa1b')}
PANEL_MOUSE_GUARD_PROFILE = ('aa0faae02fd70467e009dd0f4bcd0ab3a1755eea2041dda1ab369f7820c40d31', (0, 6, 7, 13, 21, 29, 34, 39, 44, 49, 54, 65, 75, 88, 96, 104, 116, 128, 144, 156, 166, 178, 182, 186, 193, 208, 217, 230, 244, 246, 248, 260, 268, 276, 284, 301, 310, 320, 327, 332, 351, 365, 378, 391, 396, 415, 429, 442, 448, 463, 476, 485, 493, 509, 524, 541, 552, 557, 570, 580), (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 31, 32, 33, 24, 25, 26, 34, 35, 36, 37, 38, 27, 28, 29, 39, 30, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58), 'aa0faae02fd70467e009dd0f4bcd0ab3a1755eea2041dda1ab369f7820c40d31')

PANEL_STEP_PROFILE = ('471dc5e2fd2b43169d9b70296923c2eedd4851cb5a464e89bb687a79b75ccd59',
 (193, 208, 217, 230, 242, 256, 258, 260, 268, 276, 284, 301, 310, 320, 327, 332, 351),
 (7, 8, 9, 0, 1, 2, 10, 11, 12, 13, 14, 4, 5, 6, 15, 3),
 'b94614336678976882d847221f94c0e1538a1bbcf2df3c67246134da7e79388b')

# Alternate emission after restoring shared child queries; identical target pool.
PANEL_CHILD_QUERY_PROFILE = ('271a4b4184079512edf78f396bd582a68c132ef66e4f0d1c168a7b7169819e60', (193, 207, 209, 211, 223, 238, 247, 260, 268, 276, 284, 301, 310, 320, 327, 332, 351), (7, 8, 9, 4, 5, 6, 10, 11, 12, 13, 14, 0, 1, 2, 15, 3), '7760f23dcb487071eb70a4f5201e690257d8aa3edba8f61b6b9cc2ef87fda756')

# Emission after restoring virtual public message cleanup; identical target pool.
PANEL_VIRTUAL_CLEANUP_PROFILE = ('c7fa1d80da49a694a54af2d3bbe77496c37a9613b49571c333fc16bf83c6968f', (0, 6, 7, 13, 21, 29, 34, 39, 44, 49, 54, 65, 75, 88, 96, 104, 116, 128, 144, 156, 166, 178, 182, 186, 193, 207, 209, 211, 226, 235, 248, 260, 268, 276, 284, 301, 310, 320, 327, 332, 351, 365, 378, 391, 396, 415, 429, 442, 448, 463, 476, 485, 493, 509, 524, 541, 552, 557, 570, 580), (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 31, 32, 33, 27, 28, 29, 34, 35, 36, 37, 38, 24, 25, 26, 39, 30, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58), 'c7fa1d80da49a694a54af2d3bbe77496c37a9613b49571c333fc16bf83c6968f')

# Default configured-step capacity split; same validated 353-byte target pool.
TESTSCRIPT_DEFAULT_UPDATE_PROFILE = ('0e2e7a006b228a268ca9fefa9f1bfe798f483abdd4199ba4c10912a7687d0528', (0, 21, 33, 38, 68, 92, 96, 97, 103, 107, 114, 123, 135, 140, 168, 173, 186, 191, 206, 209, 239, 246, 255, 264, 269, 274, 280, 283, 291, 299, 308, 313, 325, 331, 336, 353), (0, 1, 2, 3, 4, 7, 10, 11, 12, 13, 14, 15, 16, 31, 32, 33, 34, 5, 6, 8, 9, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 17, 18, 19, 30), 'c2d1cc824f46c98ff74411ec8ad0ff1d04d0b64385d538ea67ff4e0b47ddfa1b')

# Request-initialized growth emission; identical full target pool and suffixes.
PANEL_REQUEST_STEP_PROFILE = ('1fa8611d786de638f5b78858715844b198aff62d5be1b2a1d97ed2f1106d1c89', (0, 6, 7, 13, 21, 29, 34, 39, 44, 49, 54, 65, 75, 88, 96, 104, 116, 128, 144, 156, 166, 178, 182, 186, 193, 205, 219, 221, 223, 238, 247, 260, 268, 276, 284, 301, 310, 320, 327, 332, 351, 365, 378, 391, 396, 415, 429, 442, 448, 463, 476, 485, 493, 509, 524, 541, 552, 557, 570, 580), (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 31, 32, 33, 28, 29, 30, 34, 35, 36, 37, 38, 25, 26, 27, 39, 24, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58), '1fa8611d786de638f5b78858715844b198aff62d5be1b2a1d97ed2f1106d1c89')

# Forwarding the recursive child-query flag changes emission order only.
# Keep the same complete 580-byte target pool and every referenced NUL suffix.
PANEL_RECURSIVE_FLAG_PROFILE = (
    'fcd8aecd75de8c3ef2eae9e32982f7f2c1589860f823416d67793170d2d504ef',
    (0, 6, 7, 13, 21, 29, 34, 39, 44, 49, 54, 65, 75, 88, 96, 104, 116, 128,
     144, 156, 166, 178, 182, 186, 193, 205, 220, 229, 242, 256, 258, 260, 268,
     276, 284, 301, 310, 320, 327, 332, 351, 365, 378, 391, 396, 415, 429, 442,
     448, 463, 476, 485, 493, 509, 524, 541, 552, 557, 570, 580),
    (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
     20, 21, 22, 23, 31, 32, 33, 25, 26, 27, 34, 35, 36, 37, 38, 28, 29, 30,
     39, 24, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55,
     56, 57, 58),
    'fcd8aecd75de8c3ef2eae9e32982f7f2c1589860f823416d67793170d2d504ef')

GROWTH_ALIGNED_IDENTITY = 'c9eec20d3efdc809ac48bdf50ab7f2114084be339a63461872e83050e0464733'


# Direct SetColumnSortable argument recovery changes emission order only.
# Preserve the established full output pool and every referenced payload.
LISTPANEL_DIRECT_COMMAND_PROFILE = ('9d12c8f6691ece1bbcbe4fa72588cfdbf480faac4f2f2b9cfc905c08215bb4f5', (0, 10, 17, 40, 52, 56, 76, 86, 92, 99, 100, 114, 135, 142, 158, 172, 194, 212, 234, 246, 260, 281, 294, 302, 311, 324, 337, 355, 369, 390, 404, 410, 425, 435, 448), (0, 1, 2, 13, 3, 4, 5, 6, 10, 7, 8, 9, 11, 12, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33), '15d6654e93f93745d138d7515b5a28c2586d50e250a25db58eb74f254c9cecfd')

# Ordinary wide InsertString emission, preserving the accepted complete pool.
TEXTENTRY_ORDINARY_WIDE_PROFILE = ('4d279786a4d5913f84369ebdb4919bc1425c13396ed24d6067c174dc55960ef3',
 (0,
  10,
  11,
  21,
  33,
  36,
  41,
  47,
  56,
  70,
  85,
  100,
  116,
  124,
  141,
  147,
  155,
  160,
  181,
  190,
  196,
  217,
  231,
  245,
  261,
  283,
  293,
  310,
  327,
  340,
  356,
  378,
  386,
  398,
  411,
  419,
  427,
  435,
  444,
  455,
  464,
  473,
  490,
  498),
 (0,
  3,
  1,
  2,
  4,
  5,
  6,
  7,
  8,
  9,
  10,
  11,
  12,
  13,
  20,
  14,
  15,
  16,
  17,
  18,
  19,
  21,
  22,
  23,
  24,
  25,
  26,
  27,
  28,
  29,
  30,
  31,
  32,
  33,
  34,
  35,
  36,
  37,
  38,
  39,
  40,
  41,
  42),
 '07f0f6fdaa115ca3fa8fde34dc72c4d565a93188ed6f9ac8f07067e0c27dde90')


# Complete 448-byte pool after ordinary mouse-selection dispatch recovery.
LISTPANEL_MOUSE_DISPATCH_PROFILE = ('5dfd912ae699f35f660c031bef50ef6f4067274d83a1f65cbb7d33d3c00ebd1a', (0, 10, 17, 40, 47, 63, 75, 79, 99, 109, 115, 122, 123, 137, 158, 172, 194, 212, 234, 246, 260, 281, 294, 302, 311, 324, 337, 355, 369, 390, 404, 410, 425, 435, 448), (0, 1, 2, 4, 5, 6, 7, 8, 12, 9, 10, 11, 13, 3, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33), '15d6654e93f93745d138d7515b5a28c2586d50e250a25db58eb74f254c9cecfd')


# CPP-local helper member definitions; same complete448-byte target pool and
# referenced NUL suffixes. Only this exact compiler-emitted pool is accepted.
LISTPANEL_LOCAL_HELPER_MEMBER_PROFILE = ('241674a416446f5810bfa53019d6d4d4558a3587735567c636ea09afab564412', (0, 10, 17, 23, 30, 53, 60, 76, 88, 92, 112, 122, 123, 137, 158, 172, 194, 212, 234, 246, 260, 281, 294, 302, 311, 324, 337, 355, 369, 390, 404, 410, 425, 435, 448), (0, 3, 4, 6, 7, 8, 9, 10, 12, 2, 1, 11, 13, 5, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33), '15d6654e93f93745d138d7515b5a28c2586d50e250a25db58eb74f254c9cecfd')

# Exact command-before-CreateControls pool; preserve the canonical full pool.
BUILDMODE_PLACEMENT_PROFILES = {'620868caa2c08780fe9a462e36340c7905d445bd532ed228f5429153d524faba': ((0, 16, 25, 26, 31, 47, 52, 57, 63, 75, 89, 98, 127, 131, 141, 152, 159, 168, 179, 185, 196, 201, 208, 213, 224, 230, 241, 260, 277, 293, 310, 323, 337, 353, 370, 374, 386, 404, 423, 435, 443, 450, 462, 471, 482, 488, 497, 509, 521, 531, 544, 550, 561, 567, 578, 585, 597, 604, 622, 632, 643, 650, 655, 672, 681, 687, 704, 713, 731, 737, 747, 767, 779, 784, 789, 795, 812, 818, 829, 852, 865), (0, 1, 2, 3, 4, 12, 9, 10, 11, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 5, 6, 7, 8, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79), '38abddf88215b1476522d42f638ca022fea4ab48a73c0e7fa46355935bc7e7ff')}

def reorder(key, source, output, report_path):
    if key == 'testscript':
        expected, cuts, order, target_hash = GROWTH_PROFILES[key]
        suffix, pool_name, size, span_sha256 = '/TestScriptController.o', '.rodata.str1.1', 353, expected
    else:
        suffix, pool_name, size, cuts, order, span_sha256 = SPECS[key]
        target_hash = None
    assert source.endswith(suffix), (source, suffix)
    assert tuple(sorted(cuts)) == cuts and set(order) == set(range(len(cuts) - 1))
    original = bytearray(open(source, 'rb').read())
    data = bytearray(original)
    sections, names = elf_sections(data)
    assert names.count(pool_name) == names.count('.symtab') == 1
    pool_index = names.index(pool_name)
    symbol_index = names.index('.symtab')
    pool = sections[pool_index]
    start = pool[4]
    raw = bytes(data[start:start + pool[5]])
    pool_hash = hashlib.sha256(raw).hexdigest()
    buildmode_profile = key == 'buildmode' and pool_hash in BUILDMODE_PLACEMENT_PROFILES
    if buildmode_profile:
        cuts, order, target_hash = BUILDMODE_PLACEMENT_PROFILES[pool_hash]
        span_sha256 = pool_hash
        assert cuts[0] == 0 and cuts[-1] == 865
        assert tuple(sorted(cuts)) == cuts and set(order) == set(range(len(cuts) - 1))
    if key == 'testscript' and pool_hash == TESTSCRIPT_DEFAULT_UPDATE_PROFILE[0]:
        span_sha256, cuts, order, target_hash = TESTSCRIPT_DEFAULT_UPDATE_PROFILE
        assert tuple(sorted(cuts)) == cuts and set(order) == set(range(len(cuts) - 1))
    if key == 'panelcontrols':
        if pool_hash == PANEL_MOUSE_GUARD_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_MOUSE_GUARD_PROFILE
        elif pool_hash == PANEL_RECURSIVE_FLAG_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_RECURSIVE_FLAG_PROFILE
        elif pool_hash == PANEL_REQUEST_STEP_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_REQUEST_STEP_PROFILE
        elif pool_hash == PANEL_VIRTUAL_CLEANUP_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_VIRTUAL_CLEANUP_PROFILE
        elif pool_hash == PANEL_CHILD_QUERY_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_CHILD_QUERY_PROFILE
        elif pool_hash == PANEL_STEP_PROFILE[0]:
            _, cuts, order, span_sha256 = PANEL_STEP_PROFILE
        else:
            assert pool_hash == 'fa6fe2848cc0c564c233ca3f25e23037f76f9e91a1893ea4a4d96b34bee56fc2'
        target_hash = 'fa139d1e2ff0c2e420b8853adb5228b0977481c87ca4062174efaa59eff17069'
    if key == 'listpanel' and pool_hash == GROWTH_PROFILES[key][0]:
        span_sha256, cuts, order, target_hash = GROWTH_PROFILES[key]
    elif key == 'listpanel' and pool_hash == LISTPANEL_DIRECT_COMMAND_PROFILE[0]:
        span_sha256, cuts, order, target_hash = LISTPANEL_DIRECT_COMMAND_PROFILE
    elif key == 'listpanel' and pool_hash == LISTPANEL_MOUSE_DISPATCH_PROFILE[0]:
        span_sha256, cuts, order, target_hash = LISTPANEL_MOUSE_DISPATCH_PROFILE
    elif key == 'listpanel' and pool_hash == LISTPANEL_LOCAL_HELPER_MEMBER_PROFILE[0]:
        span_sha256, cuts, order, target_hash = LISTPANEL_LOCAL_HELPER_MEMBER_PROFILE
    elif key == 'testscript_aligned' and pool_hash == GROWTH_ALIGNED_IDENTITY:
        cuts, order = (0, size), (0,)
        span_sha256 = GROWTH_ALIGNED_IDENTITY
        target_hash = GROWTH_ALIGNED_IDENTITY
    if key == 'textentry' and pool_hash == TEXTENTRY_ORDINARY_WIDE_PROFILE[0]:
        span_sha256, cuts, order, target_hash = TEXTENTRY_ORDINARY_WIDE_PROFILE
    assert pool[5] == size and 0 <= cuts[0] < cuts[-1] <= size
    assert hashlib.sha256(raw[cuts[0]:cuts[-1]]).hexdigest() == span_sha256
    pieces = [raw[cuts[i]:cuts[i + 1]] for i in range(len(cuts) - 1)]
    assert all(piece.endswith(b'\0') for piece in pieces)
    assert all(cut == size or cut % max(1, pool[8]) == 0 for cut in cuts)
    data[start + cuts[0]:start + cuts[-1]] = b''.join(pieces[i] for i in order)

    reordered = bytes(data[start:start + pool[5]])
    if target_hash is not None:
        assert hashlib.sha256(reordered).hexdigest() == target_hash
    mapping = {}
    cursor = cuts[0]
    for index in order:
        for delta in range(len(pieces[index])):
            mapping[cuts[index] + delta] = cursor + delta
        cursor += len(pieces[index])
    assert cursor == cuts[-1]

    symbols = sections[symbol_index]
    assert symbols[9] == 16

    def symbol(index):
        return struct.unpack_from('<IIIBBH', data, symbols[4] + index * symbols[9])

    for index in range(symbols[5] // symbols[9]):
        entry = symbol(index)
        assert entry[5] != pool_index or entry[1] == 0, 'named symbol in literal pool'

    changed = 0
    visited = 0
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
            if buildmode_profile:
                assert value < size, 'out-of-pool literal addend'
            if value in mapping:
                assert raw[value:].split(b'\0', 1)[0] == reordered[mapping[value]:].split(b'\0', 1)[0]
                struct.pack_into('<I', data, address, mapping[value])
                referenced.add(value)
                visited += 1
                changed += int(value != mapping[value])
    assert cuts[0] in referenced and visited >= 2 and source != output
    parent = os.path.dirname(output)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(output, 'wb') as stream:
        stream.write(data)
    report = {
        'key': key, 'input': source, 'output': output, 'pool_section': pool_name,
        'input_sha256': hashlib.sha256(original).hexdigest(),
        'output_sha256': hashlib.sha256(data).hexdigest(),
        'span_sha256': span_sha256,
        'input_pool_sha256': pool_hash,
        'expected_output_pool_sha256': target_hash,
        'all_referenced_nul_suffixes_preserved': True,
        'cuts_before': cuts, 'segment_order_after': order,
        'relocation_addends_updated': changed,
        'relocation_addends_visited': visited,
        'elf_sections_and_relocation_records_preserved': True,
    }
    with open(report_path, 'w') as stream:
        stream.write(json.dumps(report, indent=2, sort_keys=True) + '\n')
    print('Scout %s literal order checked: %d REL addends updated' % (key, changed))


if __name__ == '__main__':
    assert len(sys.argv) == 5, 'usage: order_permutation_literals.py key input.o output.o report.json'
    reorder(*sys.argv[1:])
