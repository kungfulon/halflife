#!/usr/bin/env python3
"""Reject a stale Scout BSS linker script before linking."""

import re
import sys


def main():
    script_path, objdir = sys.argv[1:3]
    prefix = objdir + '/'
    expected = []
    for name in sys.argv[3:]:
        if not name.startswith(prefix):
            sys.exit('Unexpected GameUI object path: ' + name)
        expected.append('build/scout/' + name[len(prefix):])
    with open(script_path) as source:
        script = source.read()
    found = re.findall(r'(build/scout/[^\s(]+\.o)\(', script)
    ordered = []
    for name in found:
        if name not in ordered:
            ordered.append(name)
    if ordered != expected:
        sys.exit('BSS linker object order differs from the GameUI link')
    groups = [
        ('build/scout/GameUI/PanelListPanel.ordered.o',
         ['OnSliderMoved7InitVarEvE6bAdded', 'ChainToMapEvE7chained',
          'ScrollBar13GetMessageMapEvE6s_pMap']),
        ('build/scout/GameUI/OptionsSubMultiplayer.ordered.o',
         ['OnApplyButtonEnable7InitVarEvE6bAdded',
          'OnSliderMoved7InitVarEvE6bAdded',
          'OnTextChanged7InitVarEvE6bAdded',
          'COptionsSubMultiplayer13GetMessageMapEvE6s_pMap',
          'ChainToMapEvE7chained',
          'ImagePanel13GetMessageMapEvE6s_pMap']),
    ]
    for obj, pieces in groups:
        text = '\n'.join(row for row in script.splitlines() if row.lstrip().startswith(obj + '('))
        positions = [text.find(piece) for piece in pieces]
        if min(positions) < 0:
            sys.exit('BSS group rule missing: ' + obj)
        if positions != sorted(positions):
            sys.exit('BSS group rule order changed: ' + obj)
    print('Scout BSS linker order checked: %d source objects' % len(expected))


if __name__ == '__main__':
    main()
