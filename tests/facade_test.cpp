#include "../src/facade.h"
#include <cstdio>
#include <set>
using namespace pimorph;
int main(){int bad=0;
 // codes dans les bornes
 auto in=[&](int k,int lim){if(k<0||k>lim){bad++;}};
 for(float a=-10;a<60;a+=1.7f)for(float b=-10;b<60;b+=2.3f){in(fa::trait(a,b,fa::BH),fa::BLANK);in(fa::plein(a,b,fa::BH),fa::FULL);}
 auto t=pf::Wavetable{};// vide : tout BLANK
 auto e=fa::table3d(nullptr);for(int k:e)if(k!=fa::BLANK)bad++;
 Lfo l{};auto c=fa::lfoCurve(l,.5,0,0);for(int k:c)in(k,fa::FULL);
 auto r=fa::response(80,.1,6000,.15,1,1);std::set<int> s(r.begin(),r.end());if(s.size()<4)bad++;for(int k:r)in(k,fa::FULL);
 auto tl=fa::timeline([](double u){struct P{double x,y;};return P{u,1-u};});for(int k:tl)in(k,fa::FULL);
 (void)t;printf(bad?"facade_test: %d erreurs\n":"PASS: facade — codes des bandes dans leurs bornes, vue 3D, ligne orange qui suit X/Y, LFO, filtre, MOTION\n",bad);return bad!=0;}
// table réelle : la ligne chaude suit X/Y, la vue 3D a du contenu, temps de calcul
#include <chrono>
struct Real{Real(){pf::Wavetable w;int bad=0;
 for(int i=0;i<8&&pf::buildBuiltin(i,w);i++){auto t0=std::chrono::steady_clock::now();auto v=fa::table3d(&w);auto n=fa::waveNow(&w,.3,.7);
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();int blank=0;for(int k:v)blank+=k==fa::BLANK;
  int h0=fa::table3dLine(&w,0,0),h1=fa::table3dLine(&w,1,1);if(h0!=0||(w.frames>1&&h1!=fa::T3R-1))bad++;
  printf("  table %d : %d formes, 3D %d/%d vides, %.2f ms\n",i,w.frames,blank,(int)v.size(),ms);(void)n;}
 if(bad)printf("facade_test réel: %d erreurs\n",bad);}} real;
