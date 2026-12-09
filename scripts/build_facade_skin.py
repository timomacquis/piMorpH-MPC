"""Interface native « façade » de πMorpH 0.3.0 : six pages d'après la maquette validée le 09/12/2026.
   python3 scripts/build_facade_skin.py   (écrit build/skin ; images de src/skin, faites par facade_assets.py ; ici seulement Pillow)
Courbes : bandes de trait partagées (src/facade.h) ; enveloppes : composant natif Envelope ; repères : curseurs sans piste, un par rangée."""
import os,json,math,hashlib,shutil
from PIL import Image,ImageDraw
from config import FOLDER,VERSION
from facade_geo import *
P=json.loads((B/'params.json').read_text());I={p['key']:i for i,p in enumerate(P)};assert list(I)==(B/'params.lock').read_text().split() and len(I)<=4096
OUT=B/os.environ.get('PMORPH_SKIN','build/skin')/FOLDER;A=OUT/'Plugin Skins'
if OUT.exists():shutil.rmtree(OUT)
A.mkdir(parents=True);defs=[];DEF={}
for f in (B/'src/skin').glob('*.png'):shutil.copyfile(f,A/f.name)
Image.MAX_IMAGE_PIXELS=None
# ---------- composants ----------
def child(kind,data,x,y,w,h,cond=(),focus='No'):return {'version':2,'componentData':{'version':1,'name':kind,'type':kind,'data':data},'handle remapping':{'version':1,'map':[]},'bounds':dict(version=2,acceptsHWFocus=focus,showWhenDataModelInvalid='Hide',whenVisible='Always',boundsType='Absolute',bounds=f'{round(x)} {round(y)} {round(w)} {round(h)}',additionalInvalidatingHandles=list(cond))}
def gate(k,v,n=2):return f'IndexedEnabling/{v}/{n}/Parameter {I[k]}'
def art(fn,x,y,w,h,cond=()):assert (A/fn).exists(),fn;return child('Image',dict(version=2,imageType='Regular',colour='0',image=fn),x,y,w,h,cond)
def solid(c,x,y,w,h):return child('Image',dict(version=2,imageType='Regular',colour=c,image=''),x,y,w,h)
def strip(fn,n,x,y,w,h,cond=()):return child('Image',dict(version=2,imageType='FilmStrip',colour='0',image=fn,numFrames=n,handleName='Data',animated=False),x,y,w,h,cond)
def action(h,ev='Mouse Down'):return {'version':2,'onAction':ev,'handler':h,'handleName':'Data','additionalData':'','handle remapping':{'version':1,'map':[]}}
TOG=[action('Toggle Switch'),action('Toggle Switch','Enter Pressed')];QL=[action('Q-Link')]
def local(parts,actions=(),tag='c'):
 n=f'{tag}{len(defs)}';clear=dict(version=1,colour='0',image='')
 defs.append(dict(key=n,value=dict(version=4,actions=list(actions),backgroundData=dict(version=1,focussed=clear,unfocussed=clear),ignoreMousePresses=not actions,disableCoarseDataWheel=False,repeats=1,hideQLinkBounds=True,componentsData=parts)));return n
def once(q,f):
 if q not in DEF:DEF[q]=f()
 return DEF[q]
