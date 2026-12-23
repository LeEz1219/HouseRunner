#!/usr/bin/env python3
"""HouseRunner • synthesize the complete small-animal sound bank from scratch.

Python 3.10+, NumPy and SciPy. Run with the WAV directory as the first argument.
Each clip uses an independent seed, so editing one will not reroll the others.
"""
import argparse
from pathlib import Path
import wave
import numpy as np
from scipy.signal import butter, sosfilt, lfilter, iirpeak

RATE = 48000
TAU = 2*np.pi
EVENTS = ('motion','alert','attack','hurt')
NAMES = ('Carpenter ant','German cockroach','Silverfish','Earwig',
         'House centipede','Pill bug','Carpet beetle','House cricket',
         'Jumping spider','Cellar spider','Cobweb spider','Housefly',
         'Mosquito','Yellowjacket','Clothes moth','Fruit fly',
         'House mouse','Brown rat','House gecko','Common house shrew',
         'Fire ant','Bed bug','Cat flea','Termite soldier','Stink bug','Scorpion',
         'Wolf spider','Black widow','Green mantis','Millipede','House slug',
         'Garden snail','Ladybird','Lacewing','Honey bee','Drain fly','Pantry moth',
         'Paper wasp','Field mouse','Dwarf hamster')


def time(length):
    return np.arange(max(2, round(length*RATE)))/RATE


def arc(length, attack=.02, release=.08):
    """Half-cosine fade on each edge, lengths in seconds."""
    t = time(length)
    return np.sin((np.pi/2)*np.minimum(1,t/max(attack,1/RATE)))**2 * \
           np.sin((np.pi/2)*np.minimum(1,(t[-1]-t)/max(release,1/RATE)))**2


def phase(hz):
    return TAU*np.cumsum(hz)/RATE


class Clip:
    def __init__(self, species, event):
        self.rng = np.random.default_rng(9112703 + 137*species + event)
        self.uniform = self.rng.uniform
        self.y = np.zeros(RATE*2)
        self.end = 0

    def add(self, start, y):
        a = max(0, round(start*RATE))
        b = a+len(y)
        if b>=len(self.y):
            raise ValueError('clip too long')
        self.y[a:b] += y
        self.end = max(self.end, b)

    def band(self, count, lo, hi):
        x = self.rng.normal(size=count+512)
        filt = butter(2, (lo,min(hi,19000)), btype='bandpass', fs=RATE, output='sos')
        y = sosfilt(filt, x)[512:]
        return y / (1.e-9 + np.sqrt(np.mean(y*y)))

    def tap(self, start, pitch, amp=1, diameter=.021, shell=.55):
        """Damped modes with independent damping, impact noise, slight pitch slump."""
        t = time(diameter)
        f = pitch*self.uniform(.94,1.065)
        x = np.exp(-t*6/diameter)
        y = np.zeros(len(t))
        for n,(mult,weight) in enumerate(((1,.96),(1.67,.59),(2.69,.3),(3.18,.18))):
            if f*mult>16600: continue
            p = f*mult*TAU*(t + .0013*(1-np.exp(-t/.0035)))
            y += weight*np.sin(p)*x**(1+.32*n)
        noise = self.band(len(t),max(105,f*.34),f*3.9)
        self.add(start, amp*(shell*y+(1-shell)*noise*x**1.1)*arc(diameter,.00045,.0018))

    def brush(self, start, length, lo, hi, amp=.3, speed=37, grain=.45):
        t = time(length)
        noise = self.band(len(t),lo,hi)
        jitter = np.interp(t,np.linspace(0,length,max(3,round(length*speed*2))),
                           self.uniform(.37,1.1,max(3,round(length*speed*2))))
        scrapes = (.5+.5*np.sin(TAU*(speed*t+.12*np.sin(96*t))))**2
        self.add(start, noise*amp*jitter*(1-grain+grain*scrapes)*arc(length,length*.29,length*.63))

    def pluck(self, start, hz, length, amp, vibrato=9):
        """Web strands. Excite very narrow, inharmonic resonances with a short impulse."""
        t = time(length)
        exciter = self.rng.normal(size=len(t))*np.exp(-t/.0024)
        y = np.zeros(len(t))
        for mul,weight in ((1,1),(2.03,.44),(3.15,.25),(5.11,.24)):
            f = hz*mul
            b,a = iirpeak(f,max(8,np.pi*f*length/7),RATE)
            mode = lfilter(b,a,exciter)
            y += weight*mode/max(.00001,max(abs(mode)))
        self.add(start, amp*y*(.78+.22*np.cos(TAU*vibrato*t))*arc(length,.0005,.012))

    def sweep(self, start, length, points, amp, grit=.15, flutter=24., formant=2700):
        """Aspirated animal call. Frequency path, jitter, harmonic fold and breath."""
        t = time(length)
        f = np.interp(t, np.linspace(0,length,len(points)), points)
        micro = self.band(len(t),40,240)
        q = phase(f*(1 + .023*np.sin(TAU*flutter*t)+(.002+.012*grit)*micro))
        y = np.sin(q)+.37*np.sin(2*q+.21)+.13*np.sin(3*q+.6)
        if np.max(f)<3100:
            y += .097*np.sin(4*q+.7)+.097*np.sin(q*.5)
        y = np.tanh((1+grit)*y)
        breath = self.band(len(t),formant*.56,formant*1.85)
        y += grit*(.36*breath+.58*np.sin(q)*breath)
        y *= .83+.17*np.sin(TAU*flutter*t*.7)
        self.add(start, amp*y*arc(length,min(.013,length*.28),length*.42))

    def finish(self):
        samples = self.y[:self.end].copy()
        # Shave inaudible tails and subsonics, then use a gentle peak compressor.
        samples = sosfilt(butter(2,65,'highpass',fs=RATE,output='sos'),samples)
        samples /= np.max(abs(samples))
        i = np.flatnonzero(abs(samples)>.0009)
        samples = samples[max(0,i[0]-120):min(len(samples),i[-1]+480)]
        rms = np.sqrt(np.mean(samples*samples))
        samples = np.tanh(samples*np.clip(.148/rms,.48,6))
        samples *= .91/max(.94,np.max(abs(samples)))
        samples *= arc(len(samples)/RATE,.001,.005)
        return np.rint(samples*32767).astype('<i2')


