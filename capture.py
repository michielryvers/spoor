"""Exercise the actual board renderer on a deterministic sample journey."""
import subprocess
from pathlib import Path
from time import time
from PIL import Image, ImageDraw, ImageFont

def emu(command,*args):
    subprocess.run(['pebble',command,'--emulator','gabbro',*args],check=True,capture_output=True)

now=int(time())
rows=[
    [300,'08:14','08:14','08:51',0,'IC 1510',6,0,0,'Genk',0,'-','-'],
    [1260,'08:27','08:22','09:04',5,'IC 512',9,0,0,'Eupen',0,'-','-'],
    [2160,'08:42','08:42','09:19',0,'IC 2810',4,1,0,'Hasselt',0,'-','-'],
    [3360,'09:02','09:02','09:39',0,'IC 2010',2,0,1,'Brussel',0,'-','-']
]
for row in rows:
    row[0]+=now
    row.append(37)
data='~'.join('|'.join(map(str,row)) for row in rows)
out=Image.new('RGB',(1200,350),'#edf3fa')
d=ImageDraw.Draw(out)
font=ImageFont.truetype('/usr/share/fonts/Adwaita/AdwaitaSans-Regular.ttf',18)
mask=Image.new('L',(260,260))
ImageDraw.Draw(mask).ellipse((0,0,259,259),255)
try:
    emu('send-app-message','--int','10000=0','10005='+str(now),'--string',
        '10001=Gent-Sint-Pieters','10002=Brussel-Centraal','10003='+data)
    for i,name in enumerate(['Next train','Delay','Platform change','Journey details']):
        if i: emu('emu-button','click','select' if i==3 else 'down')
        path=Path('build')/('board%d.png'%i)
        emu('screenshot','--no-open','--no-correction',str(path))
        x=20+300*i
        d.ellipse((x-5,20,x+264,289),'#172e46')
        out.paste(Image.open(path),(x,25),mask)
        d.text((x+130,318),name,font=font,fill='#092852',anchor='mm')
    out.save('mobile/boards.png')
finally:
    emu('install')
