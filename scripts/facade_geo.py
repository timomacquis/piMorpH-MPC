"""πMorpH 0.3.0 — positions communes aux images (facade_assets.py) et à l'interface (build_facade_skin.py).
Repère 1280 x 628, d'après la maquette validée (Maquette/maquette_morph.py, 09/12/2026)."""
import hashlib,json,re
from pathlib import Path
B=Path(__file__).resolve().parents[1];PAR={p['key']:p for p in json.loads((B/'params.json').read_text())}
DIMS={k:int(v) for k,v in re.findall(r'constexpr int (\w+)=(\d+);',(B/'src/facade_dims.h').read_text())}
LEV=72;FRAMES=LEV*LEV+4*LEV*7+98+1;BLANK,FULL,STRIP=FRAMES-1,FRAMES,FRAMES+1;OVER=2;BH=DIMS['BH'];CW=DIMS['CW']   # bandes partagées (src/facade.h)
def grille(n):w=1246/n;return w,(lambda k:17+w*(k-1)),(lambda k:17+w*(k-.5))
w8,e8,c8=grille(8)
e5=lambda k:482+(1263-482)/4*(k-1);c5=lambda k:530+(1258-530)/4*(k-.5)
DY=50;DW={38:(100,104),20:(56,80)}          # image d'un potard (kit charte-facade) : centre à y = 50
POINTS=['#4F8FB4','#8A6AA8','#B86A8A','#C98A3A','#6E9A55','#3F9A93','#A3A646','#4A6FA8','#B5574F','#A38AB8','#B89F6A','#6FB09A']
OR='#D98A1F'
# ---------- potards : (clé, nom, x, couleur, rayon, bipolaire) ----------
def pot(k,t,x,c='navy',b=0,r=38):return (k,t,round(x),c,r,b)
SPACE_Y=116
SPACE=[pot('x','X',c8(1)),pot('y','Y',c8(2)),pot('transpose','TRANSPOSE',c8(3),'ivo',1),pot('level','LEVEL',c8(4)),pot('pan','PAN',c8(5),'ivo',1)]   # maquette v2
MOT_Y=(39+84,191+84,343+84)
MOT_PATH=[pot('path_rate','RATE',c5(1),'ivo'),pot('path_depth','DEPTH',c5(2)),pot('path_offset','OFFSET',c5(3)),pot('point_count','POINTS',c5(4),'ivo')]
MOT_ORBIT=[pot('orbit_rate','RATE',c5(1),'ivo'),pot('orbit_width','WIDTH',c5(2),'cop'),pot('orbit_height','HEIGHT',c5(3),'cop'),pot('orbit_phase','PHASE',c5(4),'ivo')]
MOT_POINT=[pot('point_x','POINT X',c5(1)),pot('point_y','POINT Y',c5(2))]
FIL_Y=(116,268)
FILTER=[pot('hp_cutoff','HP CUTOFF',c8(1)),pot('hp_res','HP RES',c8(2)),pot('lp_cutoff','LP CUTOFF',c8(3)),pot('lp_res','LP RES',c8(4)),
 pot('drive','DRIVE',c8(5),'cop'),pot('keytrack','KEYTRACK',c8(6),'ivo'),pot('hp_env','HP ENV',c8(7),'cop',1),pot('lp_env','LP ENV',c8(8),'cop',1)]
ENVS=[pot(f'{p}_{s}',t,c8(k0+i),'ivo' if s in ('attack','decay','release') else 'navy') for p,k0 in (('amp',1),('filter',5)) for i,(s,t) in enumerate((('attack','ATTACK'),('decay','DECAY'),('sustain','SUSTAIN'),('release','RELEASE')))]
# LFO : réglages selon la forme (lfo.h) — 4 : largeur ; 8 : pas ; 9 : longueur, évolution ; 10 : gravité, rebond ; 7 : courbe libre (8 points)
LX=(20,645);LFO_Y=186;MINI_Y=196
EXTRA={4:['WIDTH'],8:['STEP'],9:['LENGTH','EVOLVE'],10:['GRAVITY','BOUNCE']}
def lfo_row(j,w):
 x0=LX[j-1];p=f'lfo{j}_';L=[(p+'rate','RATE','ivo',0),(p+'depth','DEPTH','cop',1),(p+'offset','OFFSET','ivo',1),(p+'phase','PHASE','ivo',0)]
 if w==7:L+=[(p+f'c{k}',str(k+1),'navy',1) for k in range(8)];n=12;return [(k,t,round(x0+615*(i+.5)/n),c,20,b) for i,(k,t,c,b) in enumerate(L)]
 L+=[(p+f'extra{i}',t,'navy',0) for i,t in enumerate(EXTRA.get(w,[]))];n=max(5,len(L));return [(k,t,round(x0+615*(i+.5)/n),c,38,b) for i,(k,t,c,b) in enumerate(L)]
