"""Draw original side elevations on the Pebble colour grid."""
from PIL import Image, ImageDraw
from pathlib import Path

white, silver, grey, black = '#ffffff','#aaaaaa','#555555','#000000'
navy, blue, glass, ice = '#000055','#0055aa','#55aaff','#aaffff'
red, yellow, gold = '#ff0000','#ffff55','#ffaa00'

def start(w,h):
    global im,d
    im=Image.new('RGBA',(w,h))
    d=ImageDraw.Draw(im)

def save(name):
    im.save(Path(__file__).parent/'resources'/(name+'.png'),optimize=True)

def rect(x,y,w,h,c,r=0):
    d.rounded_rectangle((x,y,x+w-1,y+h-1),r,c)

def line(points,c,w=1):
    d.line(points,c,w)

def wheel(x,y,r,c):
    d.ellipse((x-r,y-r,x+r,y+r),c)

def window(x,y,w,h):
    rect(x,y,w,h,black,2)
    rect(x+1,y+1,w-2,h-2,navy,1)
    rect(x+1,y+2,w-2,2,blue)
    line([(x+7,y+2),(x+4,y+5)],glass)

def door(x,y,double):
    for i in range(1+double):
        a=x+i*11
        rect(a,y,11,56-y,red)
        rect(a+3,y+4,5,20,black,2)
        rect(a+4,y+6,3,6,navy)
        if i: rect(a,y,1,55-y,'#aa0000')

for model in ['ms96','desiro','m7']:
    start(280,64)
    double=model=='m7'
    roof=1 if double else 10
    for x in (51,229):
        rect(x-16,52,32,8,black,2)
        for a in (x-10,x+10):
            wheel(a,58,5,black)
            wheel(a,58,2,silver)
    rect(0,51,265,6,grey)
    rect(0,roof,257,55-roof,silver,3)
    rect(0,roof+6,259,47-roof,white)
    rect(0,50,268,4,navy)
    window(0,22,32,16)
    rect(37,roof,5,46 if double else 43,black)
    if model=='ms96':
        for y in [11,13,15]: rect(0,y,252,1,white)
        rect(0,16,205,2,gold)
        for x in range(65,195,19):window(x,20,19,16)
        for x in (46,201):door(x,18,False)
        rect(218,18,18,32,silver)
        rect(219,19,16,31,white)
        rect(224,22,6,23,black,3)
        window(241,20,13,16)
        rect(237,38,19,9,navy)
        for x in (243,250):
            wheel(x,43,2,white)
            wheel(x,43,1,navy)
        line([(243,43),(247,40),(250,43)],white)
        # Edge-on rubber gangway: the yellow front panel faces down the track.
        rect(256,9,19,48,grey,5)
        rect(260,9,17,48,black,5)
        rect(272,14,5,37,black)
        rect(271,53,9,4,grey)
        rect(263,13,1,39,grey)
    else:
        rect(0,roof,251,5,grey)
        rect(0,roof+1,250,2,silver)
        if double:
            for x in range(48,222,16):
                d.polygon([(x,5),(x+11,5),(x+14,17),(x+3,17)],navy)
                line([(x+2,7),(x+10,7)],blue,2)
            for x in range(74,190,20):window(x,34,19,12)
            for x in (47,197):door(x,23,True)
            rect(0,48,225,5,white)
            for y in (6,9,12):rect(226,y,15,2,grey)
            rect(223,21,5,15,black,1)
        else:
            rect(64,16,172,2,gold)
            rect(100,6,47,5,grey,2)
            for x in range(76,176,25):window(x,20,24,17)
            for x in (47,181):door(x,18,True)
            window(209,20,22,17)
            rect(209,40,22,4,silver)
        # Only the outline curves; no frontal glazing or foreshortening.
        d.polygon([(242,roof),(254,roof),(262,roof+4),(268,roof+12),
                   (276,40),(276,53),(240,53),(240,roof+6)],white)
        d.polygon([(248,roof),(256,roof),(263,roof+4),(269,roof+12),
                   (277,39),(270,40),(258,roof+10)],gold if double else yellow)
        line([(256,roof),(264,roof+4),(270,roof+13),(276,35)],black,2)
        d.polygon([(239,roof+10),(255,roof+10),(261,roof+22),
                   (240,roof+27 if not double else roof+22)],navy)
        line([(242,roof+12),(253,roof+12)],blue,3)
        rect(267,41,10,5,grey,2)
        rect(273,42,4,3,yellow)
        rect(255,49,22,8,black,2)
        rect(273,51,7,4,grey)
    save(model)
