#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The lighter Aldapeko background (D-500): 56 colours and a smoother sky, so that it packs to less than half.

  tools/aldapa/lighter.py IN.png OUT.png    IN: ald_bg.png as tools/aldapa/layers.py writes it

The colours are chosen so that the rare ones (the apples, the sun, the trunk) keep a place of their own."""
import sys

import numpy as np
from PIL import Image, ImageFilter

COLOURS = 56
a = np.array(Image.open(sys.argv[1]).convert("RGB")).astype(int)
u, n = np.unique(a.reshape(-1, 3), axis=0, return_counts=True)
w = np.sqrt(n)
c = [u[w.argmax()].astype(float)]
for _ in range(COLOURS - 1):                    # each next colour: the one worst served so far
    d = np.min([((u - q) ** 2).sum(1) for q in c], 0)
    c.append(u[(d * w).argmax()].astype(float))
c = np.array(c)
for _ in range(25):
    near = ((u[:, None] - c[None]) ** 2).sum(2).argmin(1)
    for i in range(COLOURS):
        m = near == i
        if m.any():
            c[i] = (u[m] * w[m][:, None]).sum(0) / w[m].sum()
ix = ((a[:, :, None] - c[None, None]) ** 2).sum(3).argmin(2).astype("uint8")
y, x = np.mgrid[:ix.shape[0], :ix.shape[1]]
tree = (x > 158) & (y > 78) & (y < 175)
house = (x > 74) & (x < 166) & (y > 146) & (y < 200)
sun = (x - 64) ** 2 + (y - 140) ** 2 < 17 ** 2
sky = (y < 172) & ~tree & ~house & ~sun
even = ix
for _ in range(2):                              # the sky's single dots go to the colour round them
    even = np.array(Image.fromarray(even).filter(ImageFilter.ModeFilter(3)))
out = np.where(sky, even, ix)
c = c.round()
lost = c[ix].sum(2) - c[out].sum(2)
out = np.where(sky & (y < 85) & (lost > 95), ix, out)   # but not the clouds' thin light edges
Image.fromarray(c[out].astype("uint8")).save(sys.argv[2])
