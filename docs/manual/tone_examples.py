# SPDX-License-Identifier: GPL-3.0-only
"""Run after building both hosts. Reuse the exact INIT gestures from the pictures."""
from play_examples import OUT, SHOTS, save, take


def compare(name, shot, change):
    # A, B, then A again. Release each key before making the next comparison.
    setup = SHOTS['tone-' + shot].split(',2900:')[0]
    def note(edit):
        keys = setup + edit + ',3400:C4@100,4800:C4^'
        # Learn skips Juno and OberVave in INIT. Mini is first on both.
        learn = keys.replace('1560:e6:+9', '1560:e6:+7').replace('1560:e6:+8', '1560:e6:+6')
        return take(keys, 3300, 5300, learn_keys=learn)
    before = note('')
    after = note(change)
    assert before[1] == after[1]
    save(name, before, after, before)


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    compare('cutoff', 'mini1', ',3070:e2:-15')
    compare('fifth', 'trio', ',3070:e3:+7')
    compare('sweep', 'lofi1', ',3070:e2:+9')
