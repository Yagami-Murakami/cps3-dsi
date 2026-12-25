"""Junta PPMs numa folha de contato PNG. Uso: ppm2png.py saida.png a.ppm b.ppm ..."""
import sys
from PIL import Image,ImageDraw
fs=sys.argv[2:];c=min(4,len(fs));r=(len(fs)+c-1)//c
o=Image.new('RGB',(c*384,r*236))
for i,f in enumerate(fs):
    o.paste(Image.open(f),(i%c*384,i//c*236+12));ImageDraw.Draw(o).text((i%c*384+2,i//c*236),f[-10:-4],fill=(255,255,0))
o.save(sys.argv[1])
