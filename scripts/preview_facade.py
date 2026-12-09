"""Aperçu PC des pages depuis le vrai TUI.json et le vrai plugin x86.   python3 scripts/preview_facade.py <dossier skin> <sortie> [PAGE]
SET=cle=norme,…  (valeurs de 0 à 1)   STATE=fichier d'état   NOTES=36,38   BLOCS=200   SUF=-nom"""
import os,sys,json,math,ctypes as C
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from config import FOLDER
B=Path(__file__).resolve().parents[1]
Image.MAX_IMAGE_PIXELS=None;A=Path(sys.argv[1])/FOLDER/'Plugin Skins';OUT=Path(sys.argv[2]);OUT.mkdir(exist_ok=True,parents=True)
V=C.c_void_p;i32=C.c_int32;ip=C.c_ssize_t
class Fx(C.Structure):pass
DISP=C.CFUNCTYPE(ip,C.POINTER(Fx),i32,i32,ip,V,C.c_float);SETP=C.CFUNCTYPE(None,C.POINTER(Fx),i32,C.c_float);GETP=C.CFUNCTYPE(C.c_float,C.POINTER(Fx),i32);PROC=C.CFUNCTYPE(None,C.POINTER(Fx),V,C.POINTER(C.POINTER(C.c_float)),i32)
Fx._fields_=[('magic',i32),('dispatcher',DISP),('process',V),('setp',SETP),('getp',GETP)]+[(k,i32) for k in ('np','nparam','ni','no','flags')]+[('r1',ip),('r2',ip)]+[(k,i32) for k in ('delay','rq','oq')]+[('ratio',C.c_float),('object',V),('user',V),('uid',i32),('version',i32),('proc',PROC)]
P=json.loads((B/'params.json').read_text());K={p['key']:i for i,p in enumerate(P)};HOST={};stat=dict(total=0,pic=0,bloc=0)
CB=C.CFUNCTYPE(ip,C.POINTER(Fx),i32,i32,ip,V,C.c_float)
def host(e,op,i,v,p,f):
 if op==0:HOST[i]=f;stat['total']+=1;stat['bloc']+=1  # ce que la Force reçoit
 return 2400 if op==1 else 0
cb=CB(host);lib=C.CDLL(str(B/'build/pimorph-x86_64.so'));lib.VSTPluginMain.restype=C.POINTER(Fx);lib.VSTPluginMain.argtypes=[CB];e=lib.VSTPluginMain(cb);x=e.contents;x.dispatcher(e,0,0,0,None,0);x.dispatcher(e,10,0,0,None,44100.);x.dispatcher(e,11,0,128,None,0);x.dispatcher(e,12,0,1,None,0)
bufs=[(C.c_float*128)() for _ in range(2)];o=(C.POINTER(C.c_float)*2)(*[C.cast(b,C.POINTER(C.c_float)) for b in bufs])
def tourne(n):
 for _ in range(n):stat['bloc']=0;x.proc(e,None,o,128);stat['pic']=max(stat['pic'],stat['bloc'])