def walkers(c, species, e):
    u, tap, brush = c.uniform, c.tap, c.brush
    if species==0:  # Carpenter ant. Three tarsi make contact in a tripod gait.
        groups = ((.012,.112,.191,.273),(.01,.065,.12,.25,.298),(.006,.041,.167),(.01,.045,.096,.204))[e]
        for j,t in enumerate(groups):
            for k in range(3 if e==0 else 2):
                tap(t+.009*k, [2110,1340,2710][k]*(1+.07*(j%2)),u(.45,.84),.017,.67)
        if e==1: c.pluck(.04,710,.18,.3)
        if e==2:
            brush(.01,.094,870,4950,.24)
            tap(.061,693,1.65,.073,.75); tap(.073,3280,.98,.042)
        if e==3: brush(.02,.245,1300,4100,.25,61)
    if species==1:  # Cockroach. Rapid dry shuffling, then rattling elytra.
        for j in range([14,8,6,11][e]):
            t = .006+j*[.023,.032,.014,.019][e]+u(0,.006)
            tap(t,u(750,1430),u(.26,.7),.025,.28)
            brush(t,.046,1900,7650,.12,113)
        if e:
            brush(.025,[0,.316,.185,.226][e],360,2600,.45,[0,78,103,43][e],.84)
            for i in range(5):
                tap(.03+.017*i,1590+240*i,.59,.021,.8)
        if e==2: tap(.093,367,1.6,.085)
    if species==2:  # Silverfish. Papery surface sweep and three sliding filaments.
        n = [3,5,2,4][e]
        for i in range(n):
            t = i*[.09,.068,.057,.071][e]
            f = [2890,3860,2110,2570][e]*(1+.09*i*(-1 if e==3 else 1))
            brush(t,.115,.73*f,2.8*f,.32,49+i*6,.61)
            for k in range(3):
                tap(t+.029+k*.008,f*(.5+.3*k),.25,.027,.31)
        if e==1: c.sweep(.062,.119,[3380,4890,5010],.13,.85)
        if e==2: brush(.021,.167,390,1580,.62,71); tap(.066,946,1.14,.06)
    if species==3:  # Earwig. A pair of pinching cerci with an offset metallic click.
        for j,t in enumerate(((0,.15,.283),(.002,.052,.183,.216),(.005,.097),(.002,.075,.21))[e]):
            f = (1470 if j%2==0 else 1060)*[1,1.3,.72,.87][e]
            tap(t,f,.9,.062,.8); tap(t+.013,f*1.8,.63,.054,.91)
            brush(t,.072,1400,5700,.19,97)
        if e==2: tap(.045,510,1.35,.084,.82); c.pluck(.044,1863,.119,.57)
        if e==3: brush(.015,.26,600,3160,.29,63)
    if species==4:  # House centipede. Two rolling waves of tiny footfall pairs.
        for base in ((.004,.175),(.002,.079,.179),(.001,.064),(.005,.12))[e]:
            for i in range(15):
                t = base+[.011,.008,.006,.011][e]*i+u(0,.004)
                f = (1830-i*60)*(1+.17*(i%2))
                if e==3: f = 2580-f
                tap(t,f,u(.29,.66),.025,.47); tap(t+.0035,f*1.71,.2,.019,.35)
        brush(.008,[.33,.29,.145,.27][e],990,6030,.18,89)
        if e==1: c.sweep(.072,.15,[1730,2190,3340],.25,.9)
        if e==2: tap(.041,491,1.7,.071); tap(.053,1780,1,.052)
        if e==3: brush(.034,.24,415,1860,.35,45)
    if species==5:  # Pill bug. Hollow interlocking shell plates roll and settle.
        gaps = ((.068,.069,.078,.091),(.052,.044,.032,.025,.022,.014),
                (.035,.023,.018,.019,.024,.034,.059),(.023,.041,.055,.085,.124))[e]
        t = .004
        for j,g in enumerate(gaps):
            tap(t,582+j*53,1-j*.062,.095,.79)
            tap(t+.014,1340,.42,.047,.56)
            t += g
        if e==2: tap(.088,218,1.5,.154,.88); brush(.05,.16,374,1860,.28,66)
        if e==1: c.pluck(t,774,.122,.53)
        if e==3: tap(.007,434,1.32,.133,.47)
    if species==6:  # Carpet beetle. Muted fabric scuffs and hard wing case openings.
        for j in range([6,4,3,5][e]):
            t = .005+j*[.056,.066,.035,.046][e]
            brush(t,.061,690,2890,.21,65)
            tap(t+.013,1710+680*(j%2),.69,.035,.82)
        if e:
            t = time(.174)
            q = phase(np.interp(t,[0,.082,.18],([0,0,0],[175,312,270],[276,390,158],[217,165,84])[e]))
            c.add(.033,.29*(np.sin(q)+.7*np.sin(3*q)+.4*np.sin(5*q))*arc(.174,.031,.073))
        if e==2: tap(.067,680,1.65,.071,.58)
    if species==7:  # Cricket. Pulsed stridulation and a two-part landing.
        groups = ((.02,),(.003,.191),(.014,),(.004,.167))[e]
        for base in groups:
            for k in range([3,4,2,3][e]):
                hz = [4260,4720,3840,3640][e]+k*[38,57,-181,-254][e]
                c.sweep(base+.036*k,.027,[hz*.94,hz,hz*1.014,hz*.98],.49,.06,105)
        if e!=1:
            brush(.004,.09,820,3820,.19,48)
            tap(.062,681,.44,.044)
        if e==2: tap(.086,326,1.44,.114); tap(.101,1170,1,.056)
    if species==8:  # Jumping spider. Spring preload, snap, padded landing.
        for j,t in enumerate(((.004,.031,.157,.186,.233),(.014,.061,.093),(.001,.042,.148,.167),(.005,.021,.109))[e]):
            tap(t,711+(j%2)*360,.76,.042,.52)
            brush(t,.041,710,3590,.11,67)
        if e==1: c.pluck(.03,521,.195,.4,25); c.pluck(.121,935,.17,.52)
        if e==2:
            brush(.003,.171,160,3030,.23,18)
            tap(.129,224,1.12,.111,.75); tap(.139,922,.85,.069)
        if e==3: c.sweep(.025,.144,[1390,1820,810],.29,.78)
    if species==9:  # Cellar spider. Long-legged tremulation with fine vibrating webs.
        for k in range([4,9,4,5][e]):
            t = .003+k*[.068,.037,.024,.051][e]
            pitch = [714,947,589,769][e]*(1-.047*k)
            c.pluck(t,pitch,.122,.49,31)
            tap(t+.014,2890,.42,.022,.24)
        if e==1: brush(.014,.27,1650,4580,.13,35)
        if e==2: c.pluck(.067,294,.218,.97); tap(.064,905,1.12,.096)
        if e==3: brush(.002,.254,750,3170,.19,73)
    if species==10:  # Cobweb spider. Low sticky strand pluck and a two-fang snap.
        for k,t in enumerate(((.005,.168),(.002,.087,.178),(.013,.035),(.008,.076,.135))[e]):
            f = [376,453,293,352][e] + [48,117,19,-69][e]*k
            c.pluck(t,f,.221,.72,18)
            tap(t+.018,1634,.54,.052,.41)
            brush(t,.106,435,2250,.12,52)
        if e==2: tap(.056,502,1.22,.084); tap(.071,823,1.01,.057)
        if e==3: c.sweep(.056,.21,[1120,969,523],.38,.56)


