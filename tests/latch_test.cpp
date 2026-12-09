// πMorpH 0.3.0 — LATCH sans arpégiateur (comme πMenT) : notes tenues après relâchement, remplacées par le prochain accord.
extern "C" {
#include "../third_party/mpc-wrapper/wrapper/engine.h"
}
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <thread>
#include <chrono>
static std::string get(const mpc_engine_t*a,void*p,const char*k){static char b[32768];int n=a->get_param(p,k,b,sizeof b);assert(n>0);return b;}
static double level(const mpc_engine_t*a,void*p,int blocks){int16_t out[256];double m=0;for(int i=0;i<blocks;i++){a->render(p,out,128);for(int k=0;k<256;k++)m=std::max(m,(double)std::abs(out[k]));}return m;}
int main(){const auto*a=mpc_engine();void*p=a->create("build");assert(p);int16_t out[256];
 for(int i=0;i<400&&get(a,p,"load_status_display").find("Loading")!=std::string::npos;i++){a->render(p,out,128);std::this_thread::sleep_for(std::chrono::milliseconds(5));}
 a->set_param(p,"amp_attack","1");a->set_param(p,"amp_release","5");a->set_param(p,"amp_sustain","100");a->set_param(p,"arp_mode","0");
 uint8_t on1[3]={0x90,60,100},off1[3]={0x80,60,0},on2[3]={0x90,64,100},off2[3]={0x80,64,0};
 // Sans LATCH : la note s'arrête au relâchement.
 a->midi(p,on1,3);assert(level(a,p,40)>500);a->midi(p,off1,3);level(a,p,60);assert(level(a,p,10)<50);
 // LATCH, ARP arrêté : la note continue après relâchement.
 a->set_param(p,"arp_latch","1");a->midi(p,on1,3);level(a,p,20);a->midi(p,off1,3);level(a,p,60);double held=level(a,p,10);assert(held>500);
 // Une nouvelle note remplace la note tenue, qui reste tenue à son tour.
 a->midi(p,on2,3);a->midi(p,off2,3);level(a,p,60);assert(level(a,p,10)>500);
 // Couper LATCH relâche les notes tenues.
 a->set_param(p,"arp_latch","0");level(a,p,60);assert(level(a,p,10)<50);
 // LATCH puis ARP lancé : les notes tenues sans ARP sont relâchées.
 a->set_param(p,"arp_latch","1");a->midi(p,on1,3);a->midi(p,off1,3);level(a,p,40);a->set_param(p,"arp_mode","1");level(a,p,60);assert(level(a,p,10)<50);
 a->set_param(p,"arp_mode","0");
 // Le réglage est sauvegardé.
 std::string s=get(a,p,"state");assert(s.find("arp_latch 1")!=std::string::npos);
 a->destroy(p);std::printf("PASS: LATCH sans arpégiateur — note tenue après relâchement, remplacée par la suivante, relâchée quand LATCH se coupe ou quand ARP démarre, sauvegardé\n");}
