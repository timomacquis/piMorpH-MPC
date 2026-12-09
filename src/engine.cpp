// Native MPC adapter; host work is serialized by the pinned wrapper.
#include "synth.h"
#include "arp.h"
#include <cmath>
#include <cstring>
#include <cstdint>
#include "import_browser.h"
#include "import_wavetable.h"
#include "facade.h"  // 0.3.0 : affichages de la façade
extern "C" {
#include "engine.h"
}
#include "metadata.h"
#include "params.h"
#include "bank_names.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <chrono>
#include <memory>
#include <sstream>
#include <iomanip>
#include <bitset>
#include <string_view>
#include <unordered_map>
#include <cstring>
#include <cstdio>
#include <cstdlib>
using namespace pimorph;
namespace {
constexpr int Banks=sizeof(bank_names)/sizeof(bank_names[0]);
using Values=std::array<double,pmmeta::Count>;
const auto& indexMap(){static const auto map=[](){std::unordered_map<std::string_view,int> m;for(int i=0;i<pmmeta::Count;i++)m.emplace(pmmeta::params[i].key,i);return m;}();return map;}
int id(std::string_view key){auto it=indexMap().find(key);return it==indexMap().end()?-1:it->second;}
const auto& importIndices(){static const auto a=[](){std::array<int,12>a{};const char*names[]={"import_open","import_phase","import_status","table_name","browse_path","browse_page","browse_item0","browse_item1","browse_item2","browse_item3","browse_item4","browse_item5"};for(int i=0;i<12;i++)a[i]=id(names[i]);return a;}();return a;}
// 0.3.0 : numéros des affichages de la façade, dans l'ordre de facade.h.
struct FacadeIdx{std::array<int,fa::T3R*fa::T3C> t3d{};std::array<int,fa::CWC> wave{};std::array<std::array<int,fa::LFC*fa::LFB>,2> lfo{};std::array<int,fa::FRC*fa::FRB> fr{};std::array<int,fa::MTC*2> mt{};std::array<int,6> com{};std::array<int,4> env{};std::array<int,36> dots{};std::array<int,28> dotSrc{};int marks[4]{},cur[2]{},hot=-1;};
const FacadeIdx& fidx(){static const FacadeIdx a=[](){FacadeIdx f;char k[48];
 for(int r=0;r<fa::T3R;r++)for(int c=0;c<fa::T3C;c++){snprintf(k,sizeof k,"t3d%d_%d",r,c);f.t3d[r*fa::T3C+c]=id(k);}
 for(int c=0;c<fa::CWC;c++){snprintf(k,sizeof k,"wnow%d",c);f.wave[c]=id(k);}
 for(int j=0;j<2;j++)for(int b=0;b<fa::LFB;b++)for(int c=0;c<fa::LFC;c++){snprintf(k,sizeof k,"lfo%dc%d_%d",j+1,b,c);f.lfo[j][b*fa::LFC+c]=id(k);}
 for(int b=0;b<fa::FRB;b++)for(int c=0;c<fa::FRC;c++){snprintf(k,sizeof k,"fr%d_%d",b,c);f.fr[b*fa::FRC+c]=id(k);}
 for(int a=0;a<2;a++)for(int c=0;c<fa::MTC;c++){snprintf(k,sizeof k,"mt%c%d","xy"[a],c);f.mt[a*fa::MTC+c]=id(k);}
 for(int c=0;c<3;c++){snprintf(k,sizeof k,"com%d_x",c);f.com[c*2]=id(k);snprintf(k,sizeof k,"com%d_y",c);f.com[c*2+1]=id(k);}
 {const char*e[]={"amp_dx","amp_rx","filter_dx","filter_rx"};for(int i=0;i<4;i++)f.env[i]=id(e[i]);}
 for(int i=0;i<12;i++){snprintf(k,sizeof k,"pdot%d_x",i);f.dots[i*3]=id(k);snprintf(k,sizeof k,"pdot%d_y",i);f.dots[i*3+1]=id(k);snprintf(k,sizeof k,"pdot%d_on",i);f.dots[i*3+2]=id(k);
  snprintf(k,sizeof k,"point%d_x",i);f.dotSrc[4+i*2]=id(k);snprintf(k,sizeof k,"point%d_y",i);f.dotSrc[5+i*2]=id(k);}
 f.dotSrc[0]=id("x");f.dotSrc[1]=id("y");f.dotSrc[2]=id("path_depth");f.dotSrc[3]=id("point_count");
 const char*m[]={"path_start_x","path_start_y","path_selected_x","path_selected_y"};for(int i=0;i<4;i++)f.marks[i]=id(m[i]);
 f.hot=id("t3d_hot");f.cur[0]=id("cur_x");f.cur[1]=id("cur_y");
 for(int v:f.t3d)if(v<0)abort();return f;}();return a;}
inline Point pathAnchor(const Patch&p,int i){return {bound(p.x+(p.points[i].x-.5)*p.pathDepth,0,1),bound(p.y+(p.points[i].y-.5)*p.pathDepth,0,1)};}
struct Snapshot{Values values{};std::string external;unsigned source=1;int bank=0;unsigned revision=0;};
struct Publication{std::shared_ptr<pf::Wavetable> table;std::string external,message;unsigned source=1;std::shared_ptr<const fa::Table3D> t3d;fa::WaveNow wave{};std::array<fa::LfoCurve,2> lfo{};fa::Response response{};fa::Timeline motion{};Point start{},selected{};int bank=0,error=0;unsigned revision=0;};
struct ImportCheck{unsigned serial=0;bool valid=false;std::string path,message;};
struct Instance{
 Synth synth;Arp arp;int liveSamples=0,hot=-1,hotWait=0;struct ArpOut{Synth&s;void noteOn(int n,double v){s.noteOn(n,v);}void noteOff(int n){s.noteOff(n);}};ArpOut arpOut{synth};double hostPpq=0;long samplesSinceSong=0;bool hostPlaying=false;Values p{};std::bitset<pmmeta::Count> changed;int notifyCursor=0,bank=0;unsigned revision=1,publishedRevision=0;int loaded=-1,error=0;bool stateValid=true,wasPlaying=false;
 std::mutex checkMutex;std::string checkPath,selectedPath;bool selectedValid=false;std::atomic<unsigned> checkSerial{0};std::atomic<bool> checkCancel{false},checkEnabled{false};std::atomic<ImportCheck*> checkReady{nullptr},checkRetired{nullptr};
 ImportBrowser browser;std::string requestedPath,externalPath,importMessage;std::atomic<unsigned> sourceSerial{1};bool importing=false;
 std::string directory;std::thread worker;std::atomic<bool> stop{false},cancel{false};std::atomic<int> desiredBank{0};
 std::mutex jobs;Snapshot snapshot;std::atomic<unsigned> requested{0};std::atomic<Publication*> ready{nullptr},retired{nullptr};Publication* active=nullptr;
 int submittedSamples=0;double bend=0;float buffer[256]{};std::array<Point,32> trail{};int trailAt=0;long xyQuiet=1<<30;bool waveHeld=false;  // 0.3.0 : effets retirés ; positions passées (comète)
 // 0.3.0 : LATCH sans arpégiateur, comme πMenT. down = touches enfoncées, held = notes tenues par LATCH.
 std::array<bool,128> latchDown{},latchHeld{};
 bool latchKeyDown()const{for(bool d:latchDown)if(d)return true;return false;}
 void latchRelease(bool keepDown){for(int i=0;i<128;i++)if(latchHeld[i]&&!(keepDown&&latchDown[i])){synth.noteOff(i);latchHeld[i]=false;}}
 Instance(const char*dir):directory(dir?dir:"."){selectedPath.reserve(1024);checkPath.reserve(1024);requestedPath.reserve(1024);externalPath.reserve(1024);snapshot.external.reserve(1024);importMessage.reserve(256);indexMap();importIndices();fidx();for(int i=0;i<pmmeta::Count;i++)p[i]=pmmeta::params[i].def;worker=std::thread([this]{work();});}
 ~Instance(){stop=true;cancel=true;checkCancel=true;if(worker.joinable())worker.join();delete checkReady.exchange(nullptr);delete checkRetired.exchange(nullptr);delete ready.exchange(nullptr);delete retired.exchange(nullptr);delete active;}
 double value(const char*k)const{int i=id(k);return i>=0?p[i]:0;}
 void mark(const char*k){int i=id(k);if(i>=0)changed.set(i);}
 void touch(){revision++;}
 bool validExternal(const std::string& path)const{return !path.empty()&&path.size()<=1024&&path[0]=='/'&&path.find_first_of("\n\r")==std::string::npos;}
 void importStatus(const std::string& text,int phase){importMessage=phase==4?"ERROR : "+text:text;int i=id("import_phase");if(p[i]!=phase){p[i]=phase;changed.set(i);}mark("import_status");}
 void clearSelection(){checkEnabled=false;selectedPath.clear();selectedValid=false;checkCancel=true;checkSerial++;if(!importing)importStatus("Choose a WAV to validate",0);}
 void validateFile(const std::string& path){if(!validExternal(path)){importStatus("Choose an absolute WAV path",4);return;}
  std::unique_lock<std::mutex>l(checkMutex,std::try_to_lock);if(!l)return;
  selectedPath=path;selectedValid=false;checkCancel=true;checkPath=path;checkEnabled=true;checkSerial++;importStatus("CHECKING...",1);
 }
 void importFile(const std::string& path){if(!validExternal(path)){importStatus("Choose an absolute WAV path",4);return;}requestedPath=path;sourceSerial++;cancel=true;importing=true;selectedValid=false;importStatus("LOADING",3);mark("load_status");touch();}
 void setbank(int b){bank=b;desiredBank=b;requestedPath.clear();externalPath.clear();sourceSerial++;cancel=true;error=0;importing=false;clearSelection();touch();mark("load_status");mark("table_name");}
 bool browserSet(const char*k,const char*v){
  if(!strcmp(k,"import_path")){importFile(v);return true;}
  if(!strcmp(k,"browse_path_set")){if(!importing){clearSelection();browser.navigate(v);}return true;}
  if(strcmp(k,"import_open")&&strncmp(k,"browse_",7))return false;
  if(!strcmp(k,"browse_path")||!strcmp(k,"browse_page"))return true;
  double x=strtod(v,nullptr);
  if(!strcmp(k,"import_open")){p[id(k)]=x>.5;mark(k);if(!importing)clearSelection();if(x>.5)browser.reopen();return true;}
  if(x<=.5||importing)return true;
  if(!strcmp(k,"browse_up")){clearSelection();browser.up();}else if(!strcmp(k,"browse_root")){clearSelection();browser.navigate("/media");}else if(!strcmp(k,"browse_user")){clearSelection();browser.navigate("/sdcard");}else if(!strcmp(k,"browse_prev")){clearSelection();browser.step(-1);}else if(!strcmp(k,"browse_next")){clearSelection();browser.step(1);}
  else if(strlen(k)==12&&!strncmp(k,"browse_item",11)&&k[11]>='0'&&k[11]<='5'){
   auto path=browser.click(k[11]-'0');if(path.empty())clearSelection();
   else if(path==selectedPath&&selectedValid)importFile(path);else if(path!=selectedPath||value("import_phase")!=1)validateFile(path);
  }
  return true;
 }
 void liveViews(){const auto&f=fidx();auto publish=[&](int i,double v){if(i>=0&&p[i]!=v){p[i]=v;changed.set(i);}};
  if(waveHeld&&xyQuiet>6615&&active){for(int c=0;c<fa::CWC;c++)publish(f.wave[c],active->wave[c]);waveHeld=false;}
  bool sounding=false;for(const auto&v:synth.voices)if(v.note>=0)sounding=true;Point at=sounding?synth.lastPosition:Point{synth.patch.x,synth.patch.y};
  publish(f.cur[0],std::round(at.x*1000)/10);publish(f.cur[1],std::round(at.y*1000)/10);
  // Comète : 5 positions passées, une tous les 3 relevés (environ 70 ms d'écart) ; sans note, elles rejoignent le point.
  trail[trailAt=(trailAt+1)%trail.size()]=at;for(int c=0;c<3;c++){const Point&q=sounding?trail[(trailAt+trail.size()-(c+1))%trail.size()]:at;publish(f.com[c*2],std::round(q.x*1000)/10);publish(f.com[c*2+1],std::round(q.y*1000)/10);}
  // Poignées des enveloppes (comme πMenT) : valeurs normalisées comme l'hôte ; dx = (A + D) / 2, rx = (A + D + R) / 3, sur 0..1000.
  {auto n=[&](const char*k){int i=id(k);const auto&m=pmmeta::params[i];double off=m.low==0?1:0,base=m.low+off;return std::clamp(std::log(std::max(base,p[i]+off)/base)/std::log((m.high+off)/base),0.,1.);};
   for(int e=0;e<2;e++){const char*pre=e?"filter":"amp";char ka[32],kd[32],kr[32];snprintf(ka,32,"%s_attack",pre);snprintf(kd,32,"%s_decay",pre);snprintf(kr,32,"%s_release",pre);
    double a=n(ka)+n(kd);publish(f.env[e*2],std::lround(a*500));publish(f.env[e*2+1],std::lround((a+n(kr))*1000/3));}}
  if(active&&active->t3d&&hotWait<=0){int h=fa::table3dLine(active->table.get(),at.x,at.y);if(h!=hot){int old=hot;hot=h;hotWait=4410;
   (void)old;publish(f.hot,h);}}
 }
 void apply(){auto& q=synth.patch;
  q.x=value("x")/100;q.y=value("y")/100;q.mode=(int)value("path_mode");static const double beats[]={.25,.5,1,2,4,8,16};
  q.pathBars=beats[(int)value("path_rate")]/4;q.orbitBars=beats[(int)value("orbit_rate")]/4;q.pathDepth=value("path_depth")/100;q.orbitWidth=value("orbit_width")/100;q.orbitHeight=value("orbit_height")/100;q.orbitPhase=value("orbit_phase")/360;q.pathOffset=value("path_offset")/100;
  q.attack=value("amp_attack")/1000;q.decay=value("amp_decay")/1000;q.sustain=value("amp_sustain")/100;q.release=value("amp_release")/1000;
  q.filterAttack=value("filter_attack")/1000;q.filterDecay=value("filter_decay")/1000;q.filterSustain=value("filter_sustain")/100;q.filterRelease=value("filter_release")/1000;
  q.hp=value("hp_cutoff");q.lp=value("lp_cutoff");q.hpPeak=value("hp_res")/100;q.lpPeak=value("lp_res")/100;q.drive=std::exp2(value("drive")/25);q.hpEnv=value("hp_env")/25;q.lpEnv=value("lp_env")/25;q.keytrack=value("keytrack")/100;
  q.filterOn=value("filter_model")>0;q.filterModel=(int)value("filter_model")-1;q.level=value("level")/100;q.pan=value("pan")/100;q.transpose=value("transpose");q.bend=bend*value("bend_range");q.glide=value("glide")/1000;q.voiceLimit=(int)value("voice_limit");q.playMode=(int)value("play_mode");
  q.pointCount=(int)value("point_count");char key[48];for(int i=0;i<12;i++){snprintf(key,sizeof key,"point%d_x",i);q.points[i].x=value(key)/100;snprintf(key,sizeof key,"point%d_y",i);q.points[i].y=value(key)/100;}
  for(int j=0;j<2;j++){
   auto get=[&](const char*s){snprintf(key,sizeof key,"lfo%d_%s",j+1,s);return value(key);};auto& l=synth.lfo[j];int shape=(int)get("wave");if(l.spec.f[1]!=shape)l.walk=ModWalk{};l.spec.f[1]=shape;
   q.lfoOn[j]=get("on")>0;q.lfoDepth[j]=get("depth")/100;q.lfoOffset[j]=get("offset")/100;q.lfoReset[j]=get("reset")>0;
   double phase=get("phase")/360;l.phase+=phase-q.lfoPhase[j];q.lfoPhase[j]=phase;
   double rate=get("rate");q.lfoHz[j]=get("sync")>0?q.bpm/(60*beats[(int)std::lround(rate*6)]):.02*std::pow(1000.,rate);
   for(int k=0;k<4;k++){snprintf(key,sizeof key,"lfo%d_extra%d",j+1,k);l.spec.extra[k]=(int)value(key);}for(int k=0;k<8;k++){snprintf(key,sizeof key,"lfo%d_c%d",j+1,k);l.spec.f[10+k]=(int)value(key);}
  }
  {auto&a=arp.s;bool was=a.mode>0;a.mode=(int)value("arp_mode");a.rate=(int)value("arp_rate");a.octaves=(int)value("arp_octaves");a.offset=(int)value("arp_offset");a.repeats=(int)value("arp_repeats");a.retrig=(int)value("arp_retrig");a.latch=value("arp_latch")>0;a.gate=value("arp_gate")/100;a.chance=value("arp_chance")/100;arp.bpm=q.bpm;arp.sr=SR;if(was&&a.mode==0){arp.reset(arpOut);synth.panic();latchHeld.fill(false);}
   if(a.mode>0||!a.latch)latchRelease(a.mode==0);}  // 0.2.0 : arpégiateur ; 0.3.0 : LATCH coupé ou ARP lancé, les notes tenues par LATCH sont relâchées
  for(int i=0;i<8;i++){snprintf(key,sizeof key,"mod%d_source",i);q.source[i]=(int)value(key);snprintf(key,sizeof key,"mod%d_dest",i);q.dest[i]=(int)value(key);snprintf(key,sizeof key,"mod%d_amount",i);q.amount[i]=value(key)/100;}
 }
 int alias(int i)const{std::string_view k=pmmeta::params[i].key;char b[48];
  if(k=="point_x"||k=="point_y"){snprintf(b,sizeof b,"point%d_%c",(int)value("point_select"),k.back());return id(b);}
  if(k=="slot_source"||k=="slot_dest"||k=="slot_amount"){snprintf(b,sizeof b,"mod%d_%s",(int)value("slot_select"),pmmeta::params[i].key+5);return id(b);}return i;
 }
 void aliases(){for(const char*k:{"point_x","point_y","slot_source","slot_dest","slot_amount"})mark(k);}
 void aliasesFor(int written,int target){
  // Host already knows its own write. Only synchronize a genuinely related alias.
  if(target==id("point_select")){mark("point_x");mark("point_y");}
  if(target==id("slot_select")){mark("slot_source");mark("slot_dest");mark("slot_amount");}
  for(const char*key:{"point_x","point_y","slot_source","slot_dest","slot_amount"}){int i=id(key);if(i!=written&&alias(i)==target)changed.set(i);}
 }
 bool restore(const char*text){if(strlen(text)>30000)return false;std::istringstream in(text);std::string key,filename,external;bool foundExternal=false;in>>key;if(key!="PMORPH1")return false;Values next{};for(int i=0;i<pmmeta::Count;i++)next[i]=pmmeta::params[i].def;std::bitset<pmmeta::Count> seen;bool foundBank=false,ended=false;int b=-1;
  while(in>>key){if(key=="END"){ended=true;break;}if(key=="bank"){if(foundBank||!(in>>std::quoted(filename)))return false;foundBank=true;for(int j=0;j<Banks;j++)if(filename==bank_names[j])b=j;if(b<0)return false;}else if(key=="external"){if(foundExternal||!(in>>std::quoted(external))||!validExternal(external))return false;foundExternal=true;}else{
    // 0.2.0 (candidat 3) : les projets enregistrés avec le candidat 2 contiennent les réglages REVERB/DELAY retirés : on les ignore.
    {static const char*removed[]={"dub_time","dub_sync","dub_feedback","dub_filter","dub_level","tv_type","tv_decay","tv_live","tv_warmth","tv_level","rev_on","rev_size","rev_decay","rev_damp","rev_return","del_on","del_sync","del_div","del_ms","del_feedback","del_tone","del_return"};bool gone=false;for(auto r:removed)if(key==r)gone=true;if(gone){double skip;if(!(in>>skip))return false;continue;}}
    int i=id(key);double v;if(i<0||!pmmeta::canonical[i]||seen[i]||!(in>>v)||!std::isfinite(v))return false;const auto&m=pmmeta::params[i];if(v<m.low||v>m.high)return false;if(m.options&&v!=std::round(v))return false;seen[i]=true;next[i]=v;}}
  if(!ended||!foundBank||(in>>key))return false;
  for(int i=0;i<pmmeta::Count;i++){if(PICN_VISUAL_CLASS[i])next[i]=p[i];else if(next[i]!=p[i])changed.set(i);}p=next;aliases();arp.reset(arpOut);synth.panic();apply();setbank(b);if(foundExternal){importFile(external);externalPath=external;}return true;
 }
 std::string state()const{std::ostringstream o;o<<"PMORPH1\nbank "<<std::quoted(bank_names[bank])<<'\n'<<std::setprecision(17);for(int i=0;i<pmmeta::Count;i++)if(pmmeta::canonical[i])o<<pmmeta::params[i].key<<' '<<p[i]<<'\n';if(!externalPath.empty())o<<"external "<<std::quoted(externalPath)<<'\n';o<<"END\n";return o.str();}
 void set(const char*k,const char*v){if(browserSet(k,v))return;if((k[0]=='x'||k[0]=='y')&&!k[1])xyQuiet=0;if(!strcmp(k,"state")){stateValid=restore(v);return;}int i=id(k);if(i<0)return;char*end;double x=strtod(v,&end);if(end==v||*end||!std::isfinite(x))return;
  const auto&m=pmmeta::params[i];x=bound(x,m.low,m.high);if(m.options||!strcmp(k,"point_count")||!strcmp(k,"voice_limit")||!strcmp(k,"transpose"))x=std::round(x);
  if(!strcmp(k,"panic")){if(x>0){arp.reset(arpOut);synth.panic();latchHeld.fill(false);latchDown.fill(false);}return;}
  if(!strcmp(k,"add_point")||!strcmp(k,"remove_point")){if(x<=0)return;int n=(int)value("point_count");if(k[0]=='a'&&n<12){p[id("point_count")]=n+1;p[id("point_select")]=n;}if(k[0]=='r'&&n>2){p[id("point_count")]=n-1;p[id("point_select")]=std::min(n-2,(int)value("point_select"));}mark("point_count");mark("point_select");aliases();apply();touch();return;}
  if(!pmmeta::canonical[i]&&strstr(k,"__open")==nullptr&&strcmp(k,"point_x")&&strcmp(k,"point_y")&&strncmp(k,"slot_",5))return;
  int target=alias(i);if(!pmmeta::canonical[target])return;if(p[target]==x)return;p[target]=x;if(target!=i)changed.set(target);
  if(!strcmp(k,"play_mode")||!strcmp(k,"voice_limit"))synth.panic();apply();aliasesFor(i,target);touch();
 }
 void submit(){if(publishedRevision==revision)return;if(!jobs.try_lock())return;snapshot.values=p;snapshot.bank=bank;snapshot.external=requestedPath;snapshot.source=sourceSerial.load();snapshot.revision=revision;requested=revision;jobs.unlock();publishedRevision=revision;}
 void consume(){if(!checkRetired.load()){auto*r=checkReady.exchange(nullptr);if(r){if(r->serial==checkSerial&&r->path==selectedPath){selectedValid=r->valid;importStatus(r->valid?"VALID":r->message,r->valid?2:4);}checkRetired=r;}}
 if(browser.dirty.exchange(false)){mark("browse_path");mark("browse_page");for(int i=0;i<6;i++){char k[48];snprintf(k,sizeof k,"browse_item%d",i);mark(k);}}if(retired.load())return;Publication*n=ready.exchange(nullptr);if(!n)return;
  if(n->bank!=bank||n->source!=sourceSerial){retired=n;return;}
  if(n->error){error=n->error;importing=false;importStatus(n->message,4);requestedPath=externalPath;sourceSerial++;mark("import_status");mark("load_status");retired=n;return;}
  if(importing){externalPath=n->external;importing=false;importStatus("Loaded",0);mark("table_name");p[id("import_open")]=0;mark("import_open");}

  // 0.3.0 : vue 3D (calculée une fois par table) ; la ligne orange suit la position du son (liveViews()).
  if(n->t3d&&(!active||active->t3d!=n->t3d)){const auto&f=fidx();for(int r=0;r<fa::T3R;r++)for(int c=0;c<fa::T3C;c++){int i=f.t3d[r*fa::T3C+c];double v=(*n->t3d)[r*fa::T3C+c];if(p[i]!=v){p[i]=v;changed.set(i);}}}
  if(n->revision==revision){
   const auto& f=fidx();auto publish=[&](int i,double value){if(p[i]!=value){p[i]=value;changed.set(i);}};
   // Forme jouée : redessinée seulement quand X / Y ne bougent plus depuis 150 ms (moins de travail d'écran pendant le geste).
   if(xyQuiet>6615)for(int c=0;c<fa::CWC;c++)publish(f.wave[c],n->wave[c]);else waveHeld=true;
   for(int j=0;j<2;j++)for(int g=0;g<fa::LFC*fa::LFB;g++)publish(f.lfo[j][g],n->lfo[j][g]);
   for(int g=0;g<fa::FRC*fa::FRB;g++)publish(f.fr[g],n->response[g]);
   for(int g=0;g<fa::MTC*2;g++)publish(f.mt[g],n->motion[g]);
   double marks[]={n->start.x,n->start.y,n->selected.x,n->selected.y};for(int g=0;g<4;g++)publish(f.marks[g],std::round(marks[g]*1000)/10);
   // Points du trajet : même formule que Synth::position (X/Y + (point - .5) × DEPTH), sans orbite.
   {const auto&ds=f.dotSrc;double X=p[ds[0]]/100,Y=p[ds[1]]/100,depth=p[ds[2]]/100;int count=(int)p[ds[3]];for(int i=0;i<12;i++){bool on=i<count;double ex=std::clamp(X+(p[ds[4+i*2]]/100-.5)*depth,0.,1.),ey=std::clamp(Y+(p[ds[5+i*2]]/100-.5)*depth,0.,1.);publish(f.dots[i*3],on?ex*100:0);publish(f.dots[i*3+1],on?ey*100:0);publish(f.dots[i*3+2],on?1:0);}}
  }
  int previousLoaded=loaded,previousError=error;
  if(!active||active->bank!=n->bank||active->table.get()!=n->table.get()){synth.setTable(n->table.get());mark("table_name");loaded=n->table?n->bank:-1;}
  error=n->error;if(loaded!=previousLoaded||error!=previousError)mark("load_status");if(active)retired=active;active=n;
 }
 static Patch patchOf(const Snapshot&s){auto get=[&](const char*k){return s.values[id(k)];};Patch q;static const double beats[]={.25,.5,1,2,4,8,16};q.x=get("x")/100;q.y=get("y")/100;q.mode=(int)get("path_mode");q.pathBars=beats[(int)get("path_rate")]/4;q.orbitBars=beats[(int)get("orbit_rate")]/4;q.pathDepth=get("path_depth")/100;q.orbitWidth=get("orbit_width")/100;q.orbitHeight=get("orbit_height")/100;q.orbitPhase=get("orbit_phase")/360;q.pathOffset=get("path_offset")/100;q.pointCount=(int)get("point_count");char key[40];for(int i=0;i<12;i++){snprintf(key,sizeof key,"point%d_x",i);q.points[i].x=get(key)/100;snprintf(key,sizeof key,"point%d_y",i);q.points[i].y=get(key)/100;}return q;}
 // 0.3.0 : tous les affichages, hors audio. La vue 3D et la réponse du filtre viennent du cache de work().
 static void graphs(Publication&o,const Snapshot&s){
  auto get=[&](const char*k){return s.values[id(k)];};
  for(int j=0;j<2;j++){
   char key[40];auto field=[&](const char*suffix){snprintf(key,sizeof key,"lfo%d_%s",j+1,suffix);return get(key);};
   Lfo l;l.spec.f[1]=(int)field("wave");
   for(int k=0;k<4;k++){snprintf(key,sizeof key,"lfo%d_extra%d",j+1,k);l.spec.extra[k]=(int)get(key);}
   for(int k=0;k<8;k++){snprintf(key,sizeof key,"lfo%d_c%d",j+1,k);l.spec.f[10+k]=(int)get(key);}
   o.lfo[j]=fa::lfoCurve(l,field("depth")/100,field("offset")/100,field("phase")/360);
  }
  Patch q=patchOf(s);Synth projection;projection.patch=q;o.start=projection.position(0);o.selected=pathAnchor(q,std::clamp((int)get("point_select"),0,11));
  // MOTION : un aller (deux pour PING-PONG) du trajet, orbite à part.
  projection.patch.orbitWidth=projection.patch.orbitHeight=0;projection.patch.x=projection.patch.y=.5;  // forme du trajet seule : ne bouge pas avec X / Y (moins de notifications quand on tourne X ou Y)
  projection.patch.bpm=120;double span=(q.mode==3?2:1)*240*std::max(.03125,q.pathBars)/120;
  o.motion=fa::timeline([&](double u){return projection.position(u*span);});
  o.wave=fa::waveNow(o.table.get(),q.x,q.y);
 }
 void work(){unsigned checked=0;std::shared_ptr<pf::Wavetable> checkedTable;std::string checkedPath;std::uintmax_t checkedSize=0;std::filesystem::file_time_type checkedTime{};
  auto fingerprint=[](const std::string&path,std::uintmax_t&size,std::filesystem::file_time_type&time){std::error_code ec;size=std::filesystem::file_size(path,ec);if(ec)return false;time=std::filesystem::last_write_time(path,ec);return !ec;};
  unsigned cacheSource=0;unsigned done=0;int cacheBank=-1;std::string cachePath;std::shared_ptr<pf::Wavetable> cache;std::array<double,6> filterSettings{};fa::Response filterCache{};bool filterValid=false;std::shared_ptr<const fa::Table3D> t3d;std::shared_ptr<pf::Wavetable> t3dTable;
  while(!stop){delete checkRetired.exchange(nullptr);delete retired.exchange(nullptr);browser.work();
   unsigned serial=checkSerial.load();if(serial!=checked){std::string path;{std::lock_guard<std::mutex>l(checkMutex);path=checkPath;}checked=serial;
    if(!path.empty()&&checkEnabled){checkCancel=false;auto result=std::make_unique<ImportCheck>();result->serial=serial;result->path=path;auto table=std::make_shared<pf::Wavetable>();int frame=0;std::string why;std::uintmax_t size=0;std::filesystem::file_time_type time{};
     bool ok=fingerprint(path,size,time)&&inspectImport(path,frame,why);
     if(ok)ok=pf::loadWavetable(path,*table,&why,&checkCancel,frame);
     if(ok){std::uintmax_t afterSize=0;std::filesystem::file_time_type afterTime{};if(!fingerprint(path,afterSize,afterTime)||size!=afterSize||time!=afterTime){ok=false;why="File changed during validation; select it again";}}
     if(stop)break;if(serial!=checkSerial||!checkEnabled)continue;
     if(ok){checkedTable=table;checkedPath=path;checkedSize=size;checkedTime=time;}
     else{checkedTable.reset();checkedPath.clear();}
     result->valid=ok;result->message=why=="silent"?"Silent table (check stereo phase)":why.empty()?"File missing or unreadable":why;
     delete checkReady.exchange(result.release());
    }
   }
   unsigned requestedNow=requested.load();if(requestedNow==done){std::this_thread::sleep_for(std::chrono::milliseconds(8));continue;}
   Snapshot job;{std::lock_guard<std::mutex>guard(jobs);job=snapshot;}done=job.revision;
   auto pub=std::make_unique<Publication>();pub->bank=job.bank;pub->revision=job.revision;
   pub->source=job.source;pub->external=job.external;
   std::string path=job.external.empty()?directory+"/Wavetables/"+bank_names[job.bank]:job.external;
   if(cachePath!=path||(!job.external.empty()&&cacheSource!=job.source)){cancel=false;auto t=std::make_shared<pf::Wavetable>();std::string why;int frame=0;
    std::uintmax_t size=0;std::filesystem::file_time_type time{};
    bool reused=!job.external.empty()&&checkedTable&&checkedPath==path&&fingerprint(path,size,time)&&size==checkedSize&&time==checkedTime;
    bool ok=reused||job.external.empty()||inspectImport(path,frame,why);
    if(reused)t=checkedTable;else if(ok)ok=pf::loadWavetable(path,*t,&why,&cancel,frame);
    if(stop)break;if(sourceSerial.load()!=job.source)continue;
    if(ok){cache=t;cacheBank=job.bank;cachePath=path;cacheSource=job.source;}else{pub->error=1;pub->message=why=="silent"?"Silent table (check stereo phase)":why.empty()?"Table unavailable":why;Publication*old=ready.exchange(pub.release());delete old;continue;}}
   std::array<double,6> fs{};const char* fk[]={"hp_cutoff","hp_res","lp_cutoff","lp_res","filter_model","drive"};for(int i=0;i<6;i++)fs[i]=job.values[id(fk[i])];
   pub->table=cache;graphs(*pub,job);
   if(!filterValid||fs!=filterSettings){filterCache=fa::response(fs[0],fs[1]/100,fs[2],fs[3]/100,(int)fs[4],std::exp2(fs[5]/25));filterSettings=fs;filterValid=true;}pub->response=filterCache;
   if(!t3d||t3dTable!=cache){t3d=std::make_shared<const fa::Table3D>(fa::table3d(cache.get()));t3dTable=cache;}pub->t3d=t3d;
   Publication*old=ready.exchange(pub.release());delete old;
   std::this_thread::sleep_for(std::chrono::milliseconds(70));
  }
 }
};
void* create(const char*dir){try{return new Instance(dir);}catch(...){return nullptr;}}
void destroy(void*p){delete static_cast<Instance*>(p);}
void midi(void*p,const uint8_t*m,int len){auto&e=*static_cast<Instance*>(p);if(len<2)return;int op=m[0]&0xf0;
 if(e.arp.enabled()&&(op==0x90||op==0x80)&&len>=3){ // 0.2.0 : les notes jouées passent par l'arpégiateur
  if(op==0x90&&m[2]){e.arp.keyOn(m[1],m[2]/127.,e.arpOut);if(e.hostPlaying)e.arp.align(e.hostPpq+e.samplesSinceSong/SR*e.synth.patch.bpm/60);else e.arp.kick(e.arpOut);}else e.arp.keyOff(m[1],e.arpOut);return;}
 if(e.arp.s.latch&&(op==0x90||op==0x80)&&len>=3){int n=m[1]&127; // 0.3.0 : LATCH sans ARP, la nouvelle note (ou le nouvel accord) remplace les notes tenues
  if(op==0x90&&m[2]){if(!e.latchKeyDown())e.latchRelease(false);e.latchDown[n]=true;if(e.latchHeld[n])e.synth.noteOff(n);e.latchHeld[n]=true;e.synth.noteOn(n,m[2]/127.);}
  else e.latchDown[n]=false;return;}
 if(op==0x90&&len>=3){if(m[2])e.synth.noteOn(m[1],m[2]/127.);else e.synth.noteOff(m[1]);}
 else if(op==0x80)e.synth.noteOff(m[1]);else if(op==0xe0&&len>=3){e.bend=((m[2]*128+m[1])-8192)/8192.;e.apply();}
 else if(op==0xd0)e.synth.patch.pressure=m[1]/127.;else if(op==0xa0&&len>=3)e.synth.patch.pressure=m[2]/127.;
 else if(op==0xb0&&len>=3){if(m[1]==1)e.synth.patch.modwheel=m[2]/127.;else if(m[1]==64){if(e.arp.enabled())e.arp.sustain(m[2]>=64,e.arpOut);else e.synth.sustain(m[2]>=64);}else if(m[1]==120||m[1]==123){e.arp.reset(e.arpOut);e.synth.panic();e.latchHeld.fill(false);e.latchDown.fill(false);}}}
void set(void*p,const char*k,const char*v){try{static_cast<Instance*>(p)->set(k,v);}catch(...){static_cast<Instance*>(p)->stateValid=false;}}
int get(void*p,const char*k,char*b,int n){auto&e=*static_cast<Instance*>(p);if(n<=0)return 0;
 if(!strcmp(k,"table_frames"))return snprintf(b,n,"%d",e.active&&e.active->table?e.active->table->frames:0);
 if(!strcmp(k,"table_name")||!strcmp(k,"table_name_display")){
  const auto*a=e.active;std::string name=a&&a->table?(a->external.empty()?bank_names[a->bank]:std::filesystem::path(a->external).filename().string()):bank_names[e.bank];return snprintf(b,n,"%s",name.c_str());}
 if(!strcmp(k,"import_path"))return snprintf(b,n,"%s",e.externalPath.c_str());
 if(!strcmp(k,"import_status")||!strcmp(k,"import_status_display"))return snprintf(b,n,"%s",e.importMessage.empty()?"Choose a WAV to validate":e.importMessage.c_str());
 if(!strncmp(k,"browse_item",11)||!strncmp(k,"browse_path",11)||!strncmp(k,"browse_page",11)){std::string key(k);if(key.size()>8&&key.substr(key.size()-8)=="_display")key.resize(key.size()-8);auto text=e.browser.read(key);return snprintf(b,n,"%s",text.c_str());}
 if(!strcmp(k,"state_valid"))return snprintf(b,n,"%d",e.stateValid);if(!strcmp(k,"state")){try{auto s=e.state();if((int)s.size()+1>n)return 0;memcpy(b,s.c_str(),s.size()+1);return (int)s.size();}catch(...){return 0;}}
 size_t len=strlen(k);bool display=len>8&&!strcmp(k+len-8,"_display"),name=len>5&&!strcmp(k+len-5,"_name");int i=id(std::string_view(k,len-(display?8:name?5:0)));if(i<0)return 0;
 if(!strcmp(pmmeta::params[i].key,"load_status")){if(display)return snprintf(b,n,"%s",e.error?e.importMessage.c_str():e.importing?"Loading…":!e.externalPath.empty()?std::filesystem::path(e.externalPath).filename().c_str():e.loaded==e.bank?bank_names[e.bank]:"Loading…");return snprintf(b,n,"0");}
 int a=e.alias(i);double v=e.p[a];const auto&m=pmmeta::params[a];if(name)return snprintf(b,n,"%s",m.name);
 if(display){if(m.options&&PARAMS[a].nopts)return snprintf(b,n,"%s",PARAMS[a].opts[std::clamp((int)v,0,PARAMS[a].nopts-1)]);
  if(strstr(m.key,"lfo")&&strstr(m.key,"_rate")){int j=m.key[3]-'0';char key[40];snprintf(key,sizeof key,"lfo%d_sync",j);if(e.value(key)>0){static const char*div[]={"1/16","1/8","1/4","1/2","1 BAR","2 BARS","4 BARS"};return snprintf(b,n,"%s",div[(int)std::lround(v*6)]);}return snprintf(b,n,"%.3g Hz",.02*std::pow(1000.,v));}
  if(!strcmp(m.unit,"ms")&&v>=1000)return snprintf(b,n,"%.2g s",v/1000);return snprintf(b,n,"%.4g%s%s",v,*m.unit?" ":"",m.unit);}
 return snprintf(b,n,"%.12g",v);
}
void render(void*p,int16_t*out,int frames){auto&e=*static_cast<Instance*>(p);e.consume();e.submittedSamples+=frames;if(e.submittedSamples>=512){e.submit();e.submittedSamples=0;}
 e.samplesSinceSong+=frames;
 while(frames>0){int count=e.arp.until(std::min(128,frames));e.synth.render(e.buffer,count);e.arp.advance(count,e.arpOut);
  // Environ 43 fois par seconde (1024 échantillons) : point mobile des LFO (valeur, position dans les 4 ou 8 cycles affichés),
  // position du son (curseur X/Y) et ligne orange de la vue 3D (au plus 10 changements par seconde).
  e.liveSamples+=count;e.hotWait-=count;e.xyQuiet+=count;if(e.liveSamples>=3072){e.liveSamples=0;e.liveViews();}  // environ 14 fois par seconde
 for(int i=0;i<count*2;i++)out[i]=(int16_t)std::lround(bound(e.buffer[i],-1,1)*32767);out+=count*2;frames-=count;}}
void song(void*p,double ppq,double bpm,int playing,int){auto&e=*static_cast<Instance*>(p);if(std::isfinite(ppq)){e.hostPpq=ppq;e.samplesSinceSong=0;}e.hostPlaying=playing;if(std::isfinite(bpm)&&bpm>=20&&bpm<=400&&bpm!=e.synth.patch.bpm){e.synth.patch.bpm=bpm;e.apply();}
 if(e.wasPlaying&&!playing)e.synth.panic();e.wasPlaying=playing;
 static const double div[]={.25,.5,1,2,4,8,16};if(playing&&std::isfinite(ppq)&&ppq>=0)for(int j=0;j<2;j++){char k[40];snprintf(k,sizeof k,"lfo%d_sync",j+1);if(e.value(k)>0&&!e.synth.patch.lfoReset[j]){snprintf(k,sizeof k,"lfo%d_rate",j+1);e.synth.lfo[j].phase=ppq/div[(int)std::lround(e.value(k)*6)]+e.synth.patch.lfoPhase[j];}}}
const mpc_engine_t api={create,destroy,midi,set,get,render,nullptr,song};
}
extern "C" const mpc_engine_t* mpc_engine(){return &api;}
extern "C" int mpc_engine_changed(void*p,char*k,int n){auto&e=*static_cast<Instance*>(p);for(int a:importIndices())if(e.changed[a]){e.changed.reset(a);snprintf(k,n,"%s",pmmeta::params[a].key);return 1;}if(e.changed.none())return 0;size_t start=(size_t)e.notifyCursor%pmmeta::Count;size_t a=e.changed[start]?start:e.changed._Find_next(start);if(a>=(size_t)pmmeta::Count)a=e.changed._Find_first();if(a>=(size_t)pmmeta::Count)return 0;e.changed.reset(a);e.notifyCursor=(int)((a+1)%pmmeta::Count);snprintf(k,n,"%s",pmmeta::params[a].key);return 1;}
