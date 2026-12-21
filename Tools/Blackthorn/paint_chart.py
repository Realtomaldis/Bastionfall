"""Generate original painted HUD masks and a north-up chart from the Hollow plan."""
import math as m, zlib, struct, random
from pathlib import Path
from hollow import Hollow
out = Path(__file__).resolve().parents[2]/'Resources/Village'
rng=random.Random(1717)
def chunk(name,data):
    return struct.pack('>I',len(data))+name+data+struct.pack('>I',zlib.crc32(name+data))
def save(name):
    raw=b''.join(b'\0'+data[y*w*4:(y+1)*w*4] for y in range(h))
    (out/(name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
def start(width,height):
    global w,h,data
    w,h=width,height
    data=bytearray(w*h*4)
def dot(x,y,c):
    if 0<=x<w and 0<=y<h:
        i=(y*w+x)*4
        data[i:i+4]=bytes(c)
def poly(pts,c):
    for y in range(max(0,int(min(b for a,b in pts))),min(h,int(max(b for a,b in pts))+1)):
        xs=sorted(a+(y-b)*(u-a)/(v-b) for (a,b),(u,v) in zip(pts,pts[1:]+pts[:1]) if (b<=y<v or v<=y<b))
        for l,r in zip(xs[::2],xs[1::2]):
            for x in range(max(0,round(l)),min(w,round(r))):dot(x,y,c)
def disc(x,y,r,c):
    poly([(x+r*m.cos(i*m.pi/16),y+r*m.sin(i*m.pi/16)) for i in range(32)],c)
def line(x,y,u,v,t,c):
    n=t/2/max(.01,m.hypot(u-x,v-y))
    a,b=(v-y)*n,(x-u)*n
    poly([(x-a,y-b),(x+a,y+b),(u+a,v+b),(u-a,v-b)],c)
white=(255,255,255,255)
clear=(255,255,255,0)
start(768,192)
for y in range(h):
    margin=4+int(8*m.sin(y*.23)**2)+rng.randrange(10)
    streak=rng.randrange(4,24)
    for x in range(w):
        edge=min(y-3-2*m.sin(x/31)-rng.random()*3, h-y-5-1.5*m.cos(x/17)-rng.random()*4, (min(x,w-x)-margin)*.5)
        grain=rng.random()
        a=255-streak//2-int(10*grain)-int(8*m.sin(.034*x+.041*y)**2)
        if grain<.012:a-=rng.randrange(20,100)
        if edge<2:a=int(a*max(0,(edge+2)/4))
        dot(x,y,(255,255,255,a))
for i in range(240):
    x,y=rng.randrange(w),rng.randrange(h)
    line(x,y,x+rng.randrange(4,110),y-rng.random()*3,rng.random()*1.6,(255,255,255,rng.randrange(90,230)))
save('Drybrush')
start(512,512)
for k in range(16):
    ox,oy=k%4*128,k//4*128
    def p(coords,c=white):poly([(ox+x,oy+y) for x,y in coords],c)
    def d(x,y,r,c=white):disc(ox+x,oy+y,r,c)
    def l(x,y,u,v,t,c=white):line(ox+x,oy+y,ox+u,oy+v,t,c)
    if k==0:
        p([(8,78),(17,52),(52,28),(93,25),(117,47),(114,72),(84,96),(37,104),(12,94)])
        for x in [30,53,76]:l(x,32,x+16,61,6,clear)
    if k==1:
        p([(8,54),(120,54),(103,90),(81,105),(43,105),(22,88)])
        for x in [39,62,85]:l(x,45,x-8,17,7)
        l(18,64,110,64,4,clear)
    if k==2:
        l(24,9,60,60,7);l(104,9,68,60,7);d(64,78,39);d(64,78,29,clear)
        p([(64,54),(82,78),(64,101),(46,78)])
    if k==3:
        p([(70,5),(97,49),(104,81),(80,111),(45,114),(20,87),(24,50),(46,68)])
        p([(62,65),(78,92),(63,119),(46,92)],clear)
    if k==4:
        p([(40,76),(88,22),(118,9),(107,41),(53,88)])
        l(24,56,71,105,11);l(50,79,19,109,12);d(18,109,10);l(56,71,104,24,4,clear)
    if k==5:
        p([(11,24),(64,9),(117,24),(108,73),(93,96),(64,119),(31,94),(17,68)])
        p([(64,20),(104,32),(96,70),(64,104)],clear)
    if k==6:
        d(64,64,53);d(64,64,44,clear);p([(26,44),(48,58),(64,31),(80,58),(102,44),(92,85),(37,85)])
    if k==7:
        p([(64,117),(13,65),(7,41),(17,20),(39,12),(55,18),(64,29),(77,16),(95,12),(115,24),(121,43),(113,68)])
        l(21,39,31,26,4,clear)
    if k in (8,9):
        d(64,64,32 if k==8 else 49)
        if k==9:d(85,43,43,clear)
        else:
            for j in range(8):
                a=j*m.pi/4;l(64+40*m.sin(a),64+40*m.cos(a),64+57*m.sin(a),64+57*m.cos(a),8)
    if k in (10,11,12,13):
        d(32,57,23);d(60,43,31);d(94,55,25);l(32,62,96,62,33)
        if k==11:
            for y in (90,104):l(24,y,103,y,6)
        if k==12:
            for x in [38,65,92]:l(x,86,x-12,112,8)
        if k==13:p([(63,69),(43,100),(62,96),(53,123),(88,85),(69,86),(78,69)])
    if k==14:
        p([(15,14),(34,14),(34,32),(54,32),(54,14),(74,14),(74,32),(94,32),(94,14),(113,14),(113,50),(103,56),(103,111),(25,111),(25,56),(15,50)])
        d(64,87,15,clear);l(64,87,64,116,30,clear)
    if k==15:p([(64,2),(75,53),(126,64),(75,75),(64,126),(53,75),(2,64),(53,53)])
    for i in range(36):
        x,y=rng.randrange(16,104),rng.randrange(15,110);l(x,y,x+rng.randrange(2,10),y-2,1,clear)
save('Sigils')
start(768,768)
scene=Hollow().build()
for y in range(h):
    for x in range(w):
        v=int(5*m.sin(x*.04+y*.06)+rng.uniform(-6,6)+4*m.cos(x*.08-y*.037))
        base=(31,65,74) if 499<x<547 else (47,56,55)
        dot(x,y,tuple(i+v for i in base)+(255,))
for i in range(950):
    x,y=rng.randrange(768),rng.randrange(768)
    if 499<x<547:line(x,y,x-1,y+19,1,(63,99,106,255))
    elif m.hypot(x-384,y-384)>180 and abs(x-384)>24 and abs(y-384)>24:
        r=rng.randrange(4,12)
        poly([(x-r,y+r),(x,y-r),(x+r,y+r)],(27,38,37,255))
        line(x-r,y+r,x,y-r,1,(87,98,83,255))
def box(x,y,a,b,angle,c):
    u,v=m.sin(m.radians(angle)),m.cos(m.radians(angle))
    poly([(384+4.8*(y+i*u+j*v),384-4.8*(x+i*v-j*u)) for i,j in [(-a/2,-b/2),(a/2,-b/2),(a/2,b/2),(-a/2,b/2)]],c)
for obj in scene.parts:
    x,y,z=obj.centre;a,b,t=obj.size
    if obj.group in ('Roads','Lanes') and obj.surface in ('earth','silt','grit'):
        box(x,y,a,b,obj.rotation[2],(114,106,84,255))
box(-42,0,48,7,0,(114,106,84,255))
box(27,29,1.8,11,0,(165,146,104,255))
box(0,29,6,11,0,(165,146,104,255))
for obj in scene.parts:
    x,y,z=obj.centre;a,b,t=obj.size
    if z>2 and min(a,b)>1 and obj.surface in ('roof','slate','thatch_base','stone','shale','reed','straw') and max(a,b)<22:
        box(x,y,a+.7,b+.7,obj.rotation[2],(21,24,24,255))
        box(x,y,a,b,obj.rotation[2],(153,148,127,255))
for i in range(4):
    box(45+i*3,14,1.8,11,0,(137,120,73,255))
for i in range(48,768,48):
    for j in range(0,768,7):
        dot(i,j,(98,105,94,255));dot(j,i,(98,105,94,255))
save('HollowChart')

start(512,512)
for y in range(144):
    for x in range(148,364):
        r=m.hypot(x-256,y-256)
        if 141<r+rng.random()*2<251 and abs(m.atan2(x-256,256-y))<.380:
            dot(x,y,(255,255,255,rng.randrange(225,256)))
save('Arc')

# Steel, brass and leather illustrations. Each tile has a matching white mask below.
start(512,512)
steel=(146,177,184,255)
light=(240,237,215,255)
shadow=(63,87,100,255)
gold=(231,167,48,255)
wood=(126,65,39,255)
def blade(a,b):return (round(70+.707*(a+b)),round(186+.707*(b-a)))
def form(pts,c):poly([blade(a,b) for a,b in pts],c)
form([(0,-17),(185,-11),(239,0),(185,11),(0,17)],light)
form([(0,0),(235,0),(182,10),(0,14)],steel)
form([(6,0),(208,0),(18,6)],shadow)
form([(10,-9),(178,-5),(28,-2)],steel)
form([(-58,-8),(0,-10),(0,10),(-58,8)],wood)
for j in range(-54,-7,8):
    line(*blade(j,-8),*blade(j+6,8),3,gold)
form([(-13,-53),(6,-45),(10,-18),(15,0),(10,18),(6,45),(-13,53),(-4,30),(-10,0),(-4,-30)],gold)
form([(-13,-53),(-5,-29),(-10,0),(-5,29),(-13,53),(0,46),(4,0),(0,-46)],wood)
for a in [-63,0]:
    disc(*blade(a,0),13,gold);disc(*blade(a,0),8,shadow);disc(*blade(a,0),4,light)
for sign in [-1,1]:
    def limb(a,b):return (384+.707*(b+sign*a),128+.707*(b-sign*a))
    line(*limb(143,9),*limb(0,48),2,light)
    pts=[(0,-51),(28,-51),(80,-41),(126,8),(145,9)]
    for j,(a,b) in enumerate(pts[:-1]):
        u,v=pts[j+1]
        line(*limb(a,b),*limb(u,v),[18,13,8,5][j],wood)
        line(*limb(a,b-4),*limb(u,v-4),3,gold)
    for i in range(4,29,6):line(*limb(i,-59),*limb(i+3,-43),3,gold)
line(422,166,305,49,5,steel)
poly([(294,38),(322,48),(305,51),(304,67)],light)
poly([(410,154),(411,168),(430,187),(425,171),(442,175),(422,155)],gold)
for y in range(256):
    for x in range(512):
        i=(y*w+x)*4
        if data[i+3]:
            dot(x,y+256,white)
            n=rng.randrange(-19,18)
            for j in range(3): data[i+j]=max(0,min(255,data[i+j]+n))
save('Armoury')

