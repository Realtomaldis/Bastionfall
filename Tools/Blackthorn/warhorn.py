"""Original distant brass calls for the start of Blackthorn waves."""
from math import sin,exp,tau,tanh
from random import Random
from pathlib import Path
from array import array
import wave

rate=32000
def render(name,notes,peak):
    rng=Random(174)
    buf=[0.]*int(rate*6.2)
    for offset,freq,length,level in notes:
        phase=rng.random()
        wind=0.
        for i in range(int(rate*length)):
            t=i/rate
            wind=.94*wind+.06*rng.uniform(-1,1)
            phase+=tau*freq/rate*(1-.065*exp(-15*t)+.004*sin(t*27)+.003*wind-.023*exp(-7*(length-t)))
            breath=min(1,t/.2,(length-t)/.48)**.8*(.95+.04*sin(t*7))
            body=sin(phase)+.64*sin(2*phase+.17)+.47*sin(3*phase)+.29*sin(4*phase+.3)+.17*sin(5*phase)+.09*sin(7*phase)
            buf[int(rate*offset)+i]+=level*breath*tanh(.82*body+.16*wind)
    # Diffuse early hillside reflections into a low-passed tail.
    mix=[.55*x for x in buf]
    for n in range(52):
        delay=.09+rng.random()**1.55*2.95
        shift=int(rate*delay)
        gain=rng.choice([-1,1])*.16*exp(-delay*1.18)
        for i in range(rate*3): mix[i+shift]+=buf[i]*gain
    scale=peak*32767/max(map(abs,mix))
    with wave.open(str(Path(__file__).resolve().parents[2]/'Audio'/(name+'.wav')),'wb') as f:
        f.setparams((1,2,rate,0,'NONE','NONE'))
        f.writeframes(array('h',(int(x*scale) for x in mix)).tobytes())

render('WarHorn',[(0,110,2.18,1),(.06,110.63,2.25,.34),(.2,55,1.97,.22)],.78)
render('WarHornFifth',[(0,82.41,.84,1),(.08,123.47,.8,.64),(.75,82.41,2.21,1),(.81,123.47,2.14,.8),(.91,164.5,2,.48),(.88,83,2.08,.45)],.96)

