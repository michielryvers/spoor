"""A looping canal-side village. Coordinates use the watch's horizon at y=100."""
from pathlib import Path
from PIL import Image, ImageDraw

for style in ('spring','summer','autumn','night','snow','winter'):
    dark=style=='night'
    snow=style=='snow'
    ink='#000055' if not dark else '#000000'
    wall='#ffffaa' if not dark else '#000055'
    light='#ffffff' if not dark else '#0055aa'
    brick='#aa5500' if not dark else '#000055'
    tile='#ff5555' if not dark else '#000000'
    slate='#005555' if not dark else '#000000'
    shade='#555555' if not dark else '#000000'
    glass='#0055aa' if not dark else '#ffff55'
    leaf={'spring':'#ffaaaa','summer':'#00aa55','autumn':'#ffaa00',
          'night':'#0055aa','snow':'#ffffff','winter':'#aaaaaa'}[style]
    hedge='#005555' if not dark else '#000055'
    im=Image.new('RGBA',(520,102))
    d=ImageDraw.Draw(im)
    def rect(x,y,w,h,c):
        d.rectangle((x,y,x+w-1,y+h-1),c)
    def disc(x,y,r,c):
        d.ellipse((x-r,y-r,x+r,y+r),c)
    def tree(x,y,r):
        rect(x-1,y,3,101-y,ink)
        for dx,dy,k in [(-r//2,1,r-2),(r//2,2,r-2),(0,-r//2,r)]:
            disc(x+dx,y+dy,k,hedge)
            disc(x+dx-1,y+dy-2,k-2,leaf)
    def house(x,y,w,facade,roof,stepped=False):
        rect(x,y,w,101-y,facade)
        rect(x+w-3,y,3,101-y,shade)
        rect(x+w-6,y-8,3,8,brick)
        if stepped:
            for i in range(4):rect(x+i*2,y-2*i-2,w-i*4,2,facade)
            rect(x+w//2-1,y-4,2,3,glass)
        else:
            for i in range(6):
                rect(x-1+i,y-i-1,w+2-2*i,1,light if snow and i>1 else roof)
            rect(x-1,y,w+2,1,ink)
        for a in range(x+2,x+w-4,5):
            rect(a,y+3,2,4,glass)
            if y<87:rect(a,y+10,2,4,glass)
        rect(x+w//2-1,95,3,6,ink)
    # One end of the village opens onto meadows and a brick viaduct.
    for x,y,r in [(8,89,6),(26,85,8),(107,92,5),(132,85,7),(225,81,8),
                  (245,90,6),(261,82,9),(275,87,7),(417,88,5),(452,83,8),
                  (463,90,6),(503,88,6)]:
        tree(x,y,r)
    for x in range(302,402,25):
        d.arc((x,79,x+25,115),180,360,brick,4)
        rect(x-2,91,5,10,brick)
    rect(298,76,108,6,brick)
    rect(297,75,110,2,ink)
    for x in range(299,407,6):rect(x,72,1,3,ink)
    rect(299,71,107,1,ink)
    for x in (296,400):rect(x,76,7,25,shade)
    house(426,86,24,wall,tile)
    house(470,88,27,light,slate)
    # Atomium seen along a face diagonal. Paint the rear tubes first.
    steel='#aaaaaa' if not dark else '#0055aa'
    shine='#ffffff' if not dark else '#aaffff'
    nodes=[(75,49),(58,65),(92,65),(75,82),(75,72),
           (55,79),(95,79),(75,60),(75,94)]
    def tube(a,b):
        x,y=nodes[a]
        u,v=nodes[b]
        d.line((x,y,u,v),ink,3)
        d.line((x,y,u,v),steel)
    def sphere(i):
        x,y=nodes[i]
        r=4 if i in (1,2,3,4) else 5
        disc(x,y,r,ink)
        disc(x,y,r-1,steel)
        rect(x-r+2,y,2*r-3,2,'#000055' if dark else '#555555')
        rect(x-2,y-2,3,1,shine)
        rect(x+1,y+2,2,1,'#ffff55' if dark else shine)
        if dark:rect(x-2,y+1,1,1,'#ffffaa')
    for i,base in [(5,50),(6,100),(8,75)]:
        d.line([nodes[i],(base,100)],ink,4)
        d.line([nodes[i],(base,100)],steel,2)
    for a,b in [(0,1),(0,2),(1,3),(2,3),(3,8),(1,5),(2,6),
                (4,1),(4,2),(4,0),(4,8),(5,8),(6,8),(4,5),(4,6)]:
        tube(a,b)
    for i in (1,2,3,4):sphere(i)
    for a,b in [(0,7),(7,5),(7,6),(7,4)]:tube(a,b)
    for i in (0,5,6,7,8):sphere(i)
    for a in range(49,104,8):disc(a,100,4,hedge)
    # Village silhouette: bell tower, terraced houses and stepped gables.
    rect(146,70,15,28,wall)
    rect(157,70,4,28,brick)
    d.polygon([(143,70),(153,48),(163,70)],ink)
    d.polygon([(143,70),(153,48),(152,70)],slate)
    rect(153,44,1,8,ink)
    rect(151,46,5,1,ink)
    rect(144,70,19,2,ink)
    disc(153,77,4,ink)
    disc(153,77,3,'#ffffaa')
    d.line([(153,75),(153,77),(155,78)],ink)
    house(114,90,17,light,tile)
    house(132,86,16,brick,slate,True)
    house(148,90,20,light,tile)
    house(167,82,17,wall,slate,True)
    house(184,87,22,light,tile)
    house(206,84,16,brick,tile,True)
    house(221,91,17,wall,slate)
    for x in (39,93,110,191,236,288,405,411,497):
        tree(x,96,5)
    rect(0,100,520,2,light if snow else hedge)
    im.crop((0,42,520,102)).save(Path(__file__).parent/'resources'/f'{style}.png',optimize=True)
