#!/usr/bin/env python3
"""Build the Jump Scare Creatures stereo bank. Requires NumPy and SciPy.
Run python3 tools/audio/scares.py assets/horror/sounds [--id 12].
Every layer is synthesized here using an independent seed per creature.
"""
import argparse
from pathlib import Path
import sys
import wave
import numpy as np
from scipy.signal import butter, iirpeak, lfilter, sosfilt, fftconvolve

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from synthesize_fauna import Clip, RATE, TAU, time, phase, arc

NAMES = ('Shroud Widow','Bell Wraith','Hollow Bride','Frost Mourner','Moth Oracle',
         'Candle Saint','The Drowned','Ash Child','Mirror Twins','Whisper Choir',
         'Jawless Porter','Rot Gardener','Sewer Diver','Spore Host','Stitch Nurse',
         'Rust Butcher','Black Marrow','Lantern Eater','Wire Grinner','Bone Miller',
         'Choir of Eyes','Antler Shade','Veil Spider','Wick Centipede','Maw Flower',
         'Clockwork Raven','The Mimic','Rift Squid','Glass Serpent','Eclipse King')
DURATION = 1.45
LUNGE = .30 * DURATION
SNAP = .65 * DURATION
VOWELS = {
    'a': ((760,1),(1240,.86),(2660,.41),(3610,.23)),
    'e': ((540,1),(1870,.94),(2510,.64),(3310,.29)),
    'i': ((340,.94),(2290,1),(3030,.65),(3810,.32)),
    'o': ((470,1),(814,.99),(2340,.36),(3140,.16)),
    'u': ((322,1),(591,.96),(2050,.26),(3270,.17)),
}


def rms(x):
    return np.sqrt(np.mean(x*x)+1.e-15)


