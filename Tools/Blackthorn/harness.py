"""Original Blackthorn equipment. +X faces forward, alpha stores non-metal fraction."""
from math import cos, sin, tau
from wild_meshes import Shape, tint

STEEL, EDGE, RIM, BRASS = '728194', 'b4bec5', '333442', 'b58a49'
HIDE, WINE, PINE, WAX, SOOT = '64402f', '862e32', '345348', 'd6b985', '17131a'


class Kit(Shape):
    def __init__(self):
        super().__init__(921)

    def shell(self, colour, sections, sides=32, folds=0):
        rows = []
        metal = colour in (STEEL, EDGE, RIM, BRASS)
        for z, rx, ry, x, y in sections:
            row = []
            for i in range(sides):
                a = tau*i/sides
                ripple = folds*(sin(9*a+.08*z)+.4*sin(15*a))
                wear = self.rng.uniform(.89, 1.08) * (1+.16*ripple)
                p = x+(rx+ripple)*cos(a), y+(ry+ripple)*sin(a), z
                row.append(self.vertex(p, (*tint(colour, wear), .13 if metal else 1)))
            rows.append(row)
        self.loft(rows)

    def ring(self, colour, z, rx, ry, h, x=0):
        self.shell(colour, [(z,rx*.95,ry*.95,x,0),(z+h*.19,rx,ry,x,0),
                            (z+h*.81,rx,ry,x,0),(z+h,rx*.96,ry*.96,x,0)])

    def stud(self, x, y, z, r=.52, colour=BRASS):
        self.shell(colour, [(z+r*h,r*w,r*w,x,y) for h,w in
                            [(-.96,.27),(-.44,.9),(.44,.9),(.96,.27)]], 8)

    def pins(self, z, x, y, count=12):
        for i in range(count):
            a = tau*(i+.5)/count
            self.stud(x*cos(a),y*sin(a),z)


def helm(high):
    k = Kit()
    k.shell(STEEL, [(-15,6,7,3,0),(-13,10,10,2,0),(-4,13,12,1,0),
                    (1,13,12,1,0),(1.6,12,11,1,0)])
    k.ring(SOOT,1,12,11.8,4,1)
    k.shell(STEEL, [(4,14,13,0,0),(8,13.7,12.8,0,0),(12,12,11,-.5,0),
                    (15,8,8,-1,0),(16.5,3,3,-1,0)])
    k.ring(EDGE,3.8,15 if high else 17,14 if high else 16,1.1)
    k.ring(BRASS if high else RIM,5,14,13,2.4)
    k.pins(6.2,14,13,16)
    k.ring(RIM,-14,8.7,9.2,1.5,3)
    k.shell(EDGE,[(-7,1,1,14,0),(0,1.4,1.3,14,0),(5,1,2,14,0)], 6)
    for side in (-1,1):
        k.stud(0,side*12,1,2,RIM)
        k.stud(0,side*13.6,1,.94)
        for j in range(5):
            a = .23+j*.165
            k.shell(SOOT, [(z,.47,.38,1+r*cos(a),side*(r-1)*sin(a))
                           for z,r in [(-9,11.91),(-4,13),(-1,13)]], 6)
    if high:
        k.shell(WINE,[(14,5,1,-1,0),(19,7,1.5,-3,0),(23,5,1,-7,0),(24,2,.6,-10,0)],16)
        k.ring(BRASS,15,5,3,2,-1)
    return k.unit_box()


