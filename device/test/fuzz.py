#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes a script for the simulator that plays the panel at random: fuzz.py SEED [ACTIONS]"""
import random
import sys

r = random.Random(int(sys.argv[1]))
buttons = "FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split()
held = set()
print("wait 1200\ntap PLAY")
for _ in range(int(sys.argv[2]) if len(sys.argv) > 2 else 400):
    what = r.random()
    if what < 0.35:
        print("tap", r.choice(buttons))
    elif what < 0.6:
        print("tapkey", r.randrange(27))
    elif what < 0.8:
        print("turn", r.choice("SELECT ALGO PRESET K1 K2 K3 K4".split()), r.choice((-9, -1, 1, 1, 9)), 20)
    elif what < 0.9 and len(held) < 2:
        held.add(r.choice(("OCT-", "OCT+", "GLO")) if r.random() < 0.7 else str(r.randrange(27)))
        for h in held:
            print(f"key {h} down" if h.isdigit() else f"press {h}")
    elif held:
        h = held.pop()
        print(f"key {h} up" if h.isdigit() else f"release {h}")
    if r.random() < 0.1:
        print("midi", *r.choice((("90", "%02x" % r.randrange(128), "64"), ("B0", "%02x" % r.randrange(128), "%02x" % r.randrange(128)), ("C0", "%02x" % r.randrange(128), "00"))))
    print("wait", r.choice((10, 30, 200)))