class Stinger(Clip):
    def __init__(self, creature):
        super().__init__(creature+64, 0)
        self.y = np.zeros((len(time(DURATION)), 2))
        self.side = self.uniform(-.78,.78)

    def add(self,start,y,pan=None):
        i=round(start*RATE)
        n=min(len(y),len(self.y)-i)
        if n<=0 or i<0: raise ValueError('Bad start time')
        if pan is None:
            pan=self.uniform(-.6,.6)
        if isinstance(pan,tuple):
            pan=np.linspace(*pan,n)
        self.y[i:i+n,0] += y[:n]*np.sqrt(.5-.5*pan)
        self.y[i:i+n,1] += y[:n]*np.sqrt(.5+.5*pan)

    def voice(self,start,duration,pitches,vowels,amp=1,rough=.46,pan=0,scale=1):
        """Fold pulse train plus breath filtered by crossfading vocal tract modes."""
        t=time(duration)
        jitter=self.band(t.size,8,134)
        hz=np.interp(t,np.linspace(0,duration,len(pitches)),pitches)
        hz*=1+.05*np.sin(TAU*t*(6.7+rough*32))+(.003+.037*rough)*jitter
        q=phase(hz)
        source=np.maximum(0,np.cos(q))**5 * (1+rough*np.sin(.49*q))
        source-=np.mean(source)
        air=self.band(t.size,215,6750)
        source+=air*(.04+rough*(.12+.16*np.cos(q)) )
        w= np.linspace(0,len(vowels)-1,len(t))
        mixed=np.zeros_like(t)
        for j,vowel in enumerate(vowels):
            vowel_body=np.zeros_like(t)
            for h,a in VOWELS[vowel]:
                b,d=iirpeak(h*scale,3.3+h/470,RATE)
                mode=lfilter(b,d,source)
                vowel_body+=a*mode/(rms(mode)+.008)
            mixed+=vowel_body*np.maximum(0,1-np.abs(w-j))
        mixed=np.tanh(.81*mixed+.28*np.sin(.5*q))
        tremor=.86+.14*np.cos(TAU*t*self.uniform(8,46))
        self.add(start,mixed*tremor*arc(duration,.008,.43*duration)*amp,pan)

    def strike(self,start,hz=146,amp=1,pan=0):
        """A downward membrane impact under each body lunge."""
        t=time(.361)
        q=phase(37+(hz-37)*np.exp(-t/.042))
        pressure=np.exp(-t/.116)*(np.sin(q)+.61*np.sin(q*2.16))
        grit=np.exp(-t/.031)*self.band(len(t),131,2940)
        self.add(start,amp*(pressure+.73*grit)*arc(.361,.002,.06),pan)

    def metal(self,start,hz,amp=1,length=.54,pan=0,ratios=(1,1.475,2.36,3.63,5.41)):
        t=time(length)
        y=np.zeros_like(t)
        for j,r in enumerate(ratios):
            f=hz*r
            if f>17000: continue
            q=TAU*f*t
            y+=np.sin(q+.083*np.sin(q*.018))*np.exp(-t*(2.6+j)/length)/(1+.4*j)
        self.add(start,amp*y*arc(length,.001,.08),pan)

    def shatter(self,start,count,hz,duration=.37,amp=1):
        for k in range(count):
            t=start+(k/count)**1.71*duration
            self.metal(t,hz*self.uniform(.48,2.47),amp*self.uniform(.21,.57)*(1-.6*k/count),
                       self.uniform(.057,.22),self.uniform(-.95,.95))

    def rattle(self,start,count,hz,duration=.37,amp=1):
        for k in range(count):
            t=start+duration*(k/count)**1.54
            self.tap(t,hz*self.uniform(.55,1.74),amp*self.uniform(.39,1.22),
                     self.uniform(.013,.067),self.uniform(.38,.94))

    def bubble(self,start,count,hz,duration=.31,amp=1):
        for k in range(count):
            f=hz*self.uniform(.49,2.15)
            self.sweep(start+self.uniform(0,duration),self.uniform(.013,.087),
                       [f*.73,f,f*1.87],amp*self.uniform(.18,.52),.13,31)

    def reverse(self,hz,pan):
        t=time(.389)
        q=phase(hz*np.exp(1.81*t))
        sweep=(.32*np.sin(q)+.15*np.sin(q*1.483)+.56*self.band(len(t),hz,7*hz))
        self.add(.007,.83*sweep*arc(.389,.374,.008),(pan,0.))

    def finish(self,dryness):
        # Band-limit, then bake independent diffuse tails and early reflections.
        y=sosfilt(butter(2,(39,14500),btype='bandpass',fs=RATE,output='sos'),self.y,axis=0)
        t=time(.511)
        wet=np.zeros_like(y)
        for ch in range(2):
            ir=self.band(len(t),135,4590)*np.exp(-t/.093)*arc(.511,.024,.084)
            ir/=np.linalg.norm(ir)
            for delay,amount in ((.024,.41),(.073,.33),(.127,-.24)):
                ir[int(RATE*(delay+.005*ch))]+=amount
            wet[:,ch]=fftconvolve(y[:,1-ch],ir)[:len(y)]
        y+=wet*dryness
        y=np.tanh(y*(.22/rms(y)))
        y*=arc(DURATION,.002,.176)[:,None]
        y*=min(.182/rms(y),.92/np.max(abs(y)))
        return np.rint(y*32767).astype('<i2')


