"""Original Blackthorn raiders. Run blender -b --python-exit-code 1 -P Tools/Blackthorn/raiders.py."""
from pathlib import Path
import sys
from math import sin, cos, tau
from functools import partial

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_rig import build, BONES
from friendly import animate
from harness import Kit, BRASS, RIM, EDGE

ash, iron, bone, pitch, rust = '65596b', '383446', 'bdb49a', '141221', '914831'


def sculpt(role, append, weave, gradient, modular=False):
    heavy, spirit = role == 'Warden', role == 'Wisp'
    cloth, trim, fire = {
        'Waxbound': ('852e30', 'c9814a', 'ff5116'),
        'Wisp': ('323459', '528687', '39fff3'),
        'Warden': ('562139', 'aa7651', 'ff3024')
    }[role]
    def stem(bind, c, a, b, r, tip=None):
        k = Kit()
        k.stem(a, b, r, r if tip is None else tip, c, 10)
        append(k, bind)
    def jewel(bind, c, p, r):
        k = Kit()
        k.stud(*p, r, c)
        if c == fire:
            k.colours = [(*rgba[:3], 0.) for rgba in k.colours]
        append(k, bind)
    def band(bind, c, z, x, y, height, dx=0, dy=0):
        weave(c, [(z,x*.91,y*.91,dx),(z+height*.15,x,y,dx),
                  (z+height*.85,x,y,dx),(z+height,x*.94,y*.94,dx)], bind, dy)
    def trunk(z):
        return gradient('pelvis','spine',88,103)(z) if z < 104 else gradient('spine','chest',104,123)(z)

    # Split scalloped panels follow the corresponding thigh at the hem.
    for i in range(16):
        t = tau*i/16
        leg = 'thigh_r' if sin(t)>0 else 'thigh_l'
        length = (39 if spirit else 26) + (i*7)%13
        k = Kit()
        k.shell(cloth if i%3 else pitch, [(94-length,1,1,19*cos(t),25*sin(t)),
                (102-length,4,5,18*cos(t),24*sin(t)),(91,5,6,14*cos(t),18*sin(t)),
                (98,3,4,13*cos(t),16*sin(t))], 8)
        append(k, gradient(leg,'pelvis',60,95))
    band(trunk, pitch, 88, 11 if spirit else 16, 15 if spirit else 20, 52)
    band(trunk, iron, 92, 18, 23, 10)
    for z in (92,100):
        band(trunk, trim, z, 18.6, 23.3, 1.6)
    jewel('spine', BRASS, (19,0,97), 5)
    jewel('spine', pitch, (22,0,97), 3)
    if spirit:
        for s in (-1,1):
            for i in range(5):
                z = 108+i*5
                stem(trunk, bone, (13,0,z), (12,s*(13+i),z+3), 1.8,1.4)
                stem(trunk, bone, (12,s*(13+i),z+3), (-4,s*18,z+1),1.4)
        stem('chest', bone, (13,0,113), (14,0,139), 2)
        # A lantern of floating vertebrae hangs behind the hood.
        for i in range(6):
            jewel('chest', trim, (-17-i,0,111+i*6), 4)
    else:
        for i in range(4):
            z = 102+i*8
            r = 19+i*1.6 if heavy else 16+i
            band(trunk, RIM if heavy else iron, z,r,r+6,13)
            band(trunk, trim if heavy else rust,z,r+.5,r+6.5,2)
            for s in (-1,1):
                jewel(trunk, BRASS,(r*.85,s*(r+6)*.53,z+5),1.3)
        for s in (-1,1):
            stem('chest', trim, (24 if heavy else 20,0,117),(10,s*23,139),2)
        jewel('chest', pitch,(25 if heavy else 20,0,118),6)
        jewel('chest', fire,(29 if heavy else 24,0,118),3)
    band('chest', cloth,135,22,30 if heavy else 25,11)
    band('chest', trim,142,21,24,2)
    h = 'head'
    band(h,pitch,143,14,14,32,3)
    if spirit:
        weave(cloth,[(140,19,22,-4),(151,18,18,-3),(171,18,17,-1),(182,14,15,-4),
                     (192,9,10,-12),(200,3,4,-24),(199,1,1,-31)],h,folds=.8)
        band(h,pitch,149,9,13,25,11)
        for s in (-1,1):
            stem(h,trim,(13,s*13,146),(18,s*13,170),2.3)
            stem(h,trim,(18,s*13,170),(20,0,178),2.3)
            stem(h,bone,(15,s*10,157),(18,s*5,148),2)
            stem(h,iron,(0,s*12,170),(-9,s*20,192),5,3)
            stem(h,trim,(-9,s*20,192),(-27,s*24,206),3,.25)
    elif heavy:
        weave(RIM,[(162,17,18,3),(168,19,19,3),(180,16,17,1),(188,9,10,0),(191,2,2,-2)],h)
        band(h,BRASS,167,20,20,3,3)
        for s in (-1,1):
            stem(h,iron,(11,s*13,170),(14,s*9,142),5,3)
            stem(h,trim,(0,s*12,174),(-4,s*29,181),8,6)
            stem(h,bone,(-4,s*29,181),(-8,s*35,194),6,4)
            if s>0:
                stem(h,bone,(-8,35,194),(3,32,207),4,.3)
            for i in range(3):
                stem(h,trim,(18,s*(2+i*3),158),(16,s*(2+i*3),145+i*2),1)
        stem(h,BRASS,(19,0,158),(21,0,181),2,1)
    else:
        wax='efd298'
        weave(wax,[(145,3,5,14),(152,7,11,12),(169,10,15,10),(177,8,12,7)],h)
        for i in range(-3,4):
            stem(h,wax,(18-abs(i),i*3,158),(18-abs(i),i*3,145-(i*3)%7),1.7,.45)
        band(h,rust,172,18,18,5,4)
        for i in range(9):
            t=tau*i/9
            x,y=4+14*cos(t),14*sin(t)
            band(h,wax,176,3,3,6+i%3*4,x,y)
            jewel(h,fire,(x,y,183+i%3*4),1.5)
        stem(h,trim,(20,0,174),(21,0,156),1.3,.6)
    for s,suffix in [(-1,'l'),(1,'r')]:
        jewel(h,pitch,(18,s*6,163),4.3)
        jewel(h,fire,(21,s*6,163),2.1)
        stem(h,iron if heavy else trim,(21,s*2,166),(17,s*12,170),1.6)
        y=s*23
        upper,lower,hand=['%s_%s'%(n,suffix) for n in ('upper','lower','hand')]
        def arm(z):
            return gradient(hand,lower,76,85)(z) if z<90 else gradient(lower,upper,98,111)(z)
        # Extra rings on both sides of the pivot keep the limb cylindrical in a deep bend.
        r=3 if spirit else 7
        weave(bone if spirit else pitch,[(z,r,r,0) for z in
              (74,77,81,86,98,102,105,108,112,129,137)],arm,y)
        jewel(lower,bone if spirit else iron,(0,y,105),r+.4)
        if spirit:
            stem(lower,bone,(0,y+s*4,81),(0,y+s*4,105),1.6)
            band(upper,cloth,123,10,11,17,0,y)
        else:
            for j in range(3):
                r=(13 if heavy else 8)+j*1.5
                band(upper,iron if heavy else rust,119+j*7,r,r,12,0,y+s*4)
                band(upper,BRASS if heavy else RIM,119+j*7,r+.3,r+.3,2,0,y+s*4)
            if heavy:
                for i in (-1,0,1):
                    stem(upper,trim,(i*9,s*35,140),(i*13,s*47,155-abs(i)*5),4,.25)
        for z in (81,90,98):
            r=5 if spirit else 10 if heavy else 8
            band(lower,RIM,z,r,r,9,0,y)
            band(lower,trim,z,r+.4,r+.4,2,0,y)
        band(hand,ash,70,6,6,12,0,y)
        for i in range(4):
            band(hand,bone if spirit else iron,70+i*2.7,3,5,2.4,4,y)
        if s>0 and not spirit:
            if modular: hand = "sword"
            stem(hand,pitch,(0,y,55),(0,y,144 if heavy else 90),2.6)
            band(hand,trim,83,4,13,4,0,y)
            if heavy:
                band(hand,iron,125,13,18,28,0,y)
                for z in (125,148):
                    band(hand,BRASS,z,14,19,5,0,y)
                for j in (-1,1):
                    stem(hand,EDGE,(0,y+j*15,139),(0,y+j*26,139),8,.5)
                jewel(hand,fire,(13,y,139),4)
            else:
                weave(EDGE,[(87,2,5,0),(128,2,6,0),(148,1,4,0),(159,.3,.3,0)],hand,y)
                stem(hand,rust,(2,y,88),(2,y,141),1.2,.3)
        if s<0 and spirit:
            if modular: hand = "bow"
            for sign in (-1,1):
                stem(hand,iron,(0,y,76),(4,y,76+sign*32),3,2)
                stem(hand,trim,(4,y,76+sign*32),(-17,y,76+sign*55),2.4,.45)
                if not modular:
                    stem(lambda z:{'nock' if abs(z-76)<5 else hand:1.},bone,
                         (-17,y,76+sign*55),(-17,y,76),.35)
                jewel(hand,fire,(4,y,76+sign*32),2.8)
        y=s*10
        thigh,calf,foot=['%s_%s'%(n,suffix) for n in ('thigh','calf','foot')]
        r=4 if spirit else 9
        weave(bone if spirit else pitch,[(z,r,r,0) for z in
              (10,34,42,46,49,52,56,74,90)],gradient(calf,thigh,43,55),y)
        band(calf,iron,10,r+1,r+1,32,0,y)
        for z in [13,35,41]:
            band(calf,trim,z,r+1.5,r+1.5,2,0,y)
        jewel(calf,RIM,(r,y,47),r*.8)
        band(foot,iron,0,15,8,15,5,y)
        band(foot,trim,1,15.4,8.3,2,5,y)


if __name__ == '__main__':
    for role in ('Waxbound','Warden','Wisp'):
        if role == 'Wisp':
            BONES['nock']=('hand_l',(-17,-23,76))
        build('BH_'+role, partial(sculpt,role), partial(animate,role=role))
