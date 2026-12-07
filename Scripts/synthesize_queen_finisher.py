"""Original fifth-Queen falling needle cue, no recordings or external samples."""
from synthesize_combat_audio import *
N=int(.43*RATE);raw=noise(N,41526);edge=band(raw,2400,10000);data=[];phase=0
for i in range(N):
 t=i/RATE;phase+=TAU*(6800*math.exp(-t/.035)+850)/RATE
 slash=(edge[i]*.7+.19*math.sin(phase))*math.exp(-t/.028)
 punch=(.32*math.sin(TAU*175*t)+.16*math.sin(TAU*350*t))*math.exp(-t/.055)
 tail=.12*math.sin(TAU*1800*t)*math.exp(-t/.12)
 data.append((slash+punch+tail)*min(1,t/.001))
report=write('queen_finish',data)
(ROOT/'Saved/Validation/queen_finish_audio.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report))
