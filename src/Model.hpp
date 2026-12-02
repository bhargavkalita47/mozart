#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <stdexcept>
namespace pw {
constexpr int PPQ=960, BAR=PPQ*4, BARS=8, LENGTH=BAR*BARS, TRACKS=4, PATTERNS=4;
struct Note { int tick=0,length=PPQ,pitch=60,velocity=100; };
struct Pattern { std::vector<Note> notes; };
struct Clip { int bar=0,pattern=0; };
enum class Effect { filter, drive, gain };
struct Point { int tick; float value; };
constexpr int NODES=8, SOURCE=0, FILTER=1, DRIVE=2, GAIN=3, MIX=4, HIGH=5, TREMOLO=6, OUTPUT=7;
struct Cable {int from,to;};
struct NodePos {float x,y;};
struct Patch {
 std::vector<Cable> cables{{SOURCE,FILTER},{FILTER,DRIVE},{DRIVE,GAIN},{GAIN,OUTPUT}};
 std::array<NodePos,NODES> positions{{{.06f,.07f},{.37f,.07f},{.68f,.07f},{.37f,.37f},{.68f,.37f},{.06f,.37f},{.06f,.67f},{.68f,.67f}}};
 std::array<int,NODES> sorted{{0,1,2,3,4,5,6,7}};
 bool rebuild(){
  std::array<int,NODES> degree{};bool seen[NODES][NODES]{};
  for(auto c:cables){if(c.from<0||c.from>=OUTPUT||c.to<=SOURCE||c.to>=NODES||c.from==c.to||seen[c.from][c.to])return false;seen[c.from][c.to]=true;++degree[c.to];}
  int n=0;for(int i=0;i<NODES;++i)if(!degree[i])sorted[n++]=i;
  for(int i=0;i<n;++i)for(auto c:cables)if(c.from==sorted[i]&&--degree[c.to]==0)sorted[n++]=c.to;
  return n==NODES;
 }
 bool connect(int a,int b){auto prev=*this;cables.push_back({a,b});if(!rebuild()){*this=std::move(prev);return false;}return true;}
 void disconnectInput(int n){cables.erase(std::remove_if(cables.begin(),cables.end(),[&](auto c){return c.to==n;}),cables.end());rebuild();}
 void disconnectOutput(int n){cables.erase(std::remove_if(cables.begin(),cables.end(),[&](auto c){return c.from==n;}),cables.end());rebuild();}
};
struct Layer { std::string name; std::array<Pattern,PATTERNS> patterns; std::vector<Clip> clips; std::vector<Point> automation{{0,0.8f},{LENGTH,0.8f}}; std::array<Effect,3> order{Effect::filter,Effect::drive,Effect::gain}; std::array<bool,3> enabled{true,false,true}; float cutoff=5000, drive=2, gain=0.7f; bool mute=false,solo=false; Patch patch; bool patchActive=false; float highCut=250,tremRate=4,tremDepth=.5f; };
struct Project { double bpm=120; std::array<Layer,TRACKS> layers; };
struct Event { int tick,pitch,velocity; };
inline Project demo(){ Project p; const char* names[]={"Keys","Strings","Bass","Texture"}; for(int t=0;t<TRACKS;++t){auto& l=p.layers[t];l.name=names[t];l.gain=0.45f; for(int j=0;j<2;++j){ auto& pat=l.patterns[j];for(int i=0;i<4;++i)pat.notes.push_back({i*PPQ,PPQ*3/4, std::array<int,4>{60,63,67,70}[i]+(t==2?-12:t==1?12:0)+(j?2:0),80}); } if(t<2)l.clips={{0,0},{1,0},{2,1},{3,0}}; }return p; }
inline std::vector<Event> compile(const Layer& l){ std::vector<Event> e; for(auto c:l.clips){if(c.bar<0||c.bar>=BARS||c.pattern<0||c.pattern>=PATTERNS)continue;for(auto n:l.patterns[c.pattern].notes){if(n.tick<0||n.tick>=BAR||n.length<=0||n.pitch<0||n.pitch>127||n.velocity<1||n.velocity>127)continue;int a=c.bar*BAR+n.tick,b=a+std::min(n.length,BAR-n.tick);e.push_back({a,n.pitch,n.velocity});e.push_back({b,n.pitch,0});}}std::sort(e.begin(),e.end(),[](auto a,auto b){return a.tick!=b.tick?a.tick<b.tick:a.velocity<b.velocity;});std::vector<Event> merged;std::array<int,128> held{};for(auto v:e){auto& count=held[v.pitch];if(v.velocity){if(count++==0)merged.push_back(v);}else if(count>0&&--count==0)merged.push_back(v);}return merged; }
inline float automation(const Layer& l,double tick){const auto& a=l.automation;if(a.empty())return 1; if(tick<=a.front().tick)return a.front().value; for(size_t i=1;i<a.size();++i)if(tick<=a[i].tick){auto x=a[i-1],y=a[i];return x.value+(y.value-x.value)*float((tick-x.tick)/std::max(1,y.tick-x.tick));}return a.back().value;}
inline void setPoint(Layer& l,int tick,float value){tick=std::clamp(tick,0,LENGTH);value=std::clamp(value,0.f,1.f);auto& a=l.automation;auto i=std::lower_bound(a.begin(),a.end(),tick,[](Point p,int t){return p.tick<t;});if(i!=a.end()&&i->tick==tick)i->value=value;else a.insert(i,{tick,value});}
inline bool audible(const Project& p,int t){bool solo=false;for(auto& l:p.layers)solo|=l.solo;return !p.layers[t].mute&&(!solo||p.layers[t].solo);}
struct Voice {double phase=0;float amplitude=0,target=0;bool active=false;};
struct Synth {std::array<Voice,128> voices{};void reset(){voices={};}void note(int pitch,int vel){auto& v=voices[pitch];v.target=vel/127.f; if(vel){v.active=true;v.phase=0;}}float next(double sr){float out=0;for(int i=0;i<128;++i){auto& v=voices[i];if(!v.active)continue;v.amplitude+=(v.target-v.amplitude)*float(1-std::exp(-1/(sr*(v.target>v.amplitude?.005:.035))));if(v.target==0&&v.amplitude<.0001f){v={};continue;}double f=440*std::exp2((i-69)/12.0);out+=v.amplitude*float(std::sin(v.phase)+0.18*std::sin(v.phase*2));v.phase=std::fmod(v.phase+6.283185307179586*f/sr,6.283185307179586);}return out*.12f;}};
inline void activatePatch(Layer& l){if(l.patchActive)return;l.patch.cables.clear();int prev=SOURCE;for(auto e:l.order){int n=int(e)+1;l.patch.cables.push_back({prev,n});prev=n;}l.patch.cables.push_back({prev,OUTPUT});l.patch.rebuild();l.patchActive=true;}
struct DSP {std::array<float,2> z{},hi{};std::array<double,2> phase{};void reset(){z={};hi={};phase={};}
float processPatch(float x,int ch,const Layer& l,double sr){
 std::array<float,NODES> v{};v[SOURCE]=x;
 for(auto n:l.patch.sorted){if(n==SOURCE)continue;float y=0;for(auto c:l.patch.cables)if(c.to==n)y+=v[c.from];switch(n){
 case FILTER:if(l.enabled[0]){float a=float(1-std::exp(-6.283185307179586*std::clamp(double(l.cutoff),20.,sr*.45)/sr));z[ch]+=a*(y-z[ch]);y=z[ch];}break;
 case DRIVE:if(l.enabled[1])y=std::tanh(y*l.drive);break;
 case GAIN:if(l.enabled[2])y*=l.gain;break;
 case HIGH:{float a=float(1-std::exp(-6.283185307179586*std::clamp(double(l.highCut),20.,sr*.45)/sr));hi[ch]+=a*(y-hi[ch]);y-=hi[ch];break;}
 case TREMOLO:y*=1-l.tremDepth*.5f*(1-float(std::sin(phase[ch])));phase[ch]=std::fmod(phase[ch]+6.283185307179586*l.tremRate/sr,6.283185307179586);break;
 default:break;}v[n]=y;}
 return v[OUTPUT];
}
float process(float x,int ch,const Layer& l,double sr){if(l.patchActive)return processPatch(x,ch,l,sr);for(auto e:l.order){int i=int(e);if(!l.enabled[i])continue;switch(e){case Effect::filter:{float a=float(1-std::exp(-6.283185307179586*std::clamp(double(l.cutoff),20.,sr*.45)/sr));z[ch]+=a*(x-z[ch]);x=z[ch];break;}case Effect::drive:x=std::tanh(x*l.drive);break;case Effect::gain:x*=l.gain;break;}}return x;}};
inline void save(const Project& p,const std::string& path){std::ofstream f(path);if(!f)throw std::runtime_error("Cannot write project");f<<"MOZART2 "<<p.bpm<<'\n';for(auto& l:p.layers){f<<std::quoted(l.name)<<' '<<l.cutoff<<' '<<l.drive<<' '<<l.gain<<' '<<l.mute<<' '<<l.solo<<'\n';for(auto e:l.order)f<<int(e)<<' ';for(auto e:l.enabled)f<<e<<' ';f<<'\n';for(auto& pat:l.patterns){f<<pat.notes.size()<<'\n';for(auto n:pat.notes)f<<n.tick<<' '<<n.length<<' '<<n.pitch<<' '<<n.velocity<<'\n';}f<<l.clips.size()<<'\n';for(auto c:l.clips)f<<c.bar<<' '<<c.pattern<<'\n';f<<l.automation.size()<<'\n';for(auto a:l.automation)f<<a.tick<<' '<<a.value<<'\n';f<<l.patchActive<<' '<<l.highCut<<' '<<l.tremRate<<' '<<l.tremDepth<<' '<<l.patch.cables.size()<<'\n';for(auto c:l.patch.cables)f<<c.from<<' '<<c.to<<'\n';for(auto p:l.patch.positions)f<<p.x<<' '<<p.y<<'\n';}if(!f)throw std::runtime_error("Project write failed");}
inline Project load(const std::string& path){std::ifstream f(path);Project p;std::string magic;f>>magic>>p.bpm;if((magic!="PATCHWORK1"&&magic!="MOZART2")||!f||!std::isfinite(p.bpm)||p.bpm<30||p.bpm>300)throw std::runtime_error("Invalid project");auto count=[&](int max){int n=-1;f>>n;if(!f||n<0||n>max)throw std::runtime_error("Invalid count");return n;};for(auto& l:p.layers){f>>std::quoted(l.name)>>l.cutoff>>l.drive>>l.gain>>l.mute>>l.solo;if(!f||!std::isfinite(l.cutoff)||!std::isfinite(l.drive)||!std::isfinite(l.gain)||l.cutoff<20||l.cutoff>20000||l.drive<1||l.drive>10||l.gain<0||l.gain>1)throw std::runtime_error("Invalid layer");std::array<bool,3> used{};for(auto& e:l.order){int i=-1;f>>i;if(i<0||i>2||used[i])throw std::runtime_error("Invalid graph");used[i]=true;e=Effect(i);}for(auto& e:l.enabled)f>>e;for(auto& pat:l.patterns){int n=count(4096);for(int j=0;j<n;++j){Note v;f>>v.tick>>v.length>>v.pitch>>v.velocity;if(!f||v.tick<0||v.tick>=BAR||v.length<1||v.length>BAR-v.tick||v.pitch<0||v.pitch>127||v.velocity<1||v.velocity>127)throw std::runtime_error("Invalid note");pat.notes.push_back(v);}}int n=count(BARS*PATTERNS);for(int j=0;j<n;++j){Clip c;f>>c.bar>>c.pattern;if(!f||c.bar<0||c.bar>=BARS||c.pattern<0||c.pattern>=PATTERNS)throw std::runtime_error("Invalid clip");l.clips.push_back(c);}l.automation.clear();n=count(4096);for(int j=0;j<n;++j){Point a;f>>a.tick>>a.value;if(!f||a.tick<0||a.tick>LENGTH||!std::isfinite(a.value)||a.value<0||a.value>1)throw std::runtime_error("Invalid automation");setPoint(l,a.tick,a.value);}if(magic=="MOZART2"){f>>l.patchActive>>l.highCut>>l.tremRate>>l.tremDepth;if(!f||!std::isfinite(l.highCut)||!std::isfinite(l.tremRate)||!std::isfinite(l.tremDepth)||l.highCut<20||l.highCut>20000||l.tremRate<.1f||l.tremRate>30||l.tremDepth<0||l.tremDepth>1)throw std::runtime_error("Invalid patch settings");l.patch.cables.clear();n=count(NODES*NODES);for(int j=0;j<n;++j){Cable c;f>>c.from>>c.to;if(!f)throw std::runtime_error("Invalid cable");l.patch.cables.push_back(c);}if(!l.patch.rebuild())throw std::runtime_error("Invalid patch routing");for(auto& p:l.patch.positions){f>>p.x>>p.y;if(!f||!std::isfinite(p.x)||!std::isfinite(p.y)||p.x<0||p.x>1||p.y<0||p.y>1)throw std::runtime_error("Invalid node position");}}}return p;}
}
