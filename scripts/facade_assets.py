"""Images de l'interface « façade » de πMorpH 0.3.0, rendues par Chrome dans src/skin avec le kit Outils/charte-facade.
   python3 scripts/facade_assets.py   — seulement si le dessin change (Playwright requis) ; build_facade_skin.py n'utilise que les PNG
   et dessine lui-même (Pillow) les planches de traits des courbes."""
import sys
from facade_geo import *
KIT=next(p/'Outils/charte-facade' for p in B.parents if (p/'Outils/charte-facade/facade.py').exists());sys.path.insert(0,str(KIT))
import facade as F
from facade import Dessin,bande_potard,rendre,_lin,ENCRE,OMBRE,CLAIR,FOND,CHAMP,TRACE_1,TRACE_2,LIEN,IVOIRE,FILET
F.CELLULE[20]=DW[20]
O=B/'src/skin';O.mkdir(parents=True,exist_ok=True)
for f in O.glob('*.png'):f.unlink()
J={}
class D(Dessin):
 def rectp(s,x0,y0,x1,y1):s.plaque([(x0,y0),(x1,y0),(x1,y1),(x0,y1)])
 def noms(s,L,y):[s.nom(x,y,t) for _,t,x,*_ in L]
 def val(s,x,y,t,n=16):s.texte(x,y,t,n,400)
 def vt(s,x,y,t,c=ENCRE):s.svg(f'<text transform="translate({x},{y}) rotate(-90)" text-anchor="middle" font-size="16" font-weight="700" letter-spacing=".6" fill="{c}">{t}</text>')
 def coul(s,x,y,w,h,t,f,bord='none',c=CLAIR,n=18):
  s.rect(x+1,y+3,w-2,h-4,OMBRE,8,ex='opacity=".28" filter="url(#sb)"');s.rect(x+1.5,y+1.5,w-3,h-5,f,8,bord,2)
  if t:s.texte(x+w/2,y+(h-4)/2+1+n*.35,t,n,600,c)
 def axe(s,x0,x1,y,L):[s.val(x0+(x1-x0)*f,y,t,13) for f,t in L]
def im(fn,w,h,f,fond=None):d=D(w,h,fond);f(d);J[fn]=d
# ---------- fonds des six pages ----------
def space(d):  # maquette v2
 for k0,k1,ti in ((1,2,'POSITION'),(3,3,'PITCH'),(4,5,'OUTPUT')):d.rectp(e8(k0)+5,39,e8(k1+1)-5,185);d.titre((e8(k0)+e8(k1+1))/2,ti)
 d.noms(SPACE,SPACE_Y);d.barre(e8(6),8,180)
 x,y,w,h=WAVE;d.ecran(x,y,w,h,'PLAYED WAVE',(x+14,y+26,w-28,h-36),8,2)
 x,y,w,h=T3.values();d.ecran(x,y,w,h,'WAVETABLE',(x+14,y+30,w-28,h-44),1,1);d.val(x+52,y+h-12,'WAVE 1',13);d.val(x+w-70,y+48,'LAST',13)
 d.rectp(20,562,820,620)
 x,y,s=MAP_SPACE;d.ecran(x,y,s,s,'SPACE X / Y',map_zone(MAP_SPACE),8,8)
def motion(d):
 x,y,s=MAP_MOTION;d.ecran(x,y,s,s,'PATH',map_zone(MAP_MOTION),8,8)
 d.rectp(20,499,472,620)
 for t,y0,K in (('PATH',39,MOT_PATH),('ORBIT',191,MOT_ORBIT)):d.rectp(e5(1)+5,y0,e5(5)-5,y0+146);d.vt(e5(1)+30,y0+73,t);d.noms(K,y0+84)
 d.rectp(e5(1)+5,343,e5(5)-5,489);d.noms(MOT_POINT,427)
 x,y,w,h=MOT_BOX;d.ecran(x,y,w,h,'',(x+16,y+6,w-32,h-12),8,1);d.texte(x+18,y+27,'X',15,700,TRACE_1);d.texte(x+18,y+49,'Y',15,700,TRACE_2)
def filt_env(d):
 d.rectp(e8(1)+5,39,e8(9)-5,185);d.titre(640,'FILTER  ·  HP → LP');d.noms(FILTER,FIL_Y[0])
 for k0,t,c in ((1,'AMP',TRACE_1),(5,'FILTER',TRACE_2)):d.rectp(e8(k0)+5,191,e8(k0+4)-5,337);d.rect(e8(k0)+22,194,e8(k0+4)-e8(k0)-54,3,c,1.5)
 d.noms(ENVS,FIL_Y[1]);d.barre(e8(5),186,156)
 x,y,w,h=RESP;d.ecran(x,y,w,h,'RESPONSE',(x+14,y+26,w-28,h-50),8,4);d.axe(x+14,x+w-14,y+h-8,[(.02,'20 Hz'),(.5,'630 Hz'),(.96,'20 kHz')])
 for (x,y,w,h),t in zip(ENV_BOX,('AMP ENVELOPE','FILTER ENVELOPE')):d.ecran(x,y,w,h,t,(x+14,y+22,w-28,h-30),8,2)
def lfo(d):
 for j,c in ((1,TRACE_1),(2,TRACE_2)):
  x0=LX[j-1];d.rectp(x0,39,x0+615,620);d.texte(x0+20,82,f'LFO {j}',22,700,c,'start');x,y,w,h=LFO_BOX(j);d.ecran(x,y,w,h,'',(x+14,y+28,w-28,h-56),8,4)
