"""Flagg (flag-icons, MIT) og skrift til en liten binærfil. python3 bak_flagg.py <flagg.json> <skrift.png> <ut>"""
import io, json, struct, sys
import cairosvg, numpy as np
from PIL import Image
fl = json.load(open(sys.argv[1])); ut = bytearray(struct.pack('<I', len(fl)))
for f in fl:
    im = Image.open(io.BytesIO(cairosvg.svg2png(url=f, output_width=320, output_height=240))).convert('RGB')
    for s in ((20, 14), (40, 28)): ut += np.array(im.resize(s, Image.BOX)).tobytes()
a = np.array(Image.open(sys.argv[2]).convert('RGBA'))[..., 3] > 127
ut += np.packbits(a.astype(np.uint8)).tobytes(); open(sys.argv[3], 'wb').write(ut)