def spectral(c,i):
    a,b=LUNGE,SNAP
    if i==0:  # Close breath crosses behind a fraying soprano.
        c.brush(.012,.376,1220,7400,.58,17)
        c.voice(a,.71,[342,671,573,614,308,137],'iae',1.32,.63,(-.84,.44),1.19)
        c.voice(b,.397,[112,231,58],'ou',.94,.88,(.5,-.7),.78)
    elif i==1:
        for t,h,p in ((0,412,-.55),(a,171,0),(a+.028,179,.8),(b,245,-.4)):
            c.metal(t,h,1.06,.872,p,(1,1.52,2,2.97,4.16,5.97,7.2))
        c.voice(a,.731,[141,119,177,81],'oau',1.07,.38,(0,.81),.84)
    elif i==2:
        for h,p in ((294,-.77),(370,.76),(441,.2)):
            c.voice(.003,.368,[h,.97*h],'oe',.37,.04,p)
            c.voice(a,.715,[h,h*1.31,h*.92,h*.64],'eai',.72,.42,-p,1.18)
        c.shatter(b,21,1370,.256)
    elif i==3:
        c.shatter(0,12,2190,.338,.6)
        c.shatter(a,41,1640,.413,1.21)
        c.voice(a,.702,[552,478,611,312],'ieu',1.07,.29,(.53,-.7),1.27)
        c.metal(b,661,.71,.466,.57)
    elif i==4:
        for k in range(12):
            t=.012+.021*k+.005*k*k
            c.brush(t,.095,379,3210,.74,29,.87)
        c.voice(a,.591,[227,336,227,336,227,336,169],'oeae',1.26,.71,(-.62,.7))
        c.rattle(b,29,1220,.236)
    elif i==5:
        c.voice(.012,.355,[118,131,137],'uo',.69,.16,.48)
        c.voice(a,.778,[188,309,302,422,210],'aoi',1.46,.32,(-.45,.55))
        c.brush(a,.673,460,6970,.66,147)
        c.rattle(b,36,2050,.33,.89)
    elif i==6:
        c.bubble(.003,41,267,.343)
        c.voice(a,.744,[113,187,123,230,65],'uoaou',1.46,.94,0,.67)
        c.bubble(a,67,338,.597,1.67)
        c.brush(b,.295,136,1100,.89,18)
    elif i==7:
        for t,h,p in ((.01,418,-.8),(.12,538,.8),(.232,654,-.8),(a,881,0),(b,717,.53)):
            c.voice(t,.136 if t<a else .383,[h*.63,h,h*.54],'ia',1.08,.36,p,1.34)
        c.brush(a,.72,1230,6210,.41,193)
        c.rattle(b,24,1330,.25)
    elif i==8:
        for p in (-1,1):
            c.voice(.011+.03*p+.03,.279,[241,311,226],'ea',.42,.26,.93*p)
            c.voice(a+.014*p,.656,[398,433+p*93,514+p*147,167],'ieo',1.19,.53,
                    (.92*p,-.92*p),1.05+p*.12)
            c.shatter(b+.023*p,13,1030+p*337,.286)
    elif i==9:
        for k in range(11):
            h=82*2**(k/4)
            pan=(-1)**k*.87
            c.brush(.021*k,.186,1100,6940,.25,27)
            c.voice(a+.01*k,.637,[h,h*.78,h*1.15,h*.57],'uae',.54,.91,(pan,-pan))
            c.voice(b+.01*k,.316,[h*1.94,h*.91],'io',.28,.63,-pan)