def wings(c, s, e):
    # Each species has its own fundamental, overtone mix, flight envelope and
    # turbulence. These are deliberately audible at the protagonist's scale.
    hz, harmonics, rustle, amplitude, trem = [
        (188,(.77,.8,.62,.21,.24,.23,.08),.24,.74,9.7),   # housefly
        (532,(.84,.67,.16,.18,.16,.09,.11),.067,.47,5.7), # mosquito
        (132,(.79,.88,.74,.52,.48,.44,.28,.24),.27,.91,13.7), # yellowjacket
        (37,(.08,.07,.12,.16,.12,.14,.1),.52,.23,6.9),   # clothes moth
        (271,(.84,.66,.37,.42,.16,.12),.18,.6,16.3),      # fruit fly
    ][s-11]
    length = [.73,.38,.275,.317][e]
    path = ((1,1.035,.977,.995,1.029,.981,1),(.86,1,1.19,1.22,1.1),
            (1.22,1.3,1.04,.74,.57),(1.05,.77,.82,.59,.36))[e]
    t = time(length)
    drift = np.interp(t,np.linspace(0,length,len(path)),path)
    wobble = np.sin(TAU*trem*t+.48*np.sin(TAU*3.6*t))
    turbulence = .007*c.band(len(t),6,65)
    f = hz*drift*(1+.023*wobble+turbulence)
    q = phase(f)
    body = sum(v*np.sin((k+1)*q+.46*k+.31*np.sin(2.71*q/(k+2)))
               for k,v in enumerate(harmonics))
    air = c.band(len(t),[461,1170,292,321,919][s-11],[2920,5980,2320,4270,4980][s-11])
    gust = (.5+.5*np.sin(q))**2
    y = amplitude*body + rustle*air*(.15+gust)
    if s==14:
        y += .4*gust*c.band(len(t),137,750)
    if e==3:
        y *= .24+.76*(.5+.5*np.cos(TAU*t*(30-36*t)))
    c.add(0,y*(.84+.16*wobble)*arc(length,*[(.053,.064),(.026,.079),(.007,.141),(.008,.17)][e]))
    if e==1:
        if s==11: c.brush(.056,.272,760,4130,.42,139)
        if s==12: c.sweep(.12,.139,[2346,2863,2700],.17,.18)
        if s==13: c.tap(.033,972,1.43,.074); c.tap(.067,1340,.87,.05)
        if s==14: c.brush(.061,.24,970,5990,.31,39,.94)
        if s==15: c.tap(.046,2516,.74,.034); c.tap(.097,2840,.66,.035)
    if e==2:
        k = s-11
        c.tap(.057,[753,3150,465,621,1300][k],[1.4,.79,2.1,.66,1.2][k],.073,.7)
        c.brush(.015,.124,[670,1850,368,488,870][k],4870,.38,84)
        if s==12: c.sweep(.013,.074,[3520,2280,912],.73,.23)
        if s==13: c.sweep(.02,.14,[1330,890,271],.87,.84)
    if e==3:
        for i in range(5):
            c.tap(.018+i*.038,(s-8)*330-i*103,.61,.041,.32)