for i in range(x.nparam):HOST[i]=x.getp(e,i)  # ouverture de la page
tourne(60)
for kv in filter(None,os.environ.get('SET','').split(',')):k,v=kv.split('=');x.setp(e,K[k],float(v));HOST[K[k]]=float(v);tourne(4)
import time
for _ in range(12):tourne(int(os.environ.get('BLOCS',400))//8);time.sleep(.06)
tourne(400);buf=C.create_string_buffer(512)
def disp(i):C.memset(buf,0,512);x.dispatcher(e,7,i,0,C.cast(buf,V),0);return buf.value.decode(errors='replace')
ecart=[P[i]['key'] for i in range(x.nparam) if '__open' not in P[i]['key'] and not P[i].get('momentary') and abs(HOST[i]-x.getp(e,i))>1e-5]
print('notifications',stat['total'],'pic par bloc',stat['pic'],'écarts hôte/moteur',len(ecart),ecart[:5])
norm=lambda i:HOST[i];font=lambda n:ImageFont.truetype(str(B/'reference/fonts/TitilliumWeb-Regular.ttf'),int(n));G={}
J=json.loads((A/'TUI.json').read_text())['pageData'];D={r['key']:r['value'] for r in J['componentDefinitions']['localComponentDefinitions']}
def img(n):
 if n not in G:G[n]=Image.open(A/n);G[n].load()
 return G[n]
def draw(cv,c,ox,oy,pi):
 b=c['bounds'];x0,y0,w,h=map(int,b['bounds'].split());X,Y=ox+x0,oy+y0
 if b['whenVisible']=='WhenFocussed':return
 for g in b['additionalInvalidatingHandles']:
  _,v,n,q=g.split('/')
  if math.floor(norm(int(q.split()[1]))*(int(n)-1)+.5)!=int(v):return
 t,d=c['componentData']['type'],c['componentData']['data'];m={r['key']:int(r['value'].split()[1]) for r in c['handle remapping']['map']};pi=m.get('Data',pi)
 if t=='Image':
  if d['colour']!='0':q=d['colour'];cv.alpha_composite(Image.new('RGBA',(w,h),tuple(int(q[i:i+2],16) for i in (2,4,6,0))),(X,Y))
  if d['image']:
   im=img(d['image'])
   if d['imageType']=='FilmStrip':n=d['numFrames'];H=im.height//n;assert (im.width,H)==(w,h) and im.height%n==0,(d['image'],im.size,w,h,n);f=round(norm(pi)*(n-1));im=im.crop((0,f*H,w,f*H+H))
   else:assert im.width==w and im.height>=h,(d['image'],im.size,w,h);im=im.crop((0,0,w,h))
   cv.alpha_composite(im.convert('RGBA'),(X,Y))
 elif t=='Knob':
  if d['filmStrip']=='touch.png' or max(img(d['filmStrip']).convert('RGBA').getextrema()[3])==0:return
  im=img(d['filmStrip']);n=d['numFrames'];H=im.height//n;assert (im.width,H)==(w,h) and im.height%n==0;f=round(norm(pi)*(n-1));cv.alpha_composite(im.crop((0,f*H,w,f*H+H)).convert('RGBA'),(X,Y))
 elif t=='Button':im=img(d['onImage'] if round(norm(pi)*(d['numButtonsInGroup']-1))==d['buttonId'] else d['offImage']);assert im.size==(w,h);cv.alpha_composite(im.convert('RGBA'),(X,Y))
 elif t=='Slider' and d['direction']=='Horizontal':
  z=img(d['thumbImage']).convert('RGBA');cv.alpha_composite(z,(X+round((w-z.width)*norm(pi)),Y+(h-z.height)//2))
 elif t=='Envelope':  # géométrie de la Force (charte §8) : demi-poignée, puis attaque, maintien (0), decay, palier d'un segment, release ; poignées natives invisibles
  hm={r['key']:int(r['value'].split()[1]) for r in c['handle remapping']['map']};a,dd,su,re_=(norm(hm[k]) for k in ('Attack','Decay','Sustain','Release'))
  hw=d.get('handleWidth',16);q=(w-hw)/5;x0=X+hw/2;yt,yb=Y+hw/2,Y+h-hw/2;ys=yb-(yb-yt)*su
  pts=[(x0,yb),(x0+q*a,yt),(x0+q*(a+dd),ys),(x0+q*(a+dd+1),ys),(x0+q*(a+dd+1+re_),yb)];c2='#'+d['lineColour'][2:]
  ImageDraw.Draw(cv).line(pts,fill=c2,width=3)
 elif t=='Slider':
  q=round(h*(1-norm(pi)))
  if q<h:cv.alpha_composite(img(d['revealedImage']).crop((0,q,w,h)),(X,Y+q))
  z=img(d['thumbImage']).convert('RGBA');cv.alpha_composite(z,(X,Y+round((h-z.height)*(1-norm(pi)))))
 elif t=='Meter':
  a=img(d['inactiveImage']);assert a.size==(w,h),(d,w,h);q=round(h*(1-norm(m['Data'])));cv.alpha_composite(a.convert('RGBA'),(X,Y))
  if q<h:cv.paste(img(d['peakImage']).crop((0,q,w,h)),(X,Y+q),img(d['peakImage']).crop((0,q,w,h)))
 elif t=='Label':
  s=d['textStyle'];gauche=s['justification'].startswith('left');dr=s['justification'].startswith('right');ImageDraw.Draw(cv).text((X+(0 if gauche else w if dr else w/2),Y+h/2),disp(pi),font=font(s['font']['height']*.72),fill='#'+s['colour'][2:],anchor='lm' if gauche else 'rm' if dr else 'mm')
 elif t in D:
  for k in D[t]['componentsData']:draw(cv,k,X,Y,pi)
for tab in J['tabs']:
 if sys.argv[3:] and tab['tabName'] not in sys.argv[3:]:continue
 cv=Image.new('RGBA',(1280,628));[draw(cv,c,0,0,None) for c in D[tab['componentName']]['componentsData']];cv.convert('RGB').save(OUT/(tab['tabName'].replace(' / ','-')+os.environ.get('SUF','')+'.png'))
