"""Original procedural sound effects for From the Ashes. Standard Python only."""
import math as m, random, wave, array
from pathlib import Path
rng = random.Random(187)
rate = 24000
def render(name, seconds, voices):
    mix = [0.] * int(rate*seconds)
    for start, length, freq, gain in voices:
        phase = low = high = 0.
        for i in range(int(rate*length)):
            u = i/(rate*length)
            t = i/rate
            a = m.sin(m.pi*u)
            noise = rng.uniform(-1,1)
            low += .05*(noise-low)
            high += .36*(noise-high)
            if freq == 0:
                x = (high-low)*(.8+.18*m.sin(28*t)+.09*m.sin(61*t)) + .045*m.sin(510*t+2*m.sin(12*t))
            elif name == 'Rook':
                phase += m.tau*freq*(.79+.25*a-.17*u+.05*m.sin(130*t)+.09*noise)/rate
                x = (.48*m.sin(phase)+.29*m.sin(2*phase)+.21*m.sin(3*phase)+high*.4)*(.72+.28*m.sin(243*t))
            else:
                phase += m.tau*freq*(.9+.21*a-.19*u+.022*m.sin(35*t)+.03*noise)/rate
                x = .65*m.sin(phase)+.24*m.sin(phase*2)+.11*low
            mix[int(start*rate)+i] += x*gain*a**.72
    if name != 'Winded':
        for delay in (.109,.173,.241):
            offset = int(delay*rate)
            for i in range(offset,len(mix)):
                mix[i] += .34*mix[i-offset]
    with wave.open(str(Path(__file__).resolve().parents[2]/'Audio'/(name+'.wav')), 'wb') as f:
        f.setparams((1,2,rate,0,'NONE','NONE'))
        f.writeframes(array.array('h',(int(v*27000/maxval) for maxval in [max(map(abs,mix))] for v in mix)).tobytes())
render('Winded',2.2,[(0,.69,0,.8),(.82,1.21,0,1)])
render('Rook',2.6,[(0,.52,430,1),(.88,.44,392,.72)])
render('FarCries',14,[(0,2.9,505,1),(.3,1.7,344,.52),(2,2.6,591,.53),(4.4,2,468,.36),(7,2.8,525,.16),(9.4,2.2,351,.08)])