def vertebrates(c,s,e):
    # Paw gait, breathing, and short nonverbal vocal contours. Calls are
    # pitched down into the playable range for tiny game characters.
    k = s-16
    f = [623,329,777,1103][k]
    if e==0:
        for j,t in enumerate(((.006,.047,.193,.238),(.005,.064,.218,.273),
                              (.005,.124,.205,.32),(.003,.034,.112,.146,.227,.251))[k]):
            c.tap(t,f*(1+.29*(j%2)),.81,.071,.49)
            c.brush(t,.076,483+190*k,4370,.22,65)
            if k==2: c.pluck(t+.008,1320,.049,.34)
        if k==0: c.brush(.016,.161,1020,3190,.19,14)
        if k==1: c.brush(.004,.3,121,1250,.26,16)
        if k==3: c.sweep(.179,.066,[3370,3820,3110],.19,.53)
        return
    if s==16:
        if e==1:
            c.sweep(.006,.113,[2320,2710,3350,2730,2340],.74,.32)
            c.sweep(.144,.124,[2740,3600,3790,2900],.53,.27)
        if e==2:
            c.sweep(.004,.105,[2440,2960,1540,1060],.84,.47)
            c.tap(.057,825,1.07,.067); c.tap(.085,2180,.6,.054)
        if e==3:
            c.sweep(.002,.202,[2270,3940,4160,3420,2310,1610],.8,.38)
            c.sweep(.232,.082,[3110,2300,1700],.45,.56)
    if s==17:
        c.brush(.009,.242,157,1690,.32,23)
        if e==1:
            c.sweep(.024,.264,[520,910,1340,1200,1640,1350],.88,.64,39,1150)
        if e==2:
            c.sweep(.005,.223,[930,1120,551,390,273],.92,.89,33,870)
            c.tap(.06,278,1.72,.129,.71); c.tap(.074,1020,1,.068)
        if e==3:
            c.sweep(.005,.302,[1350,2210,1950,1840,2340,990,621],.92,.61,43,1860)
    if s==18:
        for j,t in enumerate(((0,),(.008,.148,.296),(.01,.069),(.01,.093,.26))[e]):
            hz = [0,1490,1180,2030][e]+[0,57,-141,-241][e]*j
            c.sweep(t,.083,[hz*.64,hz,hz*1.1,hz*.54],.89,.41,52,1800)
            c.tap(t+.002,2*hz,.77,.043,.57)
        if e==2: c.tap(.043,392,1.67,.117,.59); c.brush(.008,.173,460,3450,.29)
    if s==19:
        for j in range([0,6,3,4][e]):
            hz = [0,2650,1910,3720][e]+[0,127,-198,-248][e]*j
            t = .008+j*[0,.051,.036,.069][e]
            c.sweep(t,.043,[hz*1.27,hz,hz*.74],.65,.33,81,3270)
        if e==2: c.tap(.057,750,1.51,.079); c.brush(.01,.101,920,3240,.41)
        if e==3: c.brush(.017,.192,1380,3870,.19,83)