def place(kind,key,x,y,w,h,cond=(),focus='Yes'):c=child(kind,dict(version=1,handleName='Data'),x,y,w,h,cond,focus);c['handle remapping']['map']=[dict(key='Data',value=f'Parameter {I[key]}')];return c
def sur(c,key):c['handle remapping']['map']=[dict(key='Data',value=f'Parameter {I[key]}')];return c
def label(x,y,w,h,n,j='horizontallyCentred verticallyCentred',c='ff203745'):return child('Label',dict(version=1,textStyle=dict(version=1,font=dict(version=1,name='Titillium Web',style='Regular',height=float(n)),colour=c,justification=j,case='Original'),type='Value',handleName='Data'),x,y,w,h)
def texte(key,x,y,w,h,n=22,j='horizontallyCentred verticallyCentred',cond=()):return place(once(('t',w,h,n,j),lambda:local([label(0,0,w,h,n,j)],(),'txt')),key,x,y,w,h,cond,'No')
def ring(w,h,r=9):
 fn=f'focus_{w}_{h}_{r}.png'
 if not (A/fn).exists():
  k=4;im=Image.new('RGBA',(w*k,h*k));ImageDraw.Draw(im).rounded_rectangle((k,k,(w-1)*k-1,(h-1)*k-1),radius=r*k,outline='#15232f',width=2*k);im.resize((w,h),Image.Resampling.LANCZOS).save(A/fn)
 c=art(fn,0,0,w,h);c['bounds']['whenVisible']='WhenFocussed';return c