LFO_LAYOUTS=[None,4,7,8,9,10]                # None : formes sans réglage propre
def layout(w):return w if w in LFO_LAYOUTS else None
# ARP / PLAY (maquette v2 : DELAY et REVERB retirés, jeu déplacé depuis SPACE)
ARP=[pot('arp_octaves','OCTAVES',20+610*.5/4,'ivo'),pot('arp_gate','GATE',20+610*1.5/4),pot('arp_chance','CHANCE',20+610*2.5/4),pot('arp_offset','OFFSET',20+610*3.5/4,'ivo',1)];ARP_Y=470
PLAY=[pot('voice_limit','VOICES',650+610*.5/3),pot('glide','GLIDE',650+610*1.5/3,'ivo'),pot('bend_range','BEND RANGE',650+610*2.5/3,'ivo')];PLAY_Y=300
DIALS=sorted({(d[3],d[4],d[5]) for d in SPACE+MOT_PATH+MOT_ORBIT+MOT_POINT+FILTER+ENVS+ARP+PLAY+[q for j in (1,2) for w in LFO_LAYOUTS for q in lfo_row(j,w)]}|{('cop',38,1)})
# ---------- écrans : (x, y, w, h) du cadre ; zone de tracé ----------
T3=dict(x=20,y=196,w=800,h=360);T3X,T3DX,T3DY,T3FRONT=50,32,24,482   # 10 formes de 432 px, de l'avant (en bas à gauche) vers l'arrière      # vue 3D : rangée 0 (forme 1) devant, en bas à gauche
MAP_SPACE=(830,196,428);MAP_MOTION=(20,39,452)                             # cartes X / Y (carré, zone x+14, y+30, s-28, s-44)
def map_zone(m):x,y,s=m;return x+14,y+30,s-28,s-44
WAVE=(804,39,454,146);WAVE_AT=(824,96)
RESP=(20,400,620,218);RESP_AT=(36,438)
ENV_BOX=[(650,400,610,106),(650,512,610,106)];HW,U,EH=16,113,74;EW=5*U+HW;ENV_AT=lambda i:(664,424+i*112)   # enveloppe native, géométrie de πMenT
LFO_BOX=lambda j:(LX[j-1]+14,272,587,334);LFO_AT=lambda j:(LX[j-1]+14+14+(559-CW*DIMS['LFC'])//2,272+28+(278-BH*DIMS['LFB'])//2)
MOT_BOX=(487,556,776,64);MOT_AT=(517,564)
# ---------- listes (bouton, panneau) ----------
OPTS=lambda k:PAR[k]['options']
LISTS={'lfo1_wave':(230,50),'lfo2_wave':(230,50),'arp_mode':(386,56),'arp_rate':(186,52),'arp_repeats':(186,52),'arp_retrig':(186,52)}
for i in range(8):LISTS[f'mod{i}_source']=(200,50);LISTS[f'mod{i}_dest']=(216,50)
TITLES={'lfo1_wave':'LFO 1 WAVE','lfo2_wave':'LFO 2 WAVE','arp_mode':'ARP MODE','arp_rate':'ARP RATE','arp_repeats':'ARP REPEATS','arp_retrig':'ARP RETRIG'}
for i in range(8):TITLES[f'mod{i}_source']=f'SLOT {i+1} SOURCE';TITLES[f'mod{i}_dest']=f'SLOT {i+1} DESTINATION'
def panel_size(n):c=4 if n>=10 else 3 if n>=6 else 2;r=-(-n//c);return c,r,48+c*170+(c-1)*12,66+r*56+62
def face_png(*q):return 'f'+hashlib.sha256(repr(q).encode()).hexdigest()[:12]+'.png'
def panel_png(*q):return 'p'+hashlib.sha256(repr(q).encode()).hexdigest()[:12]+'.png'
xml=lambda t:t.replace('&','&amp;').replace('>','&gt;').replace('<','&lt;')
FACES=set()
for k,(w,h) in LISTS.items():
 for t in OPTS(k):FACES|={(w,h,t,o,'b',18 if len(t)<14 else 16,1) for o in (0,1)}|{(170,44,t,o,'e',17 if len(t)<13 else 15,0) for o in (0,1)}
def faces(w,h,T,c,n=18):
 for t in T:
  for o in (0,1):FACES.add((w,h,t,o,c,n,0))
faces(186,56,('POLY','MONO','LEGATO'),'b');faces(220,56,('LATCH',),'g');faces(220,56,('PANIC',),'y');faces(150,50,('IMPORT',),'y')
faces(178,50,('FIXED','ONE SHOT','LOOP','PING-PONG'),'b');faces(160,50,('ADD POINT','REMOVE'),'y');faces(148,48,('BYPASS','MS MK1','MS MK2'),'b')
faces(90,50,('ON',),'g');faces(82,50,('SYNC','HZ'),'g');faces(82,50,('NOTE',),'g',17)
faces(160,44,('CLOSE',),'b',17);faces(132,44,('DISKS','USER','PREVIOUS','NEXT'),'y',17);faces(100,44,('UP',),'y',17)
FACES=sorted(FACES)
PANELS=sorted({tuple(panel_size(len(OPTS(k)))[2:]) for k in LISTS}|{(920,500)})   # fond sans titre, partagé ; le titre est une petite image
PTITLES=sorted(set(TITLES.values())|{'IMPORT WAVETABLE'})
def titre_png(t):return 't'+hashlib.sha256(t.encode()).hexdigest()[:12]+'.png'