def crawlers(c, s, e):
    tap, brush, pluck, sweep, u = c.tap, c.brush, c.pluck, c.sweep, c.uniform
    if s==20:  # Fire ant. Fast short strides, abdomen rasp and sting.
        for j in range((5,6,3,4)[e]):
            t = j*(.056,.039,.022,.068)[e]
            for i,hz in enumerate((2620,1910,3720)):
                tap(t+.005*i,hz,u(.45,.72),.011,.74)
        if e==1: brush(.004,.253,1740,6410,.38,180,.95)
        if e==2:
            sweep(.016,.096,[2990,1510,860,362],.81,.47,71)
            tap(.065,930,1.63,.058)
        if e==3: sweep(.008,.146,[2680,2990,1110],.37,.67)
    elif s==21:  # Bed bug. Ticks muffled by fabric. A short wet intake.
        for j in range((4,3,2,5)[e]):
            t = j*(.086,.054,.028,.059)[e]
            brush(t,.073,428,2110,.36,34)
            tap(t+.016,840+320*(j%2),.41,.035,.22)
        if e==1: sweep(.051,.147,[1190,1330,1820],.24,.74,88)
        if e==2:
            tap(.039,411,1.13,.08)
            for j in range(6):
                sweep(.054+.018*j,.022,[534,1280-j*102],.43,.16)
        if e==3: brush(.013,.226,239,1350,.42,27)
    elif s==22:  # Flea. Resilin spring tensions, snaps and rattles on release.
        for t in ((.003,.18),(.003,.076,.14),(.001,),(.002,.042,.135))[e]:
            pluck(t,(1300,1780,865,961)[e],.079,.7,54)
            tap(t+.009,2880,.82,.014,.8)
        if e in (0,2):
            brush(.007,.104,1130,7320,.18,26)
            tap(.11,1700 if not e else 634,1.22,.039)
        if e==2: sweep(.021,.109,[1660,3350,740],.32,.25)
        if e==3: tap(.21,487,1.09,.07)
    elif s==23:  # Soldier termite. Repeated alarm drumming on a resonant beam.
        for j,t in enumerate(((0,.092,.189,.288),(0,.043,.087,.17,.216,.261),
                              (0,.041,.102),(0,.033,.091,.184))[e]):
            tap(t,512+82*(j%2),.85,.079,.91)
            tap(t+.011,1150,.65,.037,.53)
            brush(t,.058,880,3560,.18,53)
        if e==1: pluck(0,241,.34,.6,23)
        if e==2: tap(.072,186,1.96,.128,.85); tap(.077,1870,1.21,.06)
        if e==3: brush(.006,.226,286,2760,.37,104)
    elif s==24:  # Shield bug. Thoracic vibration, stiff wing cases and venting.
        for j in range((5,3,2,4)[e]):
            t = j*(.073,.051,.032,.061)[e]
            tap(t,1110+190*(j%2),.72,.044,.69)
            tap(t+.021,1820,.43,.031,.72)
        if e:
            sweep(0,.28,([0],[94,173,162,205],[168,270,93,127],[214,182,142,63])[e],
                  .49,.41,33,1230)
            brush(.018,.261,810,6190,.35,(0,102,27,48)[e],.74)
        if e==2: tap(.041,512,1.58,.074)
    elif s==25:  # Scorpion. Hard claws, segment rattles then descending whip.
        for base in ((0,.152),(.003,.095,.17),(0,.039),(.002,.089))[e]:
            for j in range(4):
                tap(base+j*.017,382+217*j,u(.43,.88),.062,.77)
                brush(base+j*.017,.039,2050,5640,.16,81)
        if e==1:
            for t in (.015,.092,.203):
                tap(t,1580,1.36,.095,.9); tap(t+.008,880,1.27,.091,.87)
        if e==2:
            brush(.002,.126,240,3360,.47,19)
            sweep(.002,.1,[2980,1970,441,181],.71,.24)
            tap(.084,220,1.94,.121,.72)
        if e==3: sweep(.006,.268,[382,754,402,163],.46,.87,41,1200)
    elif s==26:  # Wolf spider. Soft footfalls separated by low pedipalp drums.
        for j in range((8,6,4,7)[e]):
            t=j*(.033,.029,.017,.039)[e]
            brush(t,.059,354,1620,.23,30)
            tap(t+.007,711-43*j,.53,.041,.35)
        if e==1:
            for t in (0,.043,.091,.162,.215,.277): tap(t,177,1.21,.091,.92)
        if e==2:
            brush(.01,.133,139,1905,.41,21)
            tap(.12,174,1.45,.146,.51)
            tap(.129,1274,1,.041); tap(.139,1350,.97,.041)
        if e==3: brush(.029,.218,686,4070,.34,94)
    elif s==27:  # Widow. Unequal tension across two sets of sticky web lines.
        for j,t in enumerate(((0,.138,.206),(0,.081,.128,.17,.23),(.003,.025),
                              (0,.059,.131))[e]):
            hz=(312,448,221,330)[e]*(1+.18*(j%2)-.061*j)
            pluck(t,hz,.246,.76,14)
            pluck(t+.014,hz*1.48,.162,.44,27)
            tap(t+.028,1980,.49,.036)
        if e==1: brush(.021,.265,1250,5100,.16,121)
        if e==2: tap(.038,345,1.42,.126); tap(.044,1680,1.22,.059)
        if e==3: sweep(.06,.164,[752,673,331,257],.35,.5)
    elif s==28:  # Mantis. Deliberate rocking steps and two interlocking forearms.
        for t in ((0,.173,.313),(.013,.078,.153),(.012,.097),(.003,.089,.191))[e]:
            tap(t,647,.84,.049,.8)
            brush(t,.083,780,3860,.28,73)
        if e==1: brush(.01,.351,1060,7450,.41,48,.87)
        if e==2:
            for t in (.014,.088):
                brush(t,.098,178,5420,.49,16)
                tap(t+.061,452,1.68,.082,.83); tap(t+.066,1940,1.22,.042)
        if e==3: sweep(.017,.24,[1192,1750,832,280],.41,.84,36)
    elif s==29:  # Millipede. Metachronal feet under overlapping plates.
        for j in range((31,26,18,22)[e]):
            t=j*(.012,.009,.007,.013)[e]
            f=1+np.sin(TAU*j/11)
            tap(t,643+382*f,.28+.19*f,.026,.54)
            if j%4==0: tap(t+.007,418+45*f,.65,.067,.82)
        if e==1: brush(.01,.303,507,5600,.27,166,.84)
        if e==2: tap(.061,206,1.68,.182,.84); brush(.006,.17,386,2980,.36,43)
        if e==3: pluck(.074,296,.137,.77,19)
    elif s in (30,31):
        # Moving mucus has tiny bubbles with rising resonances. Snail shell
        # adds a ceramic resonance, with a faster rebound on attack.
        snail=s==31
        d=(.451,.326,.239,.29)[e]*(.83 if snail else 1)
        brush(0,d,108 if not snail else 274,1170,.27,11,.72)
        for j in range((15,11,9,12)[e]):
            hz=u(306,1020)*(1.28 if snail else 1)
            sweep(u(.01,d-.027),u(.016,.05),[hz*.74,hz,hz*u(1.15,1.93)],u(.08,.29),.27)
        if snail:
            for t in ((.044,.23),(.002,.066,.098),(.003,.057),(.003,.119))[e]:
                tap(t,584,1.17,.162,.94); tap(t+.009,1640,.57,.068,.83)
        if e==1: sweep(.03,.2,[166,235,412,337],.21,.52,15,671)
        if e==2: tap(.064,157 if snail else 268,1.32,.157,.41)
        if e==3: brush(.009,.207,411,1820,.33,29)


