"""Arrange unmodified offscreen game renders into a numbered reference plate."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import sys,re
here=Path(__file__).resolve().parent
base=here.parents[1]
names=re.findall(r'"([^"]+)"',(base/'src/horror_render.hpp').read_text().split('scareNames[30]={')[1].split('};')[0])
colors=re.findall(r"'([0-9a-f]{6})'",(here/'build.py').read_text().split("HUES=[")[1].split("]")[0])
source=Path(sys.argv[1])
out=Path(sys.argv[2])
def font(file,size):return ImageFont.truetype(str(base/'fonts'/(file+'.ttf')),size)
label=font('DMSans_700Bold',23)
small=font('DMSans_400Regular',24)
title=font('BarlowCondensed_700Bold',74)
headline=font('BarlowCondensed_700Bold',31)
paper='#0c0d11'; white='#eff3f6'; grey='#a0a9b9'; rose='#ff706a'
w,h=464,261
edge=56;stride=w+18;line=h+68
W=edge*2+stride*5-18
H=edge+178+3*(line*2+91)
canvas=Image.new('RGB',(W,H),paper)
d=ImageDraw.Draw(canvas)
d.text((edge,37),'HOUSE RUNNER  /  ART REFERENCE',font=label,fill=rose)
d.text((edge,67),'JUMP SCARE CREATURES',font=title,fill=white)
d.text((W-edge,83),'30 CHARACTERS   /   3D ANIMATION   /   OPENGL',font=label,fill=grey,anchor='ra')
d.text((W-edge,119),'Use scare 1 through scare 30 in the console to preview each appearance.',font=small,fill=grey,anchor='ra')
for group,heading in enumerate(('SPECTERS','THE UNDEAD','SUPERNATURAL BEASTS')):
    top=181+group*(2*line+91)
    d.line((edge,top,W-edge,top),fill='#34363f',width=2)
    d.text((edge,top+14),heading,font=headline,fill=white)
    d.text((W-edge,top+18),f'{group*10+1:02d}  —  {group*10+10:02d}',font=label,fill=grey,anchor='ra')
    for j in range(10):
        i=group*10+j
        pic=Image.open(source/f'{i}.ppm').resize((w,h),Image.Resampling.LANCZOS)
        x=edge+j%5*stride
        y=top+66+j//5*line
        canvas.paste(pic,(x,y))
        d.text((x+1,y+h+11),f'{i+1:02d}',font=label,fill='#'+colors[i])
        d.text((x+51,y+h+11),names[i],font=label,fill=white)
canvas.save(out,quality=94,subsampling=0)
