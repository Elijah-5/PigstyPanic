#!/usr/bin/env python3
"""Original, sample-free nuclear impact and fast needle combat audio, 48 kHz PCM."""
from pathlib import Path
import array
import json
import math
import random
import wave

ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'SourceArt/Audio';RATE=48000
TAU=math.tau
def lowpass(data,hz):
    a=1-math.exp(-TAU*hz/RATE);y=0;result=[]
    for x in data:y+=a*(x-y);result.append(y)
    return result
def noise(n,seed):
    rng=random.Random(seed);return [rng.uniform(-1,1) for _ in range(n)]
def band(data,lo,hi):
    high=lowpass(data,hi);low=lowpass(data,lo);return [a-b for a,b in zip(high,low)]
def write(name,data):
    mean=sum(data)/len(data);data=[x-mean for x in data]
    # Zero crossings at each end prevent clicks after voice stealing or replay.
    for i in range(min(48,len(data)//2)):
        data[i]*=i/48;data[-1-i]*=i/48
    peak=max(abs(x) for x in data);data=[x*.84/peak for x in data]
    path=OUT/(name+'.wav');pcm=array.array('h',(round(x*32767) for x in data))
    with wave.open(str(path),'wb') as wav:
        wav.setnchannels(1);wav.setsampwidth(2);wav.setframerate(RATE);wav.writeframes(pcm.tobytes())
    bass=lowpass(data,250);high=band(data,1800,11000);energy=sum(x*x for x in data)
    return {'name':name,'seconds':len(data)/RATE,'rate':RATE,'peak':max(abs(x) for x in data),'rms':math.sqrt(energy/len(data)),'lowpass_250hz_energy_fraction':sum(x*x for x in bass)/energy,'sharp_band_energy_fraction':sum(x*x for x in high)/energy,'origin':'Original procedural synthesis; no external samples'}

def nuclear():
    n=int(3.2*RATE);raw=noise(n,41517);rumble=lowpass(lowpass(raw,160),160);punch=band(raw,80,650);crack=band(raw,1200,6500)
    data=[];phase=0
    for i in range(n):
        t=i/RATE;phase+=TAU*(36+65*math.exp(-t/0.11))/RATE
        sub=(math.sin(phase)+.34*math.sin(phase*2)+.16*math.sin(phase*3))*math.exp(-t/0.62)
        grit=rumble[i]*6.5*math.exp(-t/1.1)*(1+.18*math.sin(TAU*9*t))
        body=punch[i]*1.4*math.exp(-t/0.12)+crack[i]*.16*math.exp(-t/0.014)
        echo=sum(.16*math.exp(-(t-s)/.22)*math.sin(TAU*47*(t-s)) if t>=s else 0 for s in (.38,.69,.98))
        envelope=min(1,t/.004)*min(1,(3.2-t)/.30)
        data.append(math.tanh((sub+grit+body+echo)*1.1)*envelope)
    return data
def needle(dash=False):
    duration=.095 if dash else .155;n=int(duration*RATE);raw=noise(n,41518 if dash else 41519);air=band(raw,1300 if dash else 2600,10500);data=[];phase=0
    for i in range(n):
        t=i/RATE;p=t/duration
        if dash:
            phase+=TAU*(2000+3500*p)/RATE
            envelope=math.sin(math.pi*p)**2
            value=(air[i]*.90+.12*math.sin(phase))*envelope
        else:
            phase+=TAU*(2100+4200*math.exp(-t/.012))/RATE
            edge=air[i]*.9*math.exp(-t/.018)+.27*math.sin(phase)*math.exp(-t/.014)
            metal=(.16*math.sin(TAU*3900*t)+.09*math.sin(TAU*5700*t))*math.exp(-t/.031)
            tap=.20*math.sin(TAU*720*t)*math.exp(-t/.008)
            value=(edge+metal+tap)*min(1,t/.0008)*min(1,(duration-t)/.025)
        data.append(value)
    return data
def main():
    OUT.mkdir(parents=True,exist_ok=True)
    report=[write('nuclear_blast',nuclear()),write('queen_dash',needle(True)),write('queen_sting',needle())]
    assert report[0]['lowpass_250hz_energy_fraction']>.6,report[0]
    assert report[2]['sharp_band_energy_fraction']>.4,report[2]
    assert all(0<x['peak']<.9 for x in report)
    dest=ROOT/'Saved/Validation/combat_audio.json';dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
if __name__=='__main__':main()
