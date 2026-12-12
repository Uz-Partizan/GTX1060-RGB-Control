from PIL import Image, ImageDraw
from pathlib import Path
import struct,io
root=Path(__file__).resolve().parent
im=Image.new('RGBA',(256,256),(0,0,0,0)); d=ImageDraw.Draw(im)
d.rounded_rectangle((8,8,248,248),radius=54,fill='#151c28',outline='#40516c',width=7)
d.rounded_rectangle((33,78,223,174),radius=18,fill='#242d3b',outline='#6a7c96',width=4)
d.rounded_rectangle((47,95,65,156),radius=7,fill='#e879f9')
d.rounded_rectangle((76,95,94,156),radius=7,fill='#60a5fa')
d.rounded_rectangle((105,95,123,156),radius=7,fill='#2dd4bf')
d.rounded_rectangle((134,95,152,156),radius=7,fill='#f8fafc')
for x in [169,179,189,199,209]: d.rounded_rectangle((x,97,x+3,154),radius=1,fill='#6b7e95')
d.rounded_rectangle((47,178,83,190),radius=3,fill='#e0ad53')
d.rounded_rectangle((91,178,150,190),radius=3,fill='#e0ad53')
im.save(root/'app.ico',sizes=[(16,16),(32,32),(48,48),(64,64),(256,256)])
# Standard .res file, icons embedded as PNG with a group directory.
def record(typ,ident,data,flags=0x1030,lang=0x409):
    return struct.pack('<IIHHHHIHHII',len(data),32,0xffff,typ,0xffff,ident,0,flags,lang,0,0)+data+b'\0'*((-len(data))%4)
res=record(0,0,b'',0,0); entries=[]
for i,size in enumerate([16,32,48,64,256],1):
    b=io.BytesIO(); im.resize((size,size),Image.Resampling.LANCZOS).save(b,format='PNG'); data=b.getvalue();res+=record(3,i,data); entries.append(struct.pack('<BBBBHHIH',size%256,size%256,0,0,1,32,len(data),i))
res+=record(14,101,struct.pack('<HHH',0,1,len(entries))+b''.join(entries));(root/'app.res').write_bytes(res)
