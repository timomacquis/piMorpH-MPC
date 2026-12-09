// πMorpH 0.3.0 — affichages de l'interface « façade », calculés hors audio (fil de travail) sauf mention.
// Toutes les courbes utilisent les « bandes partagées » de la charte π : chaque case de 6 px reçoit le numéro
// d'un bout de trait dans une planche commune (scripts/build_facade_skin.py dessine les mêmes numéros).
#pragma once
#include "lfo.h"
#include "../third_party/PolyWerk/dsp/wavetable.h"
#include "filter_response.h"  // linearFilter : réponse réelle des étages du filtre
#include "facade_dims.h"      // généré par scripts/generate.py : colonnes, bandes, hauteurs
#include <array>
#include <algorithm>
#include <cmath>
namespace pimorph { namespace fa {
// ---------- codes des bandes (mêmes numéros que l'atlas de build_facade_skin.py) ----------
constexpr int LEV=72,FRAMES=LEV*LEV+4*LEV*7+98+1,BLANK=FRAMES-1,FULL=FRAMES,STRIP=FRAMES+1;
inline int ty(float v,int H){if(v<0)v=0;if(v>H-1)v=float(H-1);return (int)(v*(LEV-1)/(H-1)+.5f);}
// a, b : hauteurs (px depuis le haut de la bande, H px) aux bords gauche et droit de la colonne
inline int trait(float a,float b,int H){if((a<0&&b<0)||(a>=H&&b>=H))return BLANK;float t0=0,t1=1,d=b-a;
 if(std::fabs(d)>1e-6f){float u=(0-a)/d,v=(H-a)/d;if(u>v)std::swap(u,v);if(u>t0)t0=u;if(v<t1)t1=v;}
 if(t1<=t0)return BLANK;int in=t0>1e-5f,out=t1<1-1e-5f,x0=(int)(t0*6+.5f),x1=(int)(t1*6+.5f);float y0=a+t0*d,y1=a+t1*d;int b0=LEV*LEV,b1=b0+2*LEV*7,b2=b1+2*LEV*7;
 if((out&&!in&&!x1)||(in&&!out&&x0==6))return BLANK;
 if(in&&out)return b2+(y0>H/2.f?49:0)+x0*7+x1;
 if(out)return b0+((y1>H/2.f)*LEV+ty(y0,H))*7+x1;
 if(in)return b1+((y0>H/2.f)*LEV+ty(y1,H))*7+x0;
 return ty(y0,H)*LEV+ty(y1,H);}
// même trait, dessous rempli : FULL pour une bande entièrement sous la courbe
inline int plein(float a,float b,int H){int k=trait(a,b,H);if(k!=BLANK)return k;if(a<0&&b<0)return FULL;if(a>=H&&b>=H)return BLANK;return a+b<H?FULL:BLANK;}
// y : hauteurs en px depuis le haut de la zone de tracé (bands × H), cols + 1 points
template<int C,int NB,int H,class Y> void courbe(int* out,const Y& y){for(int b=0;b<NB;b++)for(int c=0;c<C;c++)out[b*C+c]=plein(y[c]-b*H,y[c+1]-b*H,H);}

// ---------- table d'ondes ----------
inline int tableCols(const pf::Wavetable& t){return (int)std::ceil(std::sqrt(t.frames));}
inline double sampleFrame(const pf::Wavetable& t,int f,double u){f=std::clamp(f,0,t.frames-1);double x=u*(pf::mipLength(0)-1);int i=(int)x;double r=x-i;return t.at(f,0,i)*(1-r)+t.at(f,0,std::min(pf::mipLength(0),i+1))*r;}
// Forme jouée en X / Y : mélange bilinéaire des quatre formes voisines, comme Synth::oscillator.
inline double sampleXY(const pf::Wavetable& t,double px,double py,double u){int cols=tableCols(t),rows=(t.frames+cols-1)/cols;
 double x=std::clamp(px,0.,1.)*(cols-1),y=std::clamp(py,0.,1.)*(rows-1),fx=x-(int)x,fy=y-(int)y;int a=(int)x,b=(int)y,aa=std::min(cols-1,a+1),bb=std::min(rows-1,b+1);
 auto f=[&](int c,int r){return sampleFrame(t,std::min(t.frames-1,r*cols+c),u);};return (f(a,b)*(1-fx)+f(aa,b)*fx)*(1-fy)+(f(a,bb)*(1-fx)+f(aa,bb)*fx)*fy;}
// Indice (0..T3R-1) de la ligne de la vue 3D la plus proche de la forme jouée.
inline int table3dLine(const pf::Wavetable* t,double px,double py){if(!t||t->frames<2)return 0;int cols=tableCols(*t),rows=(t->frames+cols-1)/cols;
 int f=std::min(t->frames-1,(int)std::lround(std::clamp(py,0.,1.)*(rows-1))*cols+(int)std::lround(std::clamp(px,0.,1.)*(cols-1)));return (int)std::lround(double(f)*(T3R-1)/(t->frames-1));}
// Vue 3D : T3R formes réparties sur la table, une bande de T3H px chacune, dessous rempli (occultation des lignes de derrière).
// Codes 0..FULL ; la ligne de la forme jouée est montrée en orange par la peau (paramètre t3d_hot).
using Table3D=std::array<int,T3R*T3C>;
inline Table3D table3d(const pf::Wavetable* t){Table3D o;o.fill(BLANK);if(!t||t->frames<1)return o;
 for(int r=0;r<T3R;r++){int f=t->frames<2?0:(int)std::lround(double(r)*(t->frames-1)/(T3R-1));std::array<float,T3C+1> y;
  for(int c=0;c<=T3C;c++)y[c]=float(T3H/2.-T3A*std::clamp(sampleFrame(*t,f,double(c)/T3C),-1.,1.));
  for(int c=0;c<T3C;c++)o[r*T3C+c]=plein(y[c],y[c+1],T3H);}
 return o;}
// Petite vue de la forme jouée (orange, dessous rempli).
using WaveNow=std::array<int,CWC>;
inline WaveNow waveNow(const pf::Wavetable* t,double px,double py){WaveNow o;o.fill(BLANK);if(!t||t->frames<1)return o;std::array<float,CWC+1> y;
 for(int c=0;c<=CWC;c++)y[c]=float(BH/2.-(BH/2.-4)*std::clamp(sampleXY(*t,px,py,double(c)/CWC),-1.,1.));courbe<CWC,1,BH>(o.data(),y);return o;}

// ---------- LFO : 4 cycles (8 pour les formes aléatoires), départ à PHASE ----------
inline int lfoCycles(int shape){return shape==5||shape==6||shape==8||shape==9?8:4;}
using LfoCurve=std::array<int,LFC*LFB>;
inline LfoCurve lfoCurve(Lfo l,double depth,double offset,double phase){LfoCurve o;l.phase=std::max(0.,phase);l.walk=ModWalk{};std::array<float,LFC+1> y;double H=LFB*BH;
 for(int c=0;c<=LFC;c++){double v=std::clamp(l.sample(double(lfoCycles(l.spec.f[1]))/LFC)*depth+offset,-1.,1.);y[c]=float(4+(1-v)*.5*(H-8));}
 courbe<LFC,LFB,BH>(o.data(),y);return o;}

// ---------- réponse HP → LP (petit signal, comme 0.2.0), axe 20 Hz – 20 kHz, −48 à +18 dB ----------
using Response=std::array<int,FRC*FRB>;
inline Response response(double hp,double hpRes,double lp,double lpRes,int model,double drive){Response o;std::array<float,FRC+1> y;double H=FRB*BH;
 auto h=linearFilter(true,hp,hpRes,model-1),l=linearFilter(false,lp,lpRes,model-1);
 for(int c=0;c<=FRC;c++){double hz=20*std::pow(1000.,double(c)/FRC);double g=model?std::abs(h.response(hz))*std::abs(l.response(hz))*drive:1.;
  double db=std::clamp(20*std::log10(std::max(1e-9,g)),-48.,18.);y[c]=float(3+(18-db)/66*(H-6));}
 courbe<FRC,FRB,BH>(o.data(),y);return o;}

// ---------- MOTION : X et Y de la position sur un aller du trajet (sans orbite) ----------
using Timeline=std::array<int,MTC*2>;
template<class Pos> Timeline timeline(Pos position){Timeline o;std::array<float,MTC+1> yx,yy;
 for(int c=0;c<=MTC;c++){auto p=position(double(c)/MTC);yx[c]=float(4+(1-p.x)*(BH-8));yy[c]=float(4+(1-p.y)*(BH-8));}
 courbe<MTC,1,BH>(o.data(),yx);courbe<MTC,1,BH>(o.data()+MTC,yy);return o;}

}}