def visage(kind):
    k = Kit()
    hood, wisp, heavy = kind == 0, kind == 2, kind == 3
    cloth = (PINE,'563932','254342',RIM)[kind]
    k.shell(cloth,[(-16,15,15,-3,0),(-10,13,13,-3,0),(2,14,14,-2,0),
                   (10,15,14,-1,0),(15,12,11,-2,0),(19,5,5,-6,0),(20,2,2,-8,0)], folds=.38)
    skin = 'a77150' if hood else WAX
    k.shell(skin,[(-14,3,4,10,0),(-10,6,8,9,0),(-2,7,11,9,0),
                  (7,6,10,8,0),(10,4,7,7,0)],20)
    for s in (-1,1):
        k.shell(SOOT,[(-2,1,2,15,s*5),(1,2,4,14,s*5),(3,1,3,14,s*6)],12)
        k.stud(15.7,s*5,.6,.85,'84ebce' if wisp else SOOT if hood else 'ff993d')
        k.stem((16,1*s,2),(13,10*s,5),1,1.8,cloth,10)
        if not hood:
            k.shell(WAX,[(-13,1,1,14,s*6),(-10,2,2,15,s*7),
                         (-3 if heavy else -6,.22,.22,17,s*8)],10)
            if wisp or heavy:
                h = 34 if wisp else 17 if s > 0 else 11
                k.shell('937356',[(5,5,4,0,s*11),(9,4,3,-2,s*17),
                                   (h,1,.7,-6,s*(19 if wisp else 22))],12)
        else:
            k.shell(PINE,[(-15,5,3,8,s*11),(0,4,2,10,s*11),(9,5,3,11,s*10),
                          (12,4,6,11,s*5),(13,3,5,11,s*4)],16)
    k.shell(skin,[(-6,1,2,17,0),(-4,2,2,17,0),(5,1,1,14,0)],8)
    if hood:
        k.shell(PINE,[(-17,10,13,6,0),(-11,11,11,7,0),(-5,9,11,9,0)],folds=.48)
    else:
        for i in range(-2,3):
            k.stem((15,i*1.5,-7),(14,i*1.2,-11),.55,.27,SOOT,7)
        k.stem((14,7,6),(16,4,-5),.38,.15,'713932',6)
        k.ring(BRASS,14,9,9,2,-2)
        k.shell('83edc3' if wisp else 'ffb53e',[(19,2,2,-6,0),(22,3,3,-6,0),(29,.2,.2,-3,0)],12)
    return k.unit_box()


def coat(colour, plate=False):
    k = Kit()
    k.shell(colour,[(-33,22,27,0,0),(-30,23,28,0,0),(-12,17,22,0,0),
                    (4,19,25,0,0),(17,20,27,0,0),(27,14,19,0,0),(30,11,15,0,0)],folds=.84)
    for i in range(3 if plate else 1):
        z = -10+i*5
        k.ring(STEEL if plate else HIDE,z,21,25,6)
        k.ring(EDGE if plate else RIM,z,21.2,25.2,1)
    if plate:
        k.shell(STEEL,[(2,20,25,0,0),(12,22,27,1,0),(18,21,27,1,0),(26,15,21,0,0)])
        k.stem((21,0,3),(23,0,15),.4,1,EDGE,8)
    else:
        for i in range(6):
            k.stud(20,i*.6,4+i*3,.7)
    k.ring(RIM,24,17,22,4)
    k.ring(BRASS,27,17,22,1)
    return k.unit_box()


def sleeve(plate, shoulder=False):
    k = Kit()
    for i in range(3):
        r = (11-i*.8) if shoulder else (8-i*.86)
        z = 7*i
        k.shell(STEEL if plate else HIDE,[(z,r,r,0,0),(z+1,r+.3,r+.3,0,0),
                (z+7,r-.6,r-.6,0,0),(z+10,r*.28 if shoulder and i==2 else r-1,
                 r*.28 if shoulder and i==2 else r-1,0,0)],24)
        k.ring(EDGE if plate else RIM,z,r+.42,r+.42,1)
        k.pins(z+2,r,r,8)
    return k.unit_box()


def blade(high):
    k = Kit()
    k.shell(EDGE if high else STEEL,[(0,.92,2.5,0,0),(5,1,3,0,0),(62,.67,2,0,0),(76,.04,.04,0,0)],4)
    for s in (-1,1):
        k.shell(BRASS if high else RIM,[(0,.12,.36,s*.93,0),(5,.12,.34,s,0),
                                      (56,.08,.08,s*.71,0)],6)
    return k.unit_box()


def harness():
    return dict(KitHelm=helm(False), KitCrest=helm(True), KitHood=visage(0),
                KitMask=visage(1), KitWisp=visage(2), KitWarden=visage(3),
                KitCoat=coat(WINE), KitCuirass=coat(WINE,True), KitJack=coat(PINE),
                KitRags=coat('564035'), KitMail=coat('403635',True),
                KitSpaulder=sleeve(True,True), KitWrap=sleeve(False), KitVambrace=sleeve(True),
                KitBlade=blade(False), KitInlay=blade(True), KitShield=shield(), KitMantle=sleeve(False,True))


def shield():
    k = Kit()
    k.ring(HIDE,-3,18,18,4)
    k.ring(RIM,-2,19,19,4)
    k.ring(WINE,1,17,17,1.5)
    k.ring(BRASS,2,9,9,1)
    k.pins(2.5,15,15,16)
    k.pins(-3,15,15,16)
    k.shell(STEEL,[(2,7,7,0,0),(4,6,6,0,0),(6,4,4,0,0),(7,2,2,0,0)])
    return k.unit_box()
