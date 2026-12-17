"""Rebuild the original mono contact and movement cues. No recorded samples."""
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import struct
import wave

RATE = 32000
OUT = Path(__file__).resolve().parents[2] / 'Audio'


def render(name, length, modes, noise, whoosh=0, magic=0):
    rng = Random(name)
    signal = []
    slow = fast = 0.
    for i in range(int(length*RATE)):
        t = i/RATE
        n = rng.uniform(-1, 1)
        slow += .045*(n-slow)
        fast += .45*(n-fast)
        value = (fast-slow)*noise*exp(-48*t)
        for hz, weight, decay in modes:
            value += weight*sin(2*pi*hz*t)*exp(-t/decay)
        if whoosh:
            envelope = exp(-((t-whoosh)/(.45*whoosh))**2)
            value += envelope*(2.6*slow+.34*fast+.072*sin(2*pi*(510*t-850*t*t)))
        if magic:
            phase = 2*pi*(540*t + magic*530*t*t)
            value += (.24*sin(phase)+.11*sin(phase*1.506)+.07*sin(phase*2.01)+slow)*exp(-6*t)
        signal.append(tanh(value*min(1,t*1450,(length-t)*50)))
    # Two short early reflections, quieter than the attack.
    mix = [x+sum(signal[i-d]*amp for d,amp in ((613,.16),(1398,.09)) if i>=d)
           for i,x in enumerate(signal)]
    gain = 24576/max(map(abs,mix))
    with wave.open(str(OUT/(name+'.wav')), 'wb') as f:
        f.setparams((1,2,RATE,0,'NONE','not compressed'))
        f.writeframes(b''.join(struct.pack('<h',round(gain*x)) for x in mix))


if __name__ == '__main__':
    render("Alarm", 3.8, [(196,.32,1.3),(392,.49,1.1),(471,.22,.82),(588,.23,.91),(791,.28,.71),(1063,.18,.41),(1341,.16,.33)],.18)
    render('Sweep', .32, [], .06, whoosh=.145)
    render('Lunge', .44, [(94,.09,.15)], .12, whoosh=.215)
    render('Buckler', .41, [(166,.57,.05),(383,.28,.09),(1063,.13,.11)], .94)
    render('Ring', .73, [(650,.25,.11),(1349,.21,.21),(1382,.18,.16),(3274,.09,.13)], .81)
    render('Rivet', .38, [(280,.34,.045),(1745,.19,.082),(2543,.11,.094)], .86)
    render('Crush', .55, [(72,.56,.088),(127,.43,.044),(693,.22,.077)], 1.2)
    render('Fletch', .29, [(197,.41,.052),(405,.2,.035),(849,.13,.034)], .77)
    render('Kindle', .42, [], .12, magic=1)
    render('Cinder', .53, [(119,.48,.081)], .77, magic=-1)
