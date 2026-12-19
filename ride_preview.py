"""Step through the native loader in a temporary emulator build for the phone preview."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import shutil

root = Path(__file__).resolve().parent
with TemporaryDirectory() as tmp:
    app = Path(tmp)/'spoor'
    shutil.copytree(root,app,ignore=shutil.ignore_patterns('build','mobile','.lock*','.git','.env*'))
    (app/'src/pkjs/index.js').write_text("Pebble.addEventListener('ready',function(){});")
    src = app/'src/c/spoor.c'
    src.write_text(src.read_text().replace('  if(!state)return;', '''
  Tuple *sample=dict_find(it,10100);
  if(sample){
    if(anim){app_timer_cancel(anim);anim=NULL;}
    if(timeout){app_timer_cancel(timeout);timeout=NULL;}
    int n=sample->value->int32;
    if(n>=800){
      index_now=2;
      detail=n<811;
      direction=detail?1:-1;
      frame=(n-800)%11;
      motion=frame==10?STILL:FLIP;
      layer_mark_dirty(layer);
      return;
    }
    if(n%100==0){
      static const int examples[][3]={
        {DAWN,SUNNY,SPRING},{NOON,SUNNY,SUMMER},{DUSK,SUNNY,AUTUMN},
        {NIGHT,SUNNY,SUMMER},{DAY,GREY,WINTER},{DAY,RAIN,SPRING},
        {NIGHT,SNOW,WINTER},{DAY,PARTIAL,SUMMER}};
      int i=n/100;
      scene(i%3);phase=examples[i][0];weather=examples[i][1];season=examples[i][2];
    }
    n%=100;
    ride_frame=n<75?n:75;
    frame=n<75?0:n-75;
    motion=n<75?RIDE:n<85?ARRIVE:STILL;
    layer_mark_dirty(layer);
    return;
  }
  if(!state)return;''').replace('tick_timer_service_subscribe(MINUTE_UNIT,tick);','(void)tick;'))
    script = '''
import uuid,time
from libpebble2.services.appmessage import AppMessageService, Int32, CString
from libpebble2.services.screenshot import Screenshot
from PIL import Image,ImageDraw
service=AppMessageService(pebble)
def send(d):
    service.send_message(uuid.UUID("69fdde57-dc41-4cf8-bbf5-8d0349d286bc"),d)
    time.sleep(.065)
now=int(time.time())
rows='~'.join(str(now+m*60)+'|'+r+'|37' for m,r in [
 (8,'08:14|08:14|08:51|0|IC 1510|6|0|0|Genk|0|-|-'),
 (21,'08:27|08:22|09:04|5|IC 512|9|0|0|Eupen|0|-|-'),
 (36,'08:42|08:42|09:19|0|IC 2810|4|1|0|Hasselt|0|-|-')])
send({10000:Int32(0),10005:Int32(now),10001:CString('Gent-Sint-Pieters'),10002:CString('Brussel-Centraal'),10003:CString(rows)})
mask=Image.new('L',(260,260))
ImageDraw.Draw(mask).ellipse((0,0,259,259),255)
frames=[]
for n in range(822):
    if n%100>=86:continue
    if n%100==0:frames=[]
    send({10100:Int32(n)})
    data=Screenshot(pebble).grab_image()
    im=Image.frombytes('RGB',(260,260),b''.join(map(bytes,data)))
    frame=Image.new('RGB',(260,260),'#ffffff')
    frame.paste(im,mask=mask)
    frames.append(frame)
    if n==821:
        frames[0].save('journey.gif',save_all=True,append_images=frames[1:],duration=([20,30]*5+[1600])*2,loop=0)
    elif n%100==85:
        frames[0].save(['ride.gif','desiro.gif','m7.gif','night.gif','grey.gif','rain.gif','snow.gif','clouds.gif'][n//100],save_all=True,append_images=frames[1:],duration=[40]*75+[20,30]*5+[1600],loop=0)
service.shutdown()
'''
    def cli(*args, **kw):
        run(['pebble',*args],cwd=app,check=True,**kw)
    cli('build')
    try:
        cli('install','--emulator','gabbro')
        cli('repl','--emulator','gabbro',input=f'exec({script!r})\n',text=True)
        from PIL import Image
        sheet=Image.new('RGB',(1040,520))
        names=('ride.gif','desiro.gif','m7.gif','night.gif','grey.gif','rain.gif','snow.gif','clouds.gif')
        for i,name in enumerate(names):
            with Image.open(app/name) as film:
                film.seek(23)
                sheet.paste(film,(i%4*260,i//4*260))
            shutil.copyfile(app/name,root/'mobile'/name)
        sheet.save(root/'mobile/skies.png')
        shutil.copyfile(app/'journey.gif',root/'mobile/journey.gif')
    finally:
        run(['pebble','install','--emulator','gabbro'],cwd=root,check=True)