Image.new('RGBA',(8,1024)).save(A/'touch.png')
def touch(w,h,o='Vertical'):return child('Knob',dict(version=5,knobType='FilmStrip',filmStrip='touch.png',numFrames=127,invert=False,dragOrientation=o,handleName='Data'),0,0,w,h)
def dial(d,cy,cond=(),W=None,dv=0):  # le nom est dans l'image de fond (ou une image commutée) ; aucune coordonnée négative (refusée par la Force)
 key,_,cx,k,r,b=d;w,h=DW[r];W=W or (136 if r==38 else 58);n=22 if r==38 else 15;T=72 if r==38 else DY;H=144 if r==38 else 104
 return place(once(('dial',k,r,b,W,dv),lambda:local([strip(f'dial_{k}{r}{"b" if b else ""}.png',129,max(0,(W-w)//2),T-DY,w,h),label(0,T+r+4+dv,W,26,n),ring(W,H,12),touch(W,H)],QL,'dial')),key,cx-W/2,cy-T,W,H,cond)
def face(w,h,t,on=0,c='b',n=18,dd=0):fn=face_png(w,h,t,int(on),c,n,dd);assert (A/fn).exists(),('relancer facade_assets.py',w,h,t,on,c,n,dd);return fn
def press(key,faces,x,y,w,h,cond=()):return place(local([art(f,0,0,w,h,c) for f,c in faces]+[ring(w,h-2)],TOG,'press'),key,x,y,w,h,cond)
def two(key,T,x,y,w,h,c='g',lit=(0,1),n=18,cond=()):return press(key,[(face(w,h,t,lit[i],c,n),[gate(key,i)]) for i,t in enumerate(T)],x,y,w,h,cond)
def momentane(key,t,x,y,w,h,c='y',n=18,cond=()):return press(key,[(face(w,h,t,i,c,n),[gate(key,i)]) for i in (0,1)],x,y,w,h,cond)
def opt(w,h,T,i,c='b',n=18,N=0,on=None,off=None):return once(('opt',w,h,T[i],N or len(T),i,c,on),lambda:local([child('Button',dict(version=2,onImage=on or face(w,h,T[i],1,c,n),offImage=off or face(w,h,T[i],0,c,n),buttonId=i,numButtonsInGroup=N or len(T),handleName='Data',gestureBehaviour='Instant'),0,0,w,h,(),'Yes')],QL,'opt'))
def groupe(key,T,x,y,w,h,dx,dy=0,c='b',n=18,cond=()):return [place(opt(w,h,T,i,c,n),key,x+i*dx,y+i*dy,w,h,cond) for i in range(len(T))]
# ---------- listes : le bouton montre la valeur et ouvre son panneau ----------
def liste(p,l,key,x,y):
 w,h=LISTS[key];T=OPTS(key);n=len(T);flag=key+'__open';F=lambda t,o:face(w,h,t,o,'b',18 if len(t)<14 else 16,1)
 p.append(press(flag,[(F(t,0),[gate(key,i,n)]) for i,t in enumerate(T)],x,y,w,h))
 c,r,pw,ph=panel_size(n);px=min(max(20,x+w//2-pw//2),1260-pw);py=y+h+6 if y+h+6+ph<=622 else max(6,y-6-ph);op=[gate(flag,1)]
 l.append(place(once(('voile',),lambda:local([solid('7004070d',0,0,1280,628)],TOG,'voile')),flag,0,0,1280,628,op,'No'))
 l.append(place(local([art(F(t,1),0,0,w,h,[gate(key,i,n)]) for i,t in enumerate(T)],(),'haut'),key,x,y,w,h,op,'No'))
 l.append(place(once(('pan',pw,ph,TITLES[key]),lambda:local([art(panel_png(pw,ph),0,0,pw,ph),art(titre_png(TITLES[key]),24,8,420,40)],QL,'panneau')),flag,px,py,pw,ph,op,'No'))
 l.extend(place(opt(170,44,T,i,'e',17 if len(T[i])<13 else 15,n),key,px+24+i%c*182,py+62+i//c*56,170,44,op) for i in range(n))
 l.append(press(flag,[(face(160,44,'CLOSE',1,'b',17),())],px+(pw-160)//2,py+66+r*56,160,44,op))
# ---------- courbes : planches de traits (mêmes numéros que src/facade.h) ----------
def planche():
 """Trait (alpha) et dessous (alpha) de chaque numéro, sur une colonne de CW px et une bande de BH px (+ OVER au-dessus et au-dessous)."""
 L,k,H,O,W=LEV,3,BH,OVER,CW;T=H+2*O;line=Image.new('L',(W,T*STRIP));fill=Image.new('L',(W,T*STRIP));py=lambda i:i*(H-1)/(L-1)
 def seg(f,x0,y0,x1,y1,av=None,ap=None):
  t=Image.new('L',(W*k,T*k));u=Image.new('L',(W*k,T*k));d=ImageDraw.Draw(t);e=ImageDraw.Draw(u)
  Yk=lambda y:(min(H,max(0,y+.5))+O)*k;q=[(0,Yk(0 if av else H)),(x0*k,Yk(0 if av else H))] if av is not None else []
  q+=[(x0*k,Yk(y0)),(x1*k,Yk(y1))]+([(x1*k,Yk(0 if ap else H)),(W*k,Yk(0 if ap else H))] if ap is not None else [])
  e.polygon([(q[0][0],(H+O)*k)]+q+[(q[-1][0],(H+O)*k)],fill=255);e.rectangle((0,0,W*k,O*k-1),fill=0);e.rectangle((0,(H+O)*k,W*k,T*k),fill=0)
  dx,dy=x1-x0,y1-y0;m=2/max(1,math.hypot(dx,dy))
  d.line([((x0-dx*m)*k,(y0-dy*m+.5+O)*k),((x1+dx*m)*k,(y1+dy*m+.5+O)*k)],fill=255,width=round(2.4*k))
  line.paste(t.resize((W,T),Image.Resampling.BOX),(0,f*T));fill.paste(u.resize((W,T),Image.Resampling.BOX),(0,f*T))
 f=0;X=lambda i:i*W/6
 for a in range(L):
  for b in range(L):seg(f,0,py(a),W,py(b));f+=1
 for side in (0,1):
  for a in range(L):
   for x in range(7):seg(f,0,py(a),max(.01,X(x)),side*H,None,side==0);f+=1
 for side in (0,1):
  for a in range(L):
   for x in range(7):seg(f,min(W-.01,X(x)),side*H,W,py(a),side==0,None);f+=1
 for side in (0,1):
  for a in range(7):
   for b in range(7):seg(f,X(a),side*H,X(b),(1-side)*H,side==0,side==1);f+=1
 assert f==BLANK;fill.paste(255,(0,FULL*T+O,W,FULL*T+O+H));return line,fill
cache=[B/f'build/planche-{n}-{LEV}-{BH}-{CW}-{OVER}.png' for n in ('trait','dessous')]
if all(c.exists() for c in cache):LINE,FILL=(Image.open(c).convert('L') for c in cache)
else:
 LINE,FILL=planche()
 for c,i in zip(cache,(LINE,FILL)):i.save(c)
def couche(c,alpha,a):return Image.merge('RGBA',(*(Image.new('L',alpha.size,int(c[i:i+2],16)) for i in (1,3,5)),alpha.point(lambda v:round(v*a))))
def teinte(lc,la,fc,fa):return Image.alpha_composite(couche(fc,FILL,fa),couche(lc,LINE,la))   # trait par-dessus le dessous
def atlas(fn,*couches):
 out=Image.new('RGBA',(CW,sum(c.height for c in couches)));y=0
 for c in couches:out.paste(c,(0,y));y+=c.height
 out.save(A/fn,optimize=True)
CHAMP,ENCRE_C,T1,T2='#C4D2DD','#203745','#A5650F','#22627C'
mix=lambda a,b,t:'#'+''.join(f'{round(int(a[i:i+2],16)*(1-t)+int(b[i:i+2],16)*t):02X}' for i in (1,3,5))
atlas('t3d.png',teinte('#4F6B7D',.7,CHAMP,1));atlas('t3d_or.png',teinte(T1,1,mix(CHAMP,T1,.18),1))   # vue 3D : gris ; orange par-dessus sur la rangée t3d_hot
atlas('c_or.png',teinte(T1,1,T1,.18));atlas('c_bleu.png',teinte(T2,1,T2,.2));atlas('c_encre.png',teinte(ENCRE_C,1,ENCRE_C,.14))
def tuile(fn,n):return once(('tuile',fn),lambda:local([child('Knob',dict(version=5,knobType='FilmStrip',filmStrip=fn,numFrames=n,invert=False,dragOrientation='Vertical',handleName='Data'),0,0,CW,BH+2*OVER)],(),'tuile'))
def courbe(p,fmt,fn,cols,bands,x,y,cond=()):
 for b in range(bands):
  for c in range(cols):p.append(place(tuile(fn,STRIP),fmt.format(b=b,c=c),x+c*CW,y+b*BH-OVER,CW,BH+2*OVER,cond,'No'))
# ---------- repères : curseur horizontal sans piste (X), une rangée par niveau de Y ----------
def repere(p,fn,kx,ky,zone,rows,tw,th,cond=()):
 x,y,w,h=zone;t=f'track_{w+tw}_{th}.png'
 if not (A/t).exists():Image.new('RGBA',(w+tw,th)).save(A/t)
 s=once(('rep',fn,w,tw,th),lambda:local([child('Slider',dict(version=3,sliderType='TrackAndThumb',direction='Horizontal',thumbImage=fn,thumbTrackVisible=False,revealedImage=t,handleName='Data'),0,0,w+tw,th)],(),'rep'))
 for r in range(rows):p.append(place(s,kx,x-tw/2,y+h*(1-r/(rows-1))-th/2,w+tw,th,[gate(ky,r,rows)]+list(cond),'No'))
def carte(p,m,rows,motion=False):  # SPACE : croix, point du son et comète seulement ; MOTION : aussi les 12 points et l'anneau
 z=map_zone(m)
 for i in range(12 if motion else 0):repere(p,f'dotm{i}.png',f'pdot{i}_x',f'pdot{i}_y',z,rows,30,30,[gate(f'pdot{i}_on',1)])
 if motion:repere(p,'anneau.png','path_selected_x','path_selected_y',z,rows,44,44)
 repere(p,'croix.png','x','y',z,rows,34,34)
 for c in reversed(range(3)):repere(p,f'comete{c}.png',f'com{c}_x',f'com{c}_y',z,rows,22,22)   # comète : positions passées du son
 repere(p,'curseur.png','cur_x','cur_y',z,rows,22,22)
# ---------- pages ----------
def base(n):return [art(f'bg_{n}.png',0,0,1280,628)]
def p_space():  # maquette v2
 p,l=base('space'),[];p+=[dial(d,SPACE_Y) for d in SPACE]
 for r in reversed(range(DIMS['T3R'])):  # de l'arrière vers l'avant : l'avant cache l'arrière
  x0,y0=T3X+r*T3DX,T3FRONT-r*T3DY;kn=lambda fn,cond=():child('Knob',dict(version=5,knobType='FilmStrip',filmStrip=fn,numFrames=STRIP,invert=False,dragOrientation='Vertical',handleName='Data'),0,0,CW,BH+2*OVER,cond)
  t=once(('t3d',r),lambda:local([kn('t3d.png'),kn('t3d_or.png',[gate('t3d_hot',r,DIMS['T3R'])])],(),'t3d'))
  p+=[place(t,f't3d{r}_{c}',x0+c*CW,y0-OVER,CW,BH+2*OVER,(),'No') for c in range(DIMS['T3C'])]
 p+=[art('nombar.png',26,567,580,46),texte('load_status',40,567,560,46,23,'left verticallyCentred')]
 p.append(press('import_open',[(face(150,50,'IMPORT',i,'y'),[gate('import_open',i)]) for i in (0,1)],660,567,150,50))
 courbe(p,'wnow{c}','c_or.png',DIMS['CWC'],1,*WAVE_AT);carte(p,MAP_SPACE,24)
 imp(l);return p+l
def imp(l):  # explorateur d'import (au-dessus de tout)
 op=[gate('import_open',1)];x,y,w,h=180,60,920,500
 l.append(place(once(('voile',),lambda:local([solid('7004070d',0,0,1280,628)],TOG,'voile')),'import_open',0,0,1280,628,op,'No'))
 l.append(place(local([art(panel_png(w,h),0,0,w,h),art(titre_png('IMPORT WAVETABLE'),24,8,420,40)],QL,'panneau'),'import_open',x,y,w,h,op,'No'))
 l.append(texte('browse_path',x+24,y+54,w-48,32,21,'left verticallyCentred',op))
 row=local([art('entree.png',0,0,872,40),label(14,0,844,40,22,'left verticallyCentred'),ring(872,40)],TOG,'entree')
 l+=[place(row,f'browse_item{i}',x+24,y+92+i*46,872,40,op) for i in range(6)]
 l+=[texte('browse_page',x+600,y+372,296,30,20,'right verticallyCentred',op),texte('import_status',x+24,y+372,560,30,20,'left verticallyCentred',op)]
 for k,t,dx,bw in (('browse_root','DISKS',24,132),('browse_user','USER',164,132),('browse_up','UP',304,100),('browse_prev','PREVIOUS',412,132),('browse_next','NEXT',552,132)):l.append(momentane(k,t,x+dx,y+426,bw,44,'y',17,op))
 l.append(press('import_open',[(face(160,44,'CLOSE',1,'b',17),())],x+w-184,y+426,160,44,op))
def p_motion():
 p,l=base('motion'),[];carte(p,MAP_MOTION,24,True)
 for i in range(12):
  x,y=34+i%6*72,509+i//6*54;p.append(place(opt(64,48,[str(k+1) for k in range(12)],i,on=f'pt{i}_1.png',off=f'pt{i}_0.png'),'point_select',x,y,64,48))
  p.append(art('pt_vide.png',x,y,64,48,[gate(f'pdot{i}_on',0)]))
 p+=[dial(d,MOT_Y[0]) for d in MOT_PATH]+[dial(d,MOT_Y[1]) for d in MOT_ORBIT]+[dial(d,MOT_Y[2]) for d in MOT_POINT]
 p+=[art(f'ptitre{i}.png',e5(1)+15,343,30,146,[gate('point_select',i,12)]) for i in range(12)]
 p+=[momentane('add_point','ADD POINT',round(c5(3)-80),380,160,50),momentane('remove_point','REMOVE',round(c5(3)-80),436,160,50)]
 p+=groupe('path_mode',['FIXED','ONE SHOT','LOOP','PING-PONG'],round(e5(1)+5),499,178,50,190)
 courbe(p,'mtx{c}','c_or.png',DIMS['MTC'],1,*MOT_AT);courbe(p,'mty{c}','c_bleu.png',DIMS['MTC'],1,*MOT_AT);return p+l
def enveloppe(p,pre,col,x,y):  # comme πMenT : poignées natives transparentes, 4 poignées à nous (A, D, S, R) par-dessus
 c='ff'+col[1:].lower();z='00000000'
 H=dict(delayHandle='Invalid',holdHandle='Invalid',level1Handle='Invalid',attackHandle='Attack',decayHandle='Decay',sustainHandle='Sustain',releaseHandle='Release',attackShapeHandle='Invalid',decay1ShapeHandle='Invalid',decayShapeHandle='Invalid',releaseShapeHandle='Invalid')
 e=child('Envelope',dict(version=1,envelopeType='AHDSR',envelopeStyle='WithoutHeader',envelopeName='',backgroundColour=z,scaleColour=z,lineColour=c,fillColour='2c'+col[1:].lower(),highlightColour=z,lineWidth=2,handleWidth=HW,handleHeight=HW,handleShape='Circle',handleLineWidth=2,handleLineColour=z,handleFillColour=z,handleTextColour=z,handleLineWidthOnPressed=2,handleLineColourOnPressed=z,handleFillColourOnPressed=z,handleTextColourOnPressed=z,handleArrowLineColourOnPressed='',handleArrowFillColourOnPressed='',**H,forceHideShapeHandles=True,forceCurveShape=0.),x,y,EW,EH,(),'No')
 e['bounds']['showWhenDataModelInvalid']='Show';e['handle remapping']['map']=[dict(key=q,value=f'Parameter {I[pre+"_"+s]}') for q,s in (('Attack','attack'),('Decay','decay'),('Sustain','sustain'),('Release','release'))];p.append(e)
 def pt(fn,key,seg,px,py,cond=()):  # poignée : curseur horizontal sans piste, course de seg segments ; laisse passer le toucher vers l'enveloppe
  w=seg*U+HW;p.append(place(once(('h',fn,seg),lambda:local([child('Slider',dict(version=3,sliderType='TrackAndThumb',direction='Horizontal',thumbImage=fn,thumbTrackVisible=False,revealedImage='',handleName='Data'),0,0,w,HW,(),'No')],(),'pt')),key,px,py,w,HW,cond,'No'))
 n=(EH-HW)//2+1
 for i in range(n):  # hauteur du palier : une rangée par pas de 2 px, une seule visible
  g=[gate(pre+'_sustain',i,n)];yy=y+EH-HW-2*i;pt('h_carre.png',pre+'_dx',2,x,yy,g);pt('h_rond.png',pre+'_dx',2,x+U//2,yy,g)
 pt('h_carre.png',pre+'_attack',1,x,y);pt('h_carre.png',pre+'_rx',3,x+U,y+EH-HW)
def p_filter():
 p,l=base('filter'),[];p+=[dial(d,FIL_Y[0]) for d in FILTER]+[dial(d,FIL_Y[1]) for d in ENVS]
 p+=groupe('filter_model',['BYPASS','MS MK1','MS MK2'],20,346,148,48,156)
 courbe(p,'fr{b}_{c}','c_encre.png',DIMS['FRC'],DIMS['FRB'],*RESP_AT)
 for i,(k,c) in enumerate((('amp',T1),('filter',T2))):enveloppe(p,k,c,*ENV_AT(i))
 return p+l
def p_lfo():
 p,l=base('lfo'),[]
 for j,fn in ((1,'c_or.png'),(2,'c_bleu.png')):
  x0=LX[j-1];k=f'lfo{j}_';p+=[two(k+'on',['ON','ON'],x0+100,52,90,50,'g'),two(k+'sync',['HZ','SYNC'],x0+436,52,82,50,'g',(1,1)),two(k+'reset',['NOTE','NOTE'],x0+524,52,82,50,'g',n=17)];liste(p,l,k+'wave',x0+198,52)
  W=[[gate(k+'wave',w,11)] for w in range(11)]
  for w in range(11):
   lay=layout(w);row=lfo_row(j,lay);mini=lay==7
   p.append(art(f'nm{j}_{lay}.png',x0,(MINI_Y-30 if mini else LFO_Y-53)-21,615,30,W[w]))
   p+=[dial(d,MINI_Y if mini else LFO_Y,W[w],W=None if mini else (100 if len(row)>5 else None)) for d in row]
  bx,by=LFO_AT(j);courbe(p,f'lfo{j}c{{b}}_{{c}}',fn,DIMS['LFC'],DIMS['LFB'],bx,by)
 return p+l
def p_mod():
 p,l=base('mod'),[]
 for i in range(8):
  x,y=20+i//4*625,39+i%4*147;liste(p,l,f'mod{i}_source',x+58,y+46);liste(p,l,f'mod{i}_dest',x+284,y+46)
  p.append(dial((f'mod{i}_amount','',x+557,'cop',38,1),y+70,W=100,dv=-4))
 return p+l
def p_arpplay():  # maquette v2
 p,l=base('arpplay'),[];liste(p,l,'arp_mode',36,102)
 for i,k in enumerate(('arp_rate','arp_repeats','arp_retrig')):liste(p,l,k,36+i*200,244)
 p+=[dial(d,ARP_Y) for d in ARP]+[dial(d,PLAY_Y) for d in PLAY]
 p+=groupe('play_mode',['POLY','MONO','LEGATO'],666,102,186,56,196)
 p+=[two('arp_latch',['LATCH','LATCH'],700,470,220,56,'g'),momentane('panic','PANIC',990,470,220,56,'y')]
 return p+l
PAGES=[('SPACE',p_space,[d[0] for d in SPACE]),('MOTION',p_motion,[d[0] for d in MOT_PATH+MOT_ORBIT+MOT_POINT]),('FILTER / ENV',p_filter,[d[0] for d in FILTER+ENVS]),
 ('LFO',p_lfo,[f'lfo{j}_{s}' for j in (1,2) for s in ('rate','depth','offset','phase','extra0','extra1')]),('MOD',p_mod,[f'mod{i}_amount' for i in range(8)]),
 ('ARP / PLAY',p_arpplay,[d[0] for d in ARP+PLAY])]
# Diagnostic (PMORPH_ORDER=4,5,2,1,3,0) : change l'ordre des onglets pour savoir quelle page bloque l'affichage sur la Force.
if os.environ.get('PMORPH_MINI'):  # Diagnostic : une seule page (fond, un potard, un texte)
 PAGES=[('TEST',lambda:base('space')+[dial(SPACE[0],SPACE_Y),texte('load_status',40,567,560,46,23,'left verticallyCentred')],['x'])]
if os.environ.get('PMORPH_ORDER'):PAGES=[PAGES[int(i)] for i in os.environ['PMORPH_ORDER'].split(',')]
# Diagnostic : PMORPH_ORDER=4,5,2 ne garde que MOD, ARP / FX et FILTER / ENV.
tabs=[];ql=[]
for i,(t,f,keys) in enumerate(PAGES):
 c=f()
 for q in c:x,y,w,h=map(int,q['bounds']['bounds'].split());assert x>=0 and y>=0 and x+w<=1280 and y+h<=628,(t,q['componentData']['type'],x,y,w,h)
 tabs.append(dict(version=3,tabName=t,fnKeyIndex=i,fnKeySubIndex=0,qlinkBoundsData=['0 0 0 0'],componentName=local(c,(),'page'),initialSize='0 0 1280 628',scale=1.))
 m={f'Q-Link {q}':-1 for q in range(1,17)}
 for q,k in zip([13,9,5,1,14,10,6,2,15,11,7,3,16,12,8,4],keys):m[f'Q-Link {q}']=I[k]
 ql.append({'Tab':i+1,'SubTab':1,'Bank Direction':'Column','Q-Links':m})
J={'pageData':{'version':1,'info':{'version':1,'type':'CompleteDescription'},'componentDefinitions':{'version':1,'importFiles':['/usr/share/Akai/Content/Synths/Generic/Generic Knob Overlay.json','/usr/share/Akai/Content/Synths/Generic/Generic Menu Overlay.json'],'localComponentDefinitions':defs},'tabs':tabs}}
for n in ('Q-Links.json','Q-Links - 8by1.json','Q-Links - 4by4.json'):(A/n).write_text(json.dumps({'version':4,'info':{'version':1,'type':'CompleteDescription'},'Screen Mode Q-Links':{'version':4,'map':ql},'Program Mode Q-Links':ql[0]['Q-Links']},indent=1))
(OUT/'version.xml').write_text(f'<plugincontent version="1.0"><identifier>Timo.vst.πmorph</identifier><version>{VERSION}.0</version></plugincontent>\n')
refs=[];regular=set()
def walk(x):
 if isinstance(x,dict):
  if x.get('type')=='Image' and isinstance(x.get('data'),dict) and x['data'].get('imageType')=='Regular' and x['data']['image']:regular.add(x['data']['image'])
  for k,v in x.items():
   if isinstance(v,str) and v.endswith('.png'):refs.append((x,k))
   else:walk(v)
 elif isinstance(x,list):
  for v in x:walk(v)
walk(J)
for n in regular:  # Gen2 : petites images agrandies vers le bas
 im=Image.open(A/n)
 if im.width*im.height<6400:im=im.convert('RGBA');c=Image.new('RGBA',(im.width,math.ceil(6400/im.width)));c.paste(im,(0,0));c.save(A/n)
by={};canon={}
for n in sorted({o[k] for o,k in refs}):canon[n]=by.setdefault(hashlib.sha256((A/n).read_bytes()).digest(),n)
for o,k in refs:o[k]=canon[o[k]]
used=set(canon.values());mem=0
for f in A.glob('*.png'):
 if f.name not in used:f.unlink()
 else:
  with Image.open(f) as im:mem+=im.width*im.height*4
def positif(x):  # la Force n'affiche rien si une coordonnée est négative (09/12/2026)
 if isinstance(x,dict):
  b=x.get('bounds')
  if isinstance(b,dict):assert all(float(v)>=0 for v in b['bounds'].split()),b['bounds']
  [positif(v) for v in x.values()]
 elif isinstance(x,list):[positif(v) for v in x]
positif(J)
def entiers(x,k=''):  # la Force n'affiche rien si une épaisseur est décimale (2.4) : entiers seulement, sauf ceux de πMenT (09/12/2026)
 if isinstance(x,dict):[entiers(v,kk) for kk,v in x.items()]
 elif isinstance(x,list):[entiers(v,k) for v in x]
 elif isinstance(x,float):assert k in ('scale','height','forceCurveShape'),(k,x)
entiers(J)
def composants(J):  # charte §15 : 700 composants par page au plus (craquements et lenteurs au-delà, 09/12/2026)
 P=J['pageData'];D={d['key']:d['value'] for d in P['componentDefinitions']['localComponentDefinitions']}
 return [(t['tabName'],len(D[t['componentName']]['componentsData'])) for t in P['tabs'] if t['componentName'] in D]
pages=composants(J);print('Composants par page : '+', '.join(f'{n} {c}' for n,c in pages))
assert all(c<=700 for n,c in pages),'plus de 700 composants sur une page (charte §15)'
(A/'TUI.json').write_text(json.dumps(J,ensure_ascii=False,separators=(',',':')))
print(f'Skin : {len(defs)} définitions, {len(used)} images, {mem/1048576:.1f} Mio RGBA, TUI {(A/"TUI.json").stat().st_size//1024} Kio')
