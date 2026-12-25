# Icone original 32x32 (16 cores) inspirado no jogo: punho enluvado, faixas de cor laranja e o "3" de metal. Gera dsi/icone.gif
import math,os
from PIL import Image,ImageDraw
P=[(255,0,255),(24,8,8),(120,24,8),(200,64,8),(248,136,16),(255,208,56),(255,248,200),(96,8,16),(176,16,24),(232,48,40),(255,128,104),(48,56,88),(120,136,176),(208,220,240),(255,255,255),(16,40,120)]
im=Image.new('P',(32,32),3);im.putpalette([v for c in P for v in c]+[0]*(768-48));d=ImageDraw.Draw(im)
for y in range(32):                                   # fundo: laranja que escurece para baixo
    for x in range(32):
        v=x*0.35+(31-y)*0.9+((x+y)&1)*2.5;im.putpixel((x,y),5 if v>33 else 4 if v>20 else 3 if v>9 else 2)
for k in range(9):                                    # riscos de velocidade
    y=2+k*3;d.line([(31,y-2),(31-6-(k*5)%9,y)],fill=6 if k%2 else 5)
G=["....111111111.......","..1199999999911.....",".199aa99aa99aa91....","199aa99aa99aa9981...","19999199919991981111","199891989198919818c1","1998919891989198188c","1888818881888188188c",
   "18778877887788881881","1aaaaaaaa999988188c1","199999999aa99881881.","1888888889998818111.",".18777778888881.....","..1111188888811.....","......1dddddc1......","......1dcdcdcc1.....","......1bcbcbcb1....."]
for j,l in enumerate(G):                              # punho com luva
    for i,c in enumerate(l):
        if c!='.':im.putpixel((1+i,3+j),{'1':1,'7':7,'8':8,'9':9,'a':10,'b':11,'c':12,'d':13}.get(c,1))
T=["111111111111","1eeeeeeeeed1","1eddddddddc1","1111111ddcc1","....1eddcc1.","....1edddc1.","....111dddc1","111111.1ddc1","1edd1111ddc1","1edddddddcc1","11dccccccc1.",".111111111.."]
for j,l in enumerate(T):                              # "3" de metal
    for i,c in enumerate(l):
        if c!='.':im.putpixel((18+i,18+j),{'1':1,'c':12,'d':13,'e':14}[c])
d.rectangle([0,0,31,31],outline=1)
o=os.path.dirname(os.path.abspath(__file__));im.save(o+'/icone.gif',optimize=False);im.convert('RGB').resize((320,320),0).save(o+'/../build/icone-grande.png')
