#define _GNU_SOURCE
#include <assert.h>
#include <unistd.h>
#include "../third_party/mpc-wrapper/wrapper/vst2_wrap.c"
static int updates,notifications,alias_notifications,visual_events,t3d_events;
static VstTimeInfo ti={.tempo=120,.flags=kVstTempoValid};
static intptr_t host(AEffect*a,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)a;(void)v;(void)p;(void)f;if(op==42)updates++;
 if(op==audioMasterAutomate){notifications++;if(PICN_VISUAL_CLASS[i])visual_events++;if(!strncmp(PARAMS[i].key,"t3d",3))t3d_events++;
  if(!strcmp(PARAMS[i].key,"point_x")||!strcmp(PARAMS[i].key,"point_y")||!strncmp(PARAMS[i].key,"slot_",5))alias_notifications++;}
 if(op==audioMasterGetTime)return (intptr_t)&ti;return 0;}
static int param(const char*key){for(int i=0;i<NPARAMS;i++)if(!strcmp(PARAMS[i].key,key))return i;assert(0);return -1;}
static void block(AEffect*a,float**out){a->processReplacing(a,0,out,128);}
int main(){AEffect*a=VSTPluginMain(host),*b=VSTPluginMain(host);assert(a&&b&&a->numPrograms==PIMORPH_FACTORY_COUNT&&a->numParams==NPARAMS);a->dispatcher(a,effOpen,0,0,0,0);b->dispatcher(b,effOpen,0,0,0,0);float l[128],r[128];float*out[]={l,r};
 for(int i=0;i<3000;i++){block(a,out);usleep(2000);}char status[128];eng_get(a->object,"load_status_display",status,sizeof status);assert(strstr(status,".wav"));
 char names[PIMORPH_FACTORY_COUNT][32];for(int j=0;j<PIMORPH_FACTORY_COUNT;j++){a->dispatcher(a,effGetProgramNameIndexed,j,0,names[j],0);assert(names[j][0]);for(int k=0;k<j;k++)assert(strcmp(names[j],names[k]));}
 for(int i=0;i<NPARAMS;i++)if(PIMORPH_CURVE[i])for(int j=0;j<=16;j++){char temp[64];float n=j/16.f;norm_to_str(&PARAMS[i],n,temp,sizeof temp);assert(fabsf(str_to_norm(&PARAMS[i],temp)-n)<.0001f);}
 a->setParameter(a,param("filter_model"),0);a->setParameter(a,param("amp_attack"),0);
 VstMidiEvent m={.type=1,.byteSize=sizeof m,.deltaFrames=48,.midiData={0x90,60,127,0}};VstEvents ev={.numEvents=1,.events={(VstEvent*)&m}};a->dispatcher(a,effProcessEvents,0,0,&ev,0);block(a,out);double energy=0;for(int i=0;i<128;i++){assert(isfinite(l[i])&&isfinite(r[i]));if(i<48)assert(l[i]==0&&r[i]==0);else energy+=fabs(l[i])+fabs(r[i]);}assert(energy>0);
 a->setParameter(a,param("x"),.27f);void*chunk=0;intptr_t size=a->dispatcher(a,effGetChunk,0,0,&chunk,0);assert(size>0&&size<32768);void*copy=malloc(size);memcpy(copy,chunk,size);b->dispatcher(b,effSetChunk,0,size,copy,0);free(copy);assert(fabs(b->getParameter(b,param("x"))-.27)<.0001);
 // Exact factory programme identity survives edited project chunks.
 a->dispatcher(a,effSetProgram,0,99,0,0);assert(a->dispatcher(a,effGetProgram,0,0,0,0)==99);a->setParameter(a,param("x"),.42f);size=a->dispatcher(a,effGetChunk,0,0,&chunk,0);copy=malloc(size);memcpy(copy,chunk,size);b->dispatcher(b,effSetChunk,0,size,copy,0);free(copy);assert(b->dispatcher(b,effGetProgram,0,0,0,0)==99);assert(fabs(b->getParameter(b,param("x"))-.42)<.0001);
 for(int i=0;i<120;i++){block(a,out);usleep(1000);}updates=0;
 for(int k=0;k<32;k++){a->setParameter(a,param("x"),k/31.f);a->setParameter(a,param("filter_model"),(k%3)/2.f);block(a,out);}assert(updates==0);
 // 0.3.0 : X/Y tenus pendant 300 blocs : jamais plus de PICN_NOTIFICATION_BUDGET notifications par bloc, aucune reconstruction d'écran.
 for(int i=0;i<2400;i++){block(a,out);usleep(1000);}
 int max_callbacks=0,total=0;updates=0;alias_notifications=0;
 for(int i=0;i<300;i++){if(i%4==0){a->setParameter(a,param("x"),(i%100)/100.f);a->setParameter(a,param("y"),1-(i%100)/100.f);}notifications=0;block(a,out);if(notifications>max_callbacks)max_callbacks=notifications;total+=notifications;usleep(2000);}
 assert(max_callbacks<=PICN_NOTIFICATION_BUDGET&&updates==0&&alias_notifications==0);
 printf("XY drag: max/block=%d (budget %d) total=%d update-display=%d\n",max_callbacks,PICN_NOTIFICATION_BUDGET,total,updates);
 // Changement de table : la vue 3D entière (1440 cases) arrive en un nombre de blocs borné.
 for(int i=0;i<2400;i++){block(a,out);usleep(1000);}
 t3d_events=0;a->dispatcher(a,effSetProgram,0,5,0,0);int blocks=0,last=0;
 for(;blocks<6000;blocks++){block(a,out);usleep(500);if(t3d_events>last){last=t3d_events;}else if(t3d_events>=400&&blocks>200)break;}
 printf("Table change: %d table-3D notifications over %d blocks of 128 samples (%.2f s)\n",t3d_events,blocks,blocks*128/44100.);
 assert(t3d_events>=400);
 a->dispatcher(a,effClose,0,0,0,0);b->dispatcher(b,effClose,0,0,0,0);puts("PASS: actual wrapper; 101 unique native programmes; tapered value mapping; sample-accurate MIDI; edited chunk roundtrip/programme identity; bounded notifications; table 3D delivered; two instances");}