def wingbeats(c,s,e):
    # Wing pairs modulate independently. Each profile sets a pitch glide,
    # turbulence band and partial strengths characteristic of the species.
    pitch, period, air, partials, shape = [
        (104,18,1060,(.59,.8,.38,.51,.23,.28,.26),[.79,1.21,1.04,1]), # Ladybird
        (61,6,2120,(.21,.58,.74,.26,.64,.29),[.89,1.1,.82,1]),        # Lacewing
        (234,13,535,(.92,1,.56,.59,.23,.37,.19),[1,1.025,.94,1.08]), # Honey bee
        (357,24,1280,(.73,.61,.31,.22,.09),[.8,1.23,.87,1.18]),       # Drain fly
        (46,8,650,(.08,.11,.28,.13,.31,.14,.09),[.77,.92,1.21,.94]), # Pantry moth
        (158,12,326,(1,.63,.74,.51,.44,.39,.33,.24),[.98,1.13,1,.94]), # Paper wasp
    ][s-32]
    duration=(.696,.391,.267,.314)[e]
    t=time(duration)
    f=np.interp(t,np.linspace(0,duration,4),shape)
    f*=np.interp(t,np.linspace(0,duration,4),
                 ([1,1,1,1],[.76,1.06,1.22,1.19],[1.43,1.13,.81,.66],[1.06,.87,.51,.37])[e])
    f*=pitch*(1+.016*np.sin(TAU*t*period)+.009*c.band(len(t),8,34))
    q=phase(f)
    signal=sum(a*np.sin(q*(i+1)+.67*i) for i,a in enumerate(partials))
    harmonic=phase(f*(1.011+.02*np.sin(TAU*t*period*.43)))
    signal+=.21*np.sin(2*harmonic)+.13*np.sin(5*harmonic)
    buzz=.64+.36*np.sin(TAU*t*period+.51*np.sin(TAU*t*3.1))
    turbulence=(.31,.53,.29,.22,.71,.37)[s-32]*c.band(len(t),air*.48,air*4.17)
    y=(signal+(.28+.72*np.sin(q)**2)*turbulence)*(.35+.65*buzz)
    if s==35: y*=.21+.79*np.sin(TAU*t*4.1)**2
    if e==3: y*=.33+.67*np.sin(TAU*(18*t-16*t*t))**2
    c.add(0,y*arc(duration,(.034,.021,.007,.004)[e],(.068,.094,.149,.174)[e]))
    if s==32: # Click of lifting wing cases.
        for j in range((2,4,3,5)[e]): c.tap(.022*j,1540-j*153,.94,.031,.87)
    if s==33: c.brush(.019,duration*.84,1870,7460,.33,66,.91)
    if s==34 and e==1: c.sweep(.036,.241,[407,652,591,620],.94,.37)
    if s==35 and e==1: c.sweep(.007,.154,[1790,2180,1790,2520],.35,.41)
    if s==36: c.brush(.016,duration*.8,320,2410,.42,41,.96)
    if s==37 and e==1: c.pluck(.013,850,.196,.47,52)
    if e==2:
        j=s-32
        c.tap(.064,(391,1290,850,1870,464,578)[j],(2,.88,1.45,1,.91,2.3)[j],.081,.61)
        c.brush(.011,.146,air*.54,air*4.2,.51,93)
        if s==34: c.sweep(.023,.086,[2890,3170,1480,630],1.11,.34)
        if s==37: c.sweep(.004,.111,[710,2910,741,316],1.24,.61)
    if e==3:
        for i in range(5): c.tap(.013+i*.044,air+360-i*114,.76,.035,.42)