def undead(c,i):
    a,b=LUNGE,SNAP
    if i==10:
        c.rattle(.016,11,483,.277)
        c.voice(a,.681,[82,169,109,53,131,87],'aoau',1.38,.91,(-.32,.26),.79)
        c.bubble(a,17,134,.47,1.2)
        c.tap(b,211,2.2,.201,.79)
    elif i==11:
        c.brush(.015,.367,591,4310,.56,136,.82)
        c.voice(a,.61,[95,128,217,67],'oea',1.24,.76,.24,.83)
        c.rattle(a,36,690,.323,1.45)
        c.metal(b,277,1.13,.407,-.49)
    elif i==12:
        c.bubble(.011,28,612,.306)
        c.metal(a,96,1.39,.832,.24)
        c.voice(a,.672,[71,77,99,128,64],'uoau',1.65,.87,-.15,.56)
        c.bubble(b,28,199,.293,1.51)
    elif i==13:
        for t,h in ((.005,126),(.148,176),(a,276),(a+.21,196),(b,317)):
            c.voice(t,.242,[h,h*.61,h*.55],'eo',1.01,.94,c.uniform(-.7,.7))
            c.brush(t+.042,.175,710,6010,.76,36)
            c.bubble(t,13,h*2.7,.162,.86)
    elif i==14:
        for j in range(6): c.pluck(.058*j,617+198*j,.121,.43)
        c.voice(a,.761,[317,431,357,740,523,202],'eia',1.3,.73,(.67,-.41),1.13)
        for t in (a,a+.076,b,b+.083):
            c.tap(t,871,1.67,.099,.81); c.metal(t+.012,1620,.86,.138,.6)
    elif i==15:
        c.metal(.011,117,.69,.374,-.8)
        c.brush(.018,.357,439,3840,.57,99,.78)
        c.voice(a,.713,[123,85,109,78,52],'aoa',1.38,.76,-.23,.69)
        for t,h in ((a,175),(b,116)):
            c.metal(t,h,1.5,.49,.33,(1,2.79,4.16,5.34,7.8))
            c.shatter(t,15,870,.24,.86)
    elif i==16:
        for start in (0,.164,a,b):
            c.rattle(start,17,332,.15,1.34)
            c.pluck(start,148,.178,.72)
        c.voice(a,.654,[62,98,124,223,59],'uoeu',1.45,.64,(.57,-.41),.64)
    elif i==17:
        c.metal(.012,379,.69,.321,.8)
        c.shatter(a,31,930,.351,1.52)
        c.voice(a,.656,[197,145,90,136,75],'oauo',1.42,.92,0,.74)
        c.bubble(b,24,137,.27,1.6)
        c.rattle(b,8,549,.176)
    elif i==18:
        for j in range(9):
            c.pluck(.029*j,388*1.21**j,.173,.57,57)
        c.voice(a,.66,[262,407,221,341,192,276,103],'ieai',1.29,.87,(.86,-.7),1.12)
        for t in (a,b):
            for j in range(6):
                c.pluck(t+.019*j,211*1.55**j,.31,1.12,53)
    elif i==19:
        c.rattle(.012,25,331,.348,.89)
        c.voice(a,.792,[67,129,94,110,59],'uoa',1.45,.97,0,.7)
        for t in (a,a+.041,a+.104,a+.181,a+.31,b):
            c.tap(t,278,1.51,.13,.71)
            c.rattle(t,8,872,.14,.86)


