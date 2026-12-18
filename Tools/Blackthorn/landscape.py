"""Walkable sculpted surfaces, authored in metres before unit-box normalization."""
from math import sin, cos


def inset(x, side):
    # Leave flat landings under both bridges. Alternate the inside bank of each bend.
    clearance = min(abs(x)-4, abs(x-27)-2)
    fade = min(1, max(0, clearance/6))
    bend = 1.68*sin(.139*x+.6) + .65*sin(.253*x-.9)
    return .08 + fade*fade*(3-2*fade)*(.24 + max(0, side*bend) + .14*sin(.63*x+side))


def banks(Shape, tint):
    s = Shape(171)
    for side in (-1, 1):
        rows = []
        for i in range(313):
            x = i*.5-78
            d = inset(x, side)
            profile = [(-.22,-1.18,"594d37"), (d+2.2,-1.18,"513b31"),
                       (d+2.2,-1.04,"6e6550"), (d+.86,-.376,"a68e6e"),
                       (d+.37,-.146,"897550"), (d,.025,"738151"),
                       (-.22,-.018,"54663c")]
            if side == 1:
                profile.reverse()
            rows.append([s.vertex((x,29+side*(5-u),z),tint(c,.9+.09*sin(x*.91+u)))
                         for u,z,c in profile])
        s.loft(rows)
    return s


def track(x):
    return .49*sin((x+18)*.16) + .21*sin((x+18)*.34)


def hillside(Shape, tint, start, end):
    s = Shape(260)
    rows = []
    for i in range(2*(end-start)+1):
        x = min(start+i*.5, -18.30)
        h = min(4, (-x-18)*.1)
        width = min(9.78, 6.08+(-x-18)*.253)
        mid = track(x)
        profile = [(-width,-.64,"574734"), (width,-.64,"574734")]
        edges = []
        for side in (1,-1):
            wave = sin(.41*x+side)+.45*cos(.72*x-2*side)
            lip = mid+side*(3.07+.19*wave)
            edge = [(side*width,-.12,"53613d")]
            for j in (5,4,3,2,1):
                t = j/6
                y = lip*(1-t)+side*width*t
                z = h*(1-t**1.45)+(.29*wave+.15*sin(x*.79+j)+.28)*sin(3.14159*t)
                edge.append((y,z,("667e45","758552","667745","667849","858553")[j-1]))
            edge.extend([(lip,h+.042,"97825a"), (lip-side*.12,h+.041,"986c49")])
            edges.append(edge)
        profile.extend(edges[0])
        for y in (2.2,1.32,1.1,.9,.32,-.32,-.9,-1.1,-1.32,-2.2):
            rut = abs(y)==1.1
            profile.append((mid+y,h+(.019 if rut else .045),"775239" if rut else "a67850"))
        profile.extend(reversed(edges[1]))
        rows.append([s.vertex((x,y,z),tint(c,.9+.08*sin(.83*x+y)+.04*cos(1.22*x-y)))
                     for y,z,c in profile])
    s.loft(rows)
    return s