def rodents(c,s,e):
    # Bounding mouse and shuffling hamster. Sibilant chirps against chattering
    # teeth, lower formants and a breathier rasp for the hamster.
    if s==38:
        if e==0:
            for j,t in enumerate((0,.028,.126,.155,.306,.337)):
                c.tap(t,798-212*(j%2),.79,.067,.41)
                c.brush(t,.071,1330,4250,.27,70)
        if e==1:
            for j,t in enumerate((0,.091,.207)):
                hz=2680+312*j
                c.sweep(t,.076,[hz*.76,hz,hz*1.24,hz*.83],.68,.29,67)
        if e==2:
            c.sweep(.002,.156,[2910,3680,2300,1160,807],.86,.52,47)
            c.tap(.058,564,1.27,.093); c.tap(.064,1940,.94,.046)
        if e==3:
            c.sweep(.001,.236,[3040,3970,4510,2930,3610,1520],.61,.47,58)
            c.sweep(.218,.079,[1920,2740,1510],.43,.41)
    else:
        c.brush(.01,.263,217,1670,.29,19)
        if e==0:
            for j,t in enumerate((0,.075,.153,.243,.293)):
                c.tap(t,299+125*(j%2),.81,.085,.32)
                c.brush(t,.094,734,3410,.24,35)
        if e==1:
            for j in range(6): c.tap(.006+j*.039,881+223*(j%2),.91,.04,.85)
            c.sweep(.18,.157,[750,1160,1430,990],.68,.65,38,1400)
        if e==2:
            c.sweep(.005,.19,[1270,1711,1070,432],.71,.86,34,1140)
            c.tap(.051,274,1.78,.128); c.tap(.064,811,1.09,.068)
        if e==3:
            c.sweep(.005,.291,[1050,2170,1750,1960,988,581],.77,.69,31,1850)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path,help='WAV bank directory')
    parser.add_argument('--species',type=int,choices=range(len(NAMES)),help='rebuild a single species')
    args = parser.parse_args()
    args.output.mkdir(exist_ok=True,parents=True)
    for s,name in enumerate(NAMES):
        if args.species is not None and s!=args.species: continue
        stats = []
        for e,label in enumerate(EVENTS):
            c = Clip(s,e)
            design = (walkers if s<=10 else wings if s<=15 else vertebrates if s<=19
                      else crawlers if s<=31 else wingbeats if s<=37 else rodents)
            design(c,s,e)
            x = c.finish()
            path = args.output/f'{s:02d}_{label}.wav'
            with wave.open(str(path),'wb') as f:
                f.setparams((1,2,RATE,len(x),'NONE','not compressed'))
                f.writeframes(x.tobytes())
            rms = 10*np.log10(np.mean((x.astype(float)/32768)**2))
            stats.append(f'{len(x)/RATE:.3f}s {rms:.1f}dBFS')
        print(f'{s:02d} {name:18s}', *stats)


if __name__=='__main__':
    main()