def uncanny(c,i):
    a,b=LUNGE,SNAP
    if i==20:
        for k in range(9):
            f=202*1.147**k
            c.pluck(.036*k,2*f,.149,.42,21)
            c.voice(a+.014*k,.64,[f,f*1.37,f*.71],'iou',.57,.31,(-.78+.19*k,.72-.18*k))
        c.bubble(b,54,537,.285,1.27)
    elif i==21:
        for t in (.004,a,b):
            c.tap(t,168,1.92,.246,.97)
            c.tap(t+.012,414,1.48,.174,.91)
            c.rattle(t+.022,7,751,.119)
        c.voice(a,.879,[98,174,220,233,117,62],'uaeo',1.76,.55,(.33,-.32),.59)
    elif i==22:
        for k in range(14):
            c.pluck(k*.021,212+61*k,.19,.53)
        c.brush(a,.731,2130,7840,.88,122,.89)
        for t in (a,b):
            c.rattle(t,27,1564,.294,1.13)
            c.voice(t,.291,[661,237,104],'io',.95,.91,.07)
    elif i==23:
        for j in range(74):
            t=.004+1.14*(j/74)**.73
            c.tap(t,795+525*np.sin(j*.59),1.12,.059,.83)
            c.brush(t+.009,.038,1140,5170,.26,128)
        c.sweep(a,.48,[1051,1390,543,322,117],1.04,.82,72,1890)
        c.metal(b,281,.8,.362,.61)
    elif i==24:
        c.bubble(.002,24,515,.273)
        for j in range(5):
            c.brush(a+.046*j,.203,421,6290,.57,47)
            c.voice(a+.026*j,.55,[145+33*j,380-j*27,132],'aoe',.79,.84,.4*j-.8)
        c.bubble(b,26,213,.254,1.8)
        c.tap(b,214,2.19,.117)
    elif i==25:
        for j in range(9):
            c.tap(.042*j,790+540*(j%2),1.13,.062,.87)
            c.metal(.042*j,2310-173*j,.47,.134,.63*(-1)**j)
        for t,h in ((a,635),(b,465)):
            c.voice(t,.365,[.41*h,h,.8*h,.36*h],'aeo',1.23,.73,.16,1.24)
            c.metal(t,366,1.15,.392,-.62)
            c.rattle(t,14,978,.18)
    elif i==26:
        for t,f in ((.004,442),(.099,660),(.203,491)):
            c.metal(t,f,.73,.166,-.41,(1,2,3))
        c.voice(a,.59,[441,661,491,313,157,61],'ieaou',1.29,.93,(.83,-.81))
        c.voice(b,.374,[661,131,58],'iu',1.09,.84,.31,.63)
        c.rattle(b,13,496,.194)
    elif i==27:
        c.bubble(.003,30,197,.286)
        for k in range(7):
            t=a+.041*k
            c.sweep(t,.441,[85+k*19,197,274+k*55,111],.74,.72,31,710)
            c.bubble(t,12,240,.29,.91)
        c.voice(b,.41,[77,149,63],'ou',1.32,.86,.21,.52)
    elif i==28:
        c.brush(.014,.338,2260,8710,.62,71,.84)
        for j in range(13):
            c.metal(.06*j,924+198*j,.4,.179,.74*np.sin(.79*j))
        c.shatter(a,43,1550,.438,1.41)
        c.brush(a,.772,1730,5750,1.27,41,.51)
        c.sweep(b,.268,[4110,1710,671,97],.84,.35,33)
    elif i==29:
        for j,f in enumerate((54,79,111,161,224)):
            c.voice(.006,.361,[f*.81,f],'uo',.36,.26,.4*j-.8,.8)
            c.voice(a,.951,[f,f*1.48,f*1.26,f*.72],'uaoe',.84,.59,.8-.4*j,.73+.08*j)
        c.metal(a,102,1.04,.971)
        c.metal(b,201,.89,.466,-.34)
        c.shatter(b,16,724,.239,.71)


def render(creature):
    c=Stinger(creature)
    # Shared timing matches the two animation contacts. Distinct source layers
    # below are independent of the visual shader and cannot affect gameplay.
    c.reverse(c.uniform(87,432),c.side)
    c.strike(.008,c.uniform(105,238),.53,c.side)
    c.strike(LUNGE,c.uniform(117,317),1.51)
    c.strike(SNAP,c.uniform(94,227),1.12,-c.side*.57)
    (spectral,undead,uncanny)[creature//10](c,creature)
    return c.finish((.46,.21,.32)[creature//10])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    parser.add_argument('--id',type=int,choices=range(len(NAMES)))
    args=parser.parse_args()
    args.output.mkdir(exist_ok=True,parents=True)
    for i,name in enumerate(NAMES):
        if args.id is not None and args.id!=i: continue
        x=render(i)
        with wave.open(str(args.output/f'{i:02d}.wav'),'wb') as f:
            f.setparams((2,2,RATE,len(x),'NONE','not compressed'))
            f.writeframes(x.tobytes())
        y=x.astype(float)/32768.
        print(f'{i:02d} {name:19s} RMS {20*np.log10(rms(y)):.1f} dBFS  peak {np.max(abs(y)):.3f}')


if __name__=='__main__':
    main()
