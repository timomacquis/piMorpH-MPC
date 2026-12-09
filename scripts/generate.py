import sys,json,hashlib,math,struct
from config import *
sys.path.insert(0,str(B/'third_party/mpc-wrapper/tools'));import gen_vst
# πMorpH 0.3.0 : liste refaite proprement (Greg, 09/12/2026 : compatibilité des anciens projets abandonnée).
# Ordre : réglages du son (sauvegardés), vues de réglage, actions, chargement de table, ouvreurs de listes, affichages.
P=[]
def musical(f):
 p={k:v for k,v in f.items() if k not in ['unit','options']};p.update(dynamic_display=True,poll=False)
 if f['options']:p['options']=f['options'];p['display']='int'
 if f['key'].endswith(('attack','decay','release','cutoff')):p['taper']='log'
 P.append(p)
# 0.3.0 : DELAY / REVERB retirés (Greg, 09/12/2026) : les effets de la Force s'en chargent.
for f in FIELDS+ARP_FIELDS:musical(f)
SOUND={f['key'] for f in FIELDS+ARP_FIELDS}
# Vues : POINT X/Y suivent SELECT POINT, SOURCE/DEST/AMOUNT suivent MOD SLOT.
for k,name,lo,hi in [('point_x','POINT X',0,100),('point_y','POINT Y',0,100),('slot_source','SOURCE',0,len(SOURCES)-1),('slot_dest','DESTINATION',0,len(DEST)-1),('slot_amount','AMOUNT',-100,100)]:
 p=dict(key=k,name=name,min=lo,max=hi,default=0,dynamic_display=True,poll=False)
 if k=='slot_source':p['options']=SOURCES
 if k=='slot_dest':p['options']=DEST
 P.append(p)
for key in ['add_point','remove_point','panic']:P.append(dict(key=key,name=key.upper(),min=0,max=1,default=0,momentary=True,poll=False))
# Table : état, nom, explorateur d'import.
P.append(dict(key='load_status',name='TABLE STATUS',min=0,max=1,default=0,dynamic_display=True,poll=False))
P.append(dict(key='table_name',name='WAVETABLE',min=0,max=1,default=0,dynamic_display=True,poll=False))
for key in ['import_open','browse_up','browse_root','browse_user','browse_prev','browse_next']+[f'browse_item{i}' for i in range(6)]+['browse_path','browse_page','import_status']:
 P.append(dict(key=key,name=key.upper(),min=0,max=1,default=0,dynamic_display=True,poll=False,momentary=key.startswith('browse_') and key not in ['browse_path','browse_page']))
P.append(dict(key='import_phase',name='IMPORT STATUS',min=0,max=4,default=0,poll=False))
for p in list(P):
 if 'options' in p:P.append(dict(key=p['key']+'__open',name='Options',min=0,max=1,default=0,popup_of=p['key']))
# ---------- affichages de la façade (src/facade.h) : jamais sauvegardés ----------
# Codes de bandes partagées : 0..BLANK trait, FULL dessous rempli ; vue 3D : ligne orange = t3d_hot (une seule notification).
LEV=72;FRAMES=LEV*LEV+4*LEV*7+98+1;BLANK,FULL,STRIP=FRAMES-1,FRAMES,FRAMES+1
D=dict(CW=9,BH=48,T3R=10,T3C=48,T3A=20,CWC=46,LFC=62,LFB=4,FRC=65,FRB=3,MTC=81)   # 0.3.0 allégé : ≤ 700 éléments par page
HEAVY=[];MARK=[]
def vis(key,name,hi,default,heavy=True):P.append(dict(key=key,name=name,min=0,max=hi,default=default,poll=False));(HEAVY if heavy else MARK).append(key)
for r in range(D['T3R']):
 for c in range(D['T3C']):vis(f't3d{r}_{c}','Table 3D',FULL,BLANK)
for c in range(D['CWC']):vis(f'wnow{c}','Wave',FULL,BLANK)
for j in (1,2):
 for b in range(D['LFB']):
  for c in range(D['LFC']):vis(f'lfo{j}c{b}_{c}',f'LFO {j} curve',FULL,BLANK)
for b in range(D['FRB']):
 for c in range(D['FRC']):vis(f'fr{b}_{c}','Filter response',FULL,BLANK)
for a in 'xy':
 for c in range(D['MTC']):vis(f'mt{a}{c}',f'Motion {a.upper()}',FULL,BLANK)
for c in range(3):
 for k in 'xy':vis(f'com{c}_{k}','Comet',100,0,False)
for e in ('amp','filter'):
 for k in ('dx','rx'):vis(f'{e}_{k}','Envelope handle',1000,0,False)
for i in range(12):
 for k in 'xy':vis(f'pdot{i}_{k}','Point marker',100,0,False)
 vis(f'pdot{i}_on','Point marker',1,0,False)
