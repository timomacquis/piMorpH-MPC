extern "C" {
#include "../third_party/mpc-wrapper/wrapper/engine.h"
}
#include <cassert>
#include <cmath>
#include <cstring>
#include <string>
#include <thread>
#include <chrono>
#include <iostream>
#include <vector>
#include <algorithm>
#include "../src/facade_dims.h"
using namespace pimorph;
static std::string get(const mpc_engine_t*a,void*p,const char*k){char b[32768];int n=a->get_param(p,k,b,sizeof b);assert(n>0&&n<(int)sizeof b);return b;}
int main(){const auto*a=mpc_engine();void*p=a->create("build");void*q=a->create("build");assert(p&&q);int16_t out[256];
 auto render=[&](void*t,int n){for(int i=0;i<n;i++){a->render(t,out,128);std::this_thread::sleep_for(std::chrono::milliseconds(1));}};
 for(int wait=0;wait<2000&&get(a,p,"load_status_display").find(".wav")==std::string::npos;wait++)render(p,1);assert(get(a,p,"load_status_display").find(".wav")!=std::string::npos);a->set_param(p,"filter_model","0");a->set_param(p,"amp_attack","1");uint8_t note[]={0x90,60,110};a->midi(p,note,3);long long energy=0;for(int i=0;i<30;i++){a->render(p,out,128);for(auto v:out)energy+=(long long)v*v;}assert(energy>10000);
 a->set_param(p,"x","27");a->set_param(p,"point_select","3");a->set_param(p,"point_x","11");assert(get(a,p,"point3_x")=="11");a->set_param(p,"slot_select","2");a->set_param(p,"slot_source","1");assert(get(a,p,"mod2_source")=="1");
 std::string saved=get(a,p,"state");a->set_param(q,"state",saved.c_str());assert(get(a,q,"state")==saved);assert(get(a,q,"state_valid")=="1");
 for(const char*bad:{"PMORPH1\nbank \"../../oops.wav\"\nEND", "PMORPH1\nbank \"Velvet-Field.wav\"\nx nan\nEND", "PMORPH1\nbank \"Velvet-Field.wav\"\nx 15\nx 20\nEND", "PMORPH1\nbank \"Velvet-Field.wav\"\nx 200\nEND"}){a->set_param(q,"state",bad);assert(get(a,q,"state_valid")=="0");assert(get(a,q,"state")==saved);}
 a->set_param(q,"x","99");assert(get(a,p,"x")=="27");assert(get(a,q,"x")=="99");
 uint8_t off[]={0x80,60,0};a->midi(p,off,3);a->set_param(p,"panic","1");a->render(p,out,128);for(auto v:out)assert(v==0);
 for(int i=0;i<20;i++){a->set_param(p,"state",i%2?"PMORPH1\nbank \"Velvet-Field.wav\"\nEND":"PMORPH1\nbank \"Lunar-Wind.wav\"\nEND");render(p,5);}a->set_param(p,"state","PMORPH1\nbank \"Lunar-Wind.wav\"\nEND");render(p,3000);assert(get(a,p,"load_status_display")=="Lunar-Wind.wav");
 // 0.3.0 : affichages de la façade (src/facade.h). Codes : 0..BLANK trait, FULL plein ; vue 3D : ligne orange = t3d_hot.
 const int LEV=72,FRAMES=LEV*LEV+4*LEV*7+98+1,BLANK=FRAMES-1,FULL=FRAMES;
 auto codes=[&](const char*fmt,int n,int m=1){std::vector<int> v;char k[40];for(int b=0;b<m;b++)for(int c=0;c<n;c++){if(strchr(strchr(fmt,'%')+1,'%'))snprintf(k,sizeof k,fmt,b,c);else snprintf(k,sizeof k,fmt,c);v.push_back(std::stoi(get(a,p,k)));}return v;};
 auto t3d=[&](){return codes("t3d%d_%d",fa::T3C,fa::T3R);};
 auto num=[&](const char*k){return std::stod(get(a,p,k));};
 // Attend qu'une condition devienne vraie (le fil de travail publie en différé ; plus lent sous ASan).
 auto until=[&](auto ok){for(int w=0;w<4000&&!ok();w++)render(p,1);return ok();};
 until([&]{for(int k:t3d())if(k!=BLANK)return true;return false;});{auto v=t3d();int drawn=0;for(int k:v){assert(k>=0&&k<=FULL);drawn+=k!=BLANK;}assert(drawn>fa::T3R*fa::T3C/2);}
 auto hotRow=[&](){return (int)num("t3d_hot");};
 a->set_param(p,"path_mode","0");a->set_param(p,"orbit_width","0");a->set_param(p,"orbit_height","0");a->set_param(p,"x","0");a->set_param(p,"y","0");assert(until([&]{return hotRow()==0;}));
 a->set_param(p,"x","100");a->set_param(p,"y","100");assert(until([&]{return hotRow()==fa::T3R-1;}));assert(num("cur_x")==100&&num("cur_y")==100);
 std::cout<<"PASS: vue 3D publiée une fois par table, une seule ligne orange qui suit X/Y\n";
 // Changer de table recalcule la vue 3D.
 auto before=t3d();a->set_param(p,"state","PMORPH1\nbank \"Velvet-Field.wav\"\nEND");for(int w=0;w<3000&&t3d()==before;w++)render(p,1);assert(t3d()!=before);
 // Filtre : la courbe suit ses réglages, pas les autres.
 auto fr=[&](){return codes("fr%d_%d",fa::FRC,fa::FRB);};auto f0=fr();a->set_param(p,"hp_res","60");assert(until([&]{return f0!=fr();}));render(p,300);auto f1=fr();a->set_param(p,"lfo2_depth","66");render(p,150);assert(f1==fr());
 for(int k:fr())assert(k>=0&&k<=FULL);
 // LFO : chaque courbe suit ses propres réglages ; profondeur 0 : ligne plate au milieu.
 auto l1=[&](){return codes("lfo1c%d_%d",fa::LFC,fa::LFB);};auto l2=[&](){return codes("lfo2c%d_%d",fa::LFC,fa::LFB);};
 auto first=l1(),second=l2();a->set_param(p,"lfo2_phase","90");assert(until([&]{return second!=l2();}));render(p,300);assert(first==l1());
 auto s2=l2();auto f1st=l1();a->set_param(p,"lfo1_depth","0");assert(until([&]{return f1st!=l1();}));render(p,300);assert(s2==l2());{auto v=l1();for(int b=0;b<fa::LFB;b++)for(int c=1;c<fa::LFC;c++)assert(v[b*fa::LFC+c]==v[b*fa::LFC]);}
 // MOTION : trajet coupé (FIXED) → deux lignes plates ; LOOP → la courbe X bouge.
 auto mt=[&](){auto x=codes("mtx%d",fa::MTC),y=codes("mty%d",fa::MTC);x.insert(x.end(),y.begin(),y.end());return x;};
 a->set_param(p,"path_mode","0");until([&]{auto v=mt();for(int c=1;c<fa::MTC;c++)if(v[c]!=v[0])return false;return true;});{auto v=mt();for(int c=1;c<fa::MTC;c++)assert(v[c]==v[0]);}a->set_param(p,"path_mode","2");a->set_param(p,"path_depth","80");until([&]{auto v=mt();for(int c=1;c<fa::MTC;c++)if(v[c]!=v[0])return true;return false;});{auto v=mt();bool moves=false;for(int c=1;c<fa::MTC;c++)moves|=v[c]!=v[0];assert(moves);}
 // Forme jouée.
 auto w0=codes("wnow%d",fa::CWC);a->set_param(p,"x","20");a->set_param(p,"y","40");assert(until([&]{return w0!=codes("wnow%d",fa::CWC);}));
 // 0.3.0 : poignées des enveloppes (dx = (A + D) / 2, rx = (A + D + R) / 3, normalisées) et comète (sans note : sur le point du son).
 {double dx0=num("amp_dx");a->set_param(p,"amp_attack","2000");assert(until([&]{return num("amp_dx")>dx0;}));assert(num("amp_rx")<=1000&&num("amp_dx")<=1000);
  render(p,300);for(int c=0;c<3;c++){char kx[24],ky[24];snprintf(kx,24,"com%d_x",c);snprintf(ky,24,"com%d_y",c);assert(num(kx)==num("cur_x")&&num(ky)==num("cur_y"));}}
 // Effets retirés : un ancien état avec dub_* / tv_* reste accepté.
 {std::string old=get(a,p,"state");auto e=old.rfind("END");std::string withFx=old.substr(0,e)+"dub_level 30\ntv_decay 70\n"+old.substr(e);a->set_param(q,"state",withFx.c_str());assert(get(a,q,"state")==old);}
 // Points du trajet et anneau du point choisi : même formule que pathAnchor.
 auto expectSelected=[&](){int s=(int)num("point_select");char kx[32],ky[32];snprintf(kx,sizeof kx,"point%d_x",s);snprintf(ky,sizeof ky,"point%d_y",s);double depth=num("path_depth")/100;
  double ex=std::clamp(num("x")/100+(num(kx)/100-.5)*depth,0.,1.)*100,ey=std::clamp(num("y")/100+(num(ky)/100-.5)*depth,0.,1.)*100;
  assert(std::fabs(num("path_selected_x")-ex)<.06&&std::fabs(num("path_selected_y")-ey)<.06);};
 expectSelected();a->set_param(p,"point_select","5");render(p,600);expectSelected();
 saved=get(a,p,"state");for(const char*k:{"t3d","wnow","lfo1c","fr0","mtx","pdot","cur_"})assert(saved.find(k)==std::string::npos);
 a->set_param(q,"state",saved.c_str());assert(get(a,q,"state")==saved);
 std::cout<<"PASS: filtre, LFO, MOTION, forme jouée, points, poignées d'enveloppe et comète suivent leurs réglages, hors de l'état sauvegardé\n";
 a->destroy(p);a->destroy(q);for(int i=0;i<12;i++){p=a->create("build");a->render(p,out,128);a->destroy(p);}std::cout<<"PASS: native engine, async loading, sound, state roundtrip/invalid state, aliases, isolation, rapid table changes, panic and worker lifecycle\n";
}
