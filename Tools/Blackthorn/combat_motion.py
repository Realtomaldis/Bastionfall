"""Shared 30 Hz choreography. Host contact, reply and release are at 9.6, 21.3 and 5.4 frames."""
from math import sin, pi

ATTACK = ('Cut', 'Reverse', 'Rebound', 'ReboundBack')
DEFEND = ('Guard', 'Parry', 'Counter')
COMBAT = ATTACK + DEFEND + ('Loose', 'Stagger')


def ease(t):
    t = min(1., max(0., t))
    return t*t*(3-2*t)


def sample(keys, frame):
    """Shape-preserving cubic. Carry velocity through intermediate keys without overshoot."""
    i = next(i for i in range(len(keys)-1) if frame <= keys[i+1][0])
    a, left = keys[i]
    b, right = keys[i+1]
    t = (frame-a)/(b-a)

    def slope(j, c):
        if j == 0 or j == len(keys)-1:
            return 0.
        u, prev = keys[j-1]
        v, here = keys[j]
        w, after = keys[j+1]
        p = (here[c]-prev[c])/(v-u)
        q = (after[c]-here[c])/(w-v)
        return 2*p*q/(p+q) if p*q > 0 else 0.

    return tuple(x+(y-x)*ease(t)+(b-a)*t*(1-t)*((1-t)*slope(i,c)-t*slope(i+1,c))
                 for c,(x,y) in enumerate(zip(left,right)))


def exchange(role, rest):
    # Wrist relative to chest (cm), grip pitch, torso yaw, lean, offhand lift.
    heavy = role == 'Warden'
    ranged = role in ('Archer','Wisp')
    feral = role == 'Waxbound'
    coil = (7,41,41,108,32,-6,.48) if heavy else (15,45,24,71,36,-4,.52)
    reverse = (32,-8,23,51,-34,-3,.52)
    strike = (56,6,3,-4,-18,13,.39) if heavy else (61,5,10,6,-16,9,.39)
    sweep = (57,9,9,8,3,9,.34)
    finish = (38,-19,-18,-31,-41,9,.53) if heavy else (34,-21,-7,-17,-35,6,.46)
    back = (38,47,-11,-22,34,4,.34)
    if ranged:
        coil, strike, finish = (20,32,8,14,21,-3,.18),(58,9,15,1,-14,9,.18),(43,-4,10,-5,-24,5,.28)
        reverse, sweep = (28,4,19,24,-19,-4,.18),(56,12,12,8,-8,8,.18)
    elif feral:
        coil, strike = (11,48,18,48,43,-3,.3),(62,6,9,2,-19,12,.22)
    recover = (28,31,1,18,4,0,.32)
    brace = (34,24,23,56,-14,2,1)
    recoil = (19,38,11,44,23,-7 if heavy else -12,.38)
    end = 31 if heavy else 27 if feral else 25
    wind = 6 if heavy else 5
    cut = [(0,rest),(wind,coil),(10,strike)]
    rev = [(0,rest),(wind,reverse),(10,sweep)]
    parry = [(0,rest),(5,reverse),(9,(45,3,3,37,-20,3,.59)),(11,(42,13,9,43,-13,0,.72)),(14,coil)]
    return {
        'Cut':cut+[(16 if heavy else 14,finish),(end-6,(24,12,-8,1,-12,1,.36)),(end,rest)],
        'Reverse':rev+[(15,back),(end-6,recover),(end,rest)],
        'Rebound':cut+[(14,(29,42,29,76,20,-9,.78)),(19,recover),(27,rest)],
        'ReboundBack':rev+[(14,(30,1,28,61,-31,-7,.72)),(19,brace),(27,rest)],
        'Guard':[(0,rest),(7,brace),(9,brace),(12,(25,21,15,71,-21,-6,.84)),
                 (16,brace),(24,rest)],
        'Parry':parry+[(19,recover),(25,rest)],
        'Counter':parry+[(17,reverse),(21,sweep),(25,back),(30,recover),(35,rest)],
        'Stagger':[(0,rest),(4,recoil),(8,recover),(11 if heavy else 14,rest)],
        'Loose':[(0,rest),(3,(32,1,25,0,-19,2,.88)),(5,(7,9,28,0,-27,1,1)),
                 (7,(-6,19,28,0,-30,2,1)),(11,(1,32,19,9,-23,3,.89)),
                 (18,(24,28,-5,3,-8,1,.32)),(26,rest)]
    }


def footing(role, action, frame, last):
    """Lead foot advance/lift, forward weight transfer, lateral shift and knee compression."""
    if action not in COMBAT:
        return (0.,)*5
    if action == 'Stagger':
        rock = ease(frame/4)*ease((last-frame)/(last-4))
        return 0.,0.,-4*rock,2*rock,4*rock
    defending = action in DEFEND
    draw = action == 'Loose'
    reach = 7 if draw else 10 if defending else 14 if role == 'Warden' else 19
    travel = ease((frame-1)/6)*ease((last-frame-1)/7)
    pressure = ease(frame/6)*ease((last-frame)/9)
    drive = ease((frame-4)/6)*ease((16-frame)/6)
    if action == 'Counter':
        drive += ease((frame-15)/6)*ease((28-frame)/7)
    if defending or draw:
        drive *= .48
    lift = 5*sin(pi*travel)
    return reach*travel,lift,8*drive-2*pressure,3*pressure-6*drive,5*pressure+2*drive