vis('t3d_hot','Table 3D line',D['T3R']-1,0,False)
for k in ['cur_x','cur_y','path_start_x','path_start_y','path_selected_x','path_selected_y']:vis(k,'Marker',100,0,False)
assert len(P)<=4096, 'Force native skin handles must fit indices 0..4095'
keys=[p['key'] for p in P];assert len(set(keys))==len(keys)
(B/'params.lock').write_text('\n'.join(keys)+'\n');(B/'params.json').write_text(json.dumps(P,indent=2)+'\n');(B/'build').mkdir(exist_ok=True)
(B/'src/facade_dims.h').write_text('// Généré par scripts/generate.py : ne pas modifier à la main.\n#pragma once\nnamespace pimorph { namespace fa {\n'+''.join(f'constexpr int {k}={v};\n' for k,v in D.items())+'constexpr int T3H=BH;\n}}\n')
config=dict(name='πMorpH',vendor='Timo',uid='PiMH',version=300,so='pimorph.so',params='params.json',custom_skin=True,cc=False,nrpn=False,defines=dict(SAMPLE_ACCURATE=1,HAS_SONG_POS=1,PARAM_TEXT_MAX=128,MPC_CHUNK_BYTES=32768,PICN_NOTIFICATION_BUDGET=6,MODULE_SUBDIR='"."',PIMORPH_FACTORY_PROGRAMS=1))
(B/'vst.json').write_text(json.dumps(config,ensure_ascii=False,indent=2)+'\n');cfg=gen_vst.load(str(B/'vst.json'));gen_vst.gen_params(cfg,P,str(B/'build/params.h'))
with (B/'build/params.h').open('a') as out:
 out.write('\nstatic const unsigned char PICN_AUTOMATABLE[NPARAMS]={'+','.join('1' if p['key'] in SOUND and p['key'] not in ['point_select','slot_select'] else '0' for p in P)+'};\n')
 # 1 : tracés (non renvoyés au chargement d'un son), 2 : repères légers
 out.write('static const unsigned char PICN_VISUAL_CLASS[NPARAMS]={'+','.join('1' if p['key'] in HEAVY else '2' if p['key'] in MARK else '0' for p in P)+'};\n')
def cstr(s):return json.dumps(s,ensure_ascii=True)
meta=['#pragma once','#include <cstddef>','namespace pmmeta {','struct Param {const char* key;const char* name;double low,high,def;int options;const char* unit;};','static const Param params[]={']
for p in P:
 unit=next((f['unit'] for f in FIELDS+ARP_FIELDS if f['key']==p['key']),'');meta.append('{'+','.join([cstr(p['key']),cstr(p['name']),str(p['min']),str(p['max']),str(p['default']),str(len(p.get('options',[]))),cstr(unit)])+'},')
meta+=['};','constexpr int Count=sizeof(params)/sizeof(params[0]);','constexpr int Canonical='+str(len(FIELDS))+';','// 0.2.0 : paramètres musicaux sauvegardés (FIELDS + ARP_FIELDS, ces derniers en fin de liste)','static const unsigned char canonical[]={'+','.join('1' if p['key'] in {f['key'] for f in FIELDS+ARP_FIELDS+FX_FIELDS} else '0' for p in P)+'};','}'];(B/'build/metadata.h').write_text('\n'.join(meta)+'\n')
from factory_sounds import make_sound,init_sound,state
programs=json.loads((B/'presets/factory-bank.json').read_text());assert len(programs)==101 and programs[0]['name']=='Velvet Field' and programs[-1]['name']=='INIT'
from factory_sounds import validate
for p in programs:validate(p['parameters']);assert p['state']==state(p['filename'],p['parameters'])
header=['#pragma once',f'#define PIMORPH_FACTORY_COUNT {len(programs)}','typedef struct {const char* name;const char* state;} PiMorphFactory;','static const PiMorphFactory PIMORPH_FACTORY[]={']
for p in programs:header.append('{'+cstr(p['name'])+','+cstr(p['state'])+'},')
header.append('};');(B/'build/pimorph_factory_programs.h').write_text('\n'.join(header)+'\n')
(B/'presets/programs.json').write_text(json.dumps(programs,ensure_ascii=False,indent=2)+'\n')
(B/'build/bank_names.h').write_text('#pragma once\nstatic const char* bank_names[]={'+','.join(cstr(p['filename']) for p in programs[:-1])+'};\n')
print('Generated',len(P),'native parameters and',len(programs),'programs')

with (B/'build/params.h').open('a') as out:
 out.write('\nstatic const unsigned char PIMORPH_CURVE[NPARAMS]={'+','.join('1' if p.get('taper')=='log' else '0' for p in P)+'};\n')
 order=sorted(range(len(P)),key=lambda i:P[i]['key'])
 out.write('static const int PICN_PARAM_LOOKUP[NPARAMS]={'+','.join(map(str,order))+'};\n')
