#!/usr/bin/env python3
"""Launcher icon: 25x25, four greys like the system icons. A little engine with big eyes."""
import os
from PIL import Image, ImageDraw
K, D, L, O = (0, 0, 0, 255), (85, 85, 85, 255), (170, 170, 170, 255), (255, 255, 255, 255)
im = Image.new('RGBA', (25, 25), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
d.rectangle([0, 3, 11, 19], fill=K); d.rectangle([1, 7, 10, 18], fill=L); d.rectangle([0, 3, 12, 6], fill=K); d.rectangle([1, 4, 11, 5], fill=O)  # cab and roof
d.rectangle([3, 8, 7, 12], fill=K); d.rectangle([4, 9, 6, 11], fill=O)                                          # window
d.rounded_rectangle([9, 9, 23, 19], 4, fill=K); d.rounded_rectangle([10, 10, 22, 18], 3, fill=L); d.rectangle([11, 15, 21, 17], fill=D)   # boiler
d.rectangle([12, 4, 15, 9], fill=K); d.rectangle([11, 2, 16, 4], fill=K); d.rectangle([13, 5, 14, 9], fill=D); d.rectangle([12, 3, 15, 3], fill=O)  # chimney
for x in (13, 19):                                                                                             # eyes
    d.ellipse([x - 1, 6, x + 5, 13], fill=K); d.ellipse([x, 7, x + 4, 12], fill=O); d.rectangle([x + 2, 9, x + 3, 11], fill=K)
for x in (1, 9, 17):                                                                                           # wheels
    d.ellipse([x, 17, x + 6, 23], fill=K); d.ellipse([x + 1, 18, x + 5, 22], fill=O); d.rectangle([x + 3, 20, x + 3, 20], fill=K)
im.save(os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/resources/images/menu_icon.png')