def mod(d):
 for i in range(8):
  x,y=20+i//4*625,39+i%4*147;d.rectp(x,y,x+615,y+141);d.texte(x+26,y+80,str(i+1),26,700)
  d.texte(x+62,y+34,'SOURCE',14,700,ancre='start');d.texte(x+288,y+34,'DESTINATION',14,700,ancre='start');d.fleche(x+270,y+70)
def arpplay(d):  # maquette v2 : ARP à gauche, jeu à droite
 d.rectp(20,39,630,620);d.titre(325,'ARP');d.texte(36,90,'MODE',15,700,ancre='start');d.filet(36,614,192)
 for i,ti in enumerate(('RATE','REPEATS','RETRIG')):d.texte(36+i*200,232,ti,15,700,ancre='start')
 d.filet(36,614,330);d.noms(ARP,ARP_Y)
 d.barre(640,8,612);d.rectp(650,39,1260,620);d.titre(955,'PLAY');d.filet(666,1244,192);d.noms(PLAY,PLAY_Y);d.filet(666,1244,402)
for n,f in dict(space=space,motion=motion,filter=filt_env,lfo=lfo,mod=mod,arpplay=arpplay).items():im(f'bg_{n}.png',1280,628,f,FOND)
# ---------- noms des potards LFO selon la forme (images commutées par la forme d'onde) ----------
for j in (1,2):
 for w in LFO_LAYOUTS:
  def f(d,j=j,w=w):
   for k,t,x,c,r,b in lfo_row(j,w):
    if r==38:d.texte(x-LX[j-1],21,t)
    else:d.texte(x-LX[j-1],21,t if len(t)>1 else f'P{t}',14)
  im(f'nm{j}_{w}.png',615,30,f)
# ---------- MOTION : pastilles des points, titre du point choisi ----------
for i,c in enumerate(POINTS):
 im(f'pt{i}_0.png',64,48,lambda d,i=i,c=c:d.coul(0,0,64,48,str(i+1),c,'none',CLAIR,18))
 im(f'pt{i}_1.png',64,48,lambda d,i=i,c=c:(d.coul(0,0,64,48,str(i+1),c,'none',CLAIR,18),d.rect(1.5,1.5,61,43,'none',8,ENCRE,3)))
 im(f'ptitre{i}.png',30,146,lambda d,i=i,c=c:d.vt(20,73,f'POINT {i+1}',c))
im('pt_vide.png',64,48,lambda d:(d.rect(1.5,1.5,61,43,'url(#vide)',8),d.rect(1.5,1.5,61,43,'#DAE4EA',8,ex='opacity=".55"')))
# ---------- repères des cartes et des LFO ----------
def halo(d,x,y,c,r):d.svg(f'<circle cx="{x}" cy="{y}" r="{r*1.3:.1f}" fill="{c}" opacity=".28"/><circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>')
for i,c in enumerate(POINTS):
 for s,(r,n) in (('s',(8,11)),('m',(10,14))):im(f'dot{s}{i}.png',30,30,lambda d,c=c,r=r,n=n,i=i:(halo(d,15,15,c,r),d.texte(15,15+n*.36,str(i+1),n,700,CLAIR)))
im('croix.png',34,34,lambda d:d.svg(f'<circle cx="17" cy="17" r="15" fill="{OR}" opacity=".18"/><path d="M4,17h26M17,4v26" stroke="{OR}" stroke-width="3" stroke-linecap="round"/>'))
im('curseur.png',22,22,lambda d:halo(d,11,11,TRACE_1,5))
im('anneau.png',44,44,lambda d:d.svg(f'<circle cx="22" cy="22" r="19" fill="none" stroke="{ENCRE}" stroke-width="2.4"/>'))
for k in range(3):im(f'comete{k}.png',22,22,lambda d,k=k:d.svg(f'<circle cx="11" cy="11" r="{5.4-k*1.1:.1f}" fill="{TRACE_1}" opacity="{.72-k*.18:.2f}"/>'))   # comète : du plus récent au plus ancien
for n in ('h_carre','h_rond'):im(f'{n}.png',HW,HW,lambda d:d.svg(f'<circle cx="{HW/2}" cy="{HW/2}" r="{HW/2-1.6}" fill="{IVOIRE}" stroke="{ENCRE}" stroke-width="1.6"/>'))   # poignées d'enveloppe
# ---------- boutons, panneaux, potards ----------
for q in FACES:im(face_png(*q),q[0],q[1],lambda d,q=q:d.bouton(0,0,q[0],q[1],xml(q[2]),q[3],q[4],q[5],q[6]))
for w,h in PANELS:im(panel_png(w,h),w,h,lambda d,w=w,h=h:d.panneau(0,0,w,h,''))
for t in PTITLES:im(titre_png(t),420,40,lambda d,t=t:d.texte(0,32,t,22,700,ancre='start'))
im('entree.png',872,40,lambda d:d.rect(1,1,870,38,'#C4D2DD',8,'#8FA4B2'))
im('nombar.png',580,46,lambda d:d.rect(1,1,578,44,'#C4D2DD',8,'#8FA4B2'))
for k,r,b in DIALS:J[f'dial_{k}{r}{"b" if b else ""}.png']=bande_potard(k,r,b)
rendre(J,O);print(len(J),'images',sum(f.stat().st_size for f in O.glob('*.png'))//1024,'Kio')
