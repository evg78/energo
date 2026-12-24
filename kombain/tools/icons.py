import math,struct,sys,zlib
try: import cairo
except ImportError: import cairocffi as cairo
import numpy as np
def surf(S):
    s=cairo.ImageSurface(cairo.FORMAT_ARGB32,S,S);c=cairo.Context(s);c.set_source_rgb(1,1,1);c.paint();c.scale(S/100,S/100);c.set_source_rgb(0,0,0);c.set_line_cap(cairo.LINE_CAP_ROUND);c.set_line_join(cairo.LINE_JOIN_ROUND);return s,c
K=(0,0,0);G=(.62,.62,.62);L=(.82,.82,.82);W=(1,1,1)
def sun(c,x,y,r,w=4,rays=8):
    c.set_line_width(w);c.arc(x,y,r,0,7);c.set_source_rgb(*W);c.fill_preserve();c.set_source_rgb(*K);c.stroke()
    for i in range(rays):
        a=i*2*math.pi/rays;c.move_to(x+(r+6)*math.cos(a),y+(r+6)*math.sin(a));c.line_to(x+(r+6+r*.55)*math.cos(a),y+(r+6+r*.55)*math.sin(a))
    c.stroke()
def moon(c,x,y,r,w=4):
    c.set_line_width(w);c.new_path();c.arc(x,y,r,math.radians(300),math.radians(150));
    c.curve_to(x-r*.1,y+r*.65,x+r*.75,y-r*.05,x+r*math.cos(math.radians(300)),y+r*math.sin(math.radians(300)));c.close_path();c.set_source_rgb(*W);c.fill_preserve();c.set_source_rgb(*K);c.stroke()
def cloud(c,x,y,s,fill=W,w=4):
    c.save();c.translate(x,y);c.scale(s,s);c.new_path();c.arc(-20,8,14,math.pi*.5,math.pi*1.45);c.arc(-6,-8,17,math.pi*1.05,math.pi*1.75);c.arc(17,-2,14,math.pi*1.4,math.pi*.1);c.arc(24,11,11,math.pi*1.76,math.pi*.5);c.close_path()
    c.restore();c.set_source_rgb(*fill);c.fill_preserve();c.set_source_rgb(*K);c.set_line_width(w);c.stroke()
def drops(c,xs,y0,y1,w=4):
    c.set_line_width(w);c.set_source_rgb(*K)
    for i,x in enumerate(xs):
        d=(i%2)*5;c.move_to(x,y0+d);c.line_to(x-5,y1+d)
    c.stroke()
def flake(c,x,y,r,w=3):
    c.set_line_width(w);c.set_source_rgb(*K)
    for i in range(3):
        a=i*math.pi/3+math.pi/6;c.move_to(x-r*math.cos(a),y-r*math.sin(a));c.line_to(x+r*math.cos(a),y+r*math.sin(a))
    c.stroke()
def i_clear(c):sun(c,50,50,20)
def i_night(c):moon(c,50,50,28)
def i_part(c):sun(c,38,36,15);cloud(c,55,62,.95)
def i_partn(c):moon(c,36,36,19);cloud(c,55,62,.95)
def i_cloud(c):cloud(c,60,40,.8,L);cloud(c,46,58,1.05)
def i_fog(c):
    cloud(c,50,38,.95);c.set_line_width(5)
    for y,a,b in((66,18,82),(78,26,90),(90,14,74)):c.move_to(a,y);c.line_to(b,y)
    c.stroke()
def i_drizzle(c):cloud(c,50,42,1.05);drops(c,(36,52,68),72,79)
def i_rain(c):cloud(c,50,38,1.05,L);drops(c,(32,45,58,71),68,86,4.5)
def i_snow(c):
    cloud(c,50,38,1.05)
    for x,y in((32,74),(52,82),(72,74)):flake(c,x,y,8)
def i_sleet(c):cloud(c,50,38,1.05,L);drops(c,(34,),70,86);flake(c,52,80,8);drops(c,(74,),70,86)
def i_storm(c):
    cloud(c,50,36,1.05,G);c.new_path()
    for p in((54,56),(40,78),(51,78),(44,96),(66,70),(54,70),(62,56)):c.line_to(*p)
    c.close_path();c.set_source_rgb(*W);c.fill_preserve();c.set_source_rgb(*K);c.set_line_width(4);c.stroke()
def i_err(c):
    c.set_line_width(5);c.move_to(50,14);c.line_to(90,84);c.line_to(10,84);c.close_path();c.stroke();c.set_line_width(7);c.move_to(50,38);c.line_to(50,60);c.stroke();c.arc(50,72,4.5,0,7);c.fill()
def i_news(c):
    c.set_line_width(5);c.rectangle(14,18,58,66);c.stroke();c.move_to(72,34);c.line_to(87,34);c.line_to(87,76);c.curve_to(87,86,72,86,72,76);c.stroke();c.rectangle(24,29,20,17);c.fill();c.set_line_width(4)
    for y,a in((31,52),(43,52),(56,24),(66,24),(75,24)):c.move_to(a,y);c.line_to(62,y)
    c.stroke()
def i_fact(c):
    c.set_line_width(5);c.new_path();c.arc(50,40,26,math.radians(130),math.radians(50));c.curve_to(62,66,61,68,61,74);c.line_to(39,74);c.curve_to(39,68,38,66,33.3,60);c.stroke();c.move_to(40,83);c.line_to(60,83);c.move_to(45,91);c.line_to(55,91);c.stroke();c.set_line_width(4);c.move_to(41,44);c.line_to(50,52);c.line_to(59,44);c.move_to(50,52);c.line_to(50,72);c.stroke()
def i_gear(c):
    c.set_line_width(5);n=8;c.new_path()
    for i in range(n):
        a=i*2*math.pi/n
        for da,r in((-.27,29),(-.17,39),(.17,39),(.27,29)):c.line_to(50+r*math.cos(a+da),50+r*math.sin(a+da))
    c.close_path();c.stroke();c.arc(50,50,12,0,7);c.stroke()
F=[i_clear,i_night,i_part,i_partn,i_cloud,i_fog,i_drizzle,i_rain,i_snow,i_sleet,i_storm,i_err,i_news,i_fact,i_gear]
out=b'';idx=[]
prev=[]
for n,f in enumerate(F):
    for S in((260,) if n<11 else(150,)):
        s,c=surf(S);f(c);s.flush();a=np.frombuffer(bytes(s.get_data()),np.uint8).reshape(S,-1,4)[:,:S,1];q=np.round(a/17).astype(np.uint8);prev.append(a)
        if S%2:q=np.pad(q,((0,0),(0,1)),constant_values=15)
        out+=struct.pack('<BBHH',n,0,S,q.shape[1])+((q[:,0::2]<<4)|q[:,1::2]).tobytes()
open(sys.argv[1],'wb').write(out)
from PIL import Image
sheet=Image.new('L',(8*270,3*270),255);k=0
for a in prev:
    if 1:sheet.paste(Image.fromarray(a),((k%8)*270,(k//8)*270));k+=1
sheet.resize((1080,405)).save(sys.argv[2])
