#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>

namespace pw {
constexpr double tau=6.283185307179586;
inline constexpr const char* soundNames[]={"Warm poly","Sine","Saw","Square","Triangle","FM keys","Sub bass","Glass bell","Noise","Kick","Snare","Hi-hat"};
constexpr int soundCount=12;
struct SoundSettings {
 int program=0;
 float attack=.008f, decay=.18f, sustain=.72f, release=.16f;
 float pan=0, volume=.85f, delay=0, feedback=.35f, reverb=0, chorus=0, crush=0, compression=0;
};
inline SoundSettings preset(int n, SoundSettings s={}) {
 s.program=std::clamp(n,0,soundCount-1);
 s.attack=.008f;s.decay=.18f;s.sustain=.72f;s.release=.16f;
 if(n==5||n==7){s.attack=.002f;s.decay=.65f;s.sustain=.12f;s.release=.55f;}
 if(n==6){s.attack=.003f;s.decay=.13f;s.sustain=.8f;s.release=.09f;}
 if(n>=9){s.attack=.001f;s.decay=n==9?.23f:n==10?.13f:.045f;s.sustain=0;s.release=.04f;}
 return s;
}
struct AdvancedSynth {
 struct V {double phase=0, sub=0, age=0, hz=440;float env=0,vel=0;int stage=0;uint32_t noise=1;};
 std::array<V,128> voices{};
 void reset(){voices={};}
 void note(int pitch,int velocity){if(pitch<0||pitch>127)return;auto& v=voices[pitch];if(velocity){v={};v.hz=440*std::exp2((pitch-69)/12.);v.vel=velocity/127.f;v.stage=1;v.noise=uint32_t(pitch+1)*1234567u;}else if(v.stage)v.stage=4;}
 static float blep(double t,double dt){if(t<dt){t/=dt;return float(t+t-t*t-1);}if(t>1-dt){t=(t-1)/dt;return float(t*t+t+t+1);}return 0;}
 static float noise(V& v){v.noise^=v.noise<<13;v.noise^=v.noise>>17;v.noise^=v.noise<<5;return float(double(v.noise)/2147483648.-1.);}
 float next(double sr,const SoundSettings& s){
  if(sr<1000)return 0;float sum=0;
  const float ar=1.f/float(sr*std::max(.001f,s.attack)),dr=1.f/float(sr*std::max(.001f,s.decay)),rr=1.f/float(sr*std::max(.001f,s.release));
  for(auto& v:voices){if(!v.stage)continue;
   if(v.stage==1){v.env+=ar;if(v.env>=1){v.env=1;v.stage=2;}}
   else if(v.stage==2){v.env-=dr*(1-s.sustain);if(v.env<=s.sustain){v.env=s.sustain;v.stage=3;}}
   else if(v.stage==4){v.env-=rr;if(v.env<=0){v={};continue;}}
   double dt=std::min(.45,v.hz/sr),p=v.phase;float sin=float(std::sin(tau*p)),saw=float(2*p-1)-blep(p,dt),square=(p<.5?1.f:-1.f)+blep(p,dt)-blep(std::fmod(p+.5,1.),dt),x=0;
   switch(s.program){
    case 0:x=.60f*sin+.30f*saw+.10f*float(std::sin(tau*v.sub));break;
    case 1:x=sin;break;case 2:x=saw;break;case 3:x=square;break;
    case 4:x=float(1-4*std::abs(p-.5));break;
    case 5:x=float(std::sin(tau*p+(1.8*std::exp(-v.age*3)+.2)*std::sin(tau*p*2)));break;
    case 6:x=.8f*float(std::sin(tau*v.sub))+.2f*square;break;
    case 7:x=float(std::sin(tau*p+2.2*std::exp(-v.age*2)*std::sin(tau*p*3.51)));break;
    case 8:x=noise(v)*.6f;break;
    case 9:dt=std::min(.45,(45+130*std::exp(-v.age*35))/sr);x=sin;break;
    case 10:x=.78f*noise(v)+.22f*sin;break;
    case 11:x=(noise(v)-noise(v))*.5f;break;
   }
   sum+=x*v.env*v.vel;v.phase=std::fmod(p+dt,1.);v.sub=std::fmod(v.sub+dt*.5,1.);v.age+=1/sr;
  }
  return sum*.16f;
 }
};
struct RackDSP {
 std::array<std::vector<float>,2> delayBuf,verbBuf,chorusBuf;
 std::array<size_t,2> dpos{},vpos{},cpos{};std::array<float,2> damp{},env{};
 double rate=48000,phase=0;
 void prepare(double sr){rate=sr;for(int ch=0;ch<2;++ch){delayBuf[ch].assign(size_t(sr*2)+2,0);verbBuf[ch].assign(size_t(sr*(ch?.071:.053))+2,0);chorusBuf[ch].assign(size_t(sr*.045)+2,0);}reset();}
 void reset(){for(auto* b:{&delayBuf,&verbBuf,&chorusBuf})for(auto& c:*b)std::fill(c.begin(),c.end(),0);dpos={};vpos={};cpos={};damp={};env={};phase=0;}
 void process(float& left,float& right,const SoundSettings& s,double bpm){
  if(delayBuf[0].empty())return;float* vals[]={&left,&right};
  for(int ch=0;ch<2;++ch){float x=*vals[ch];auto& d=delayBuf[ch];auto& v=verbBuf[ch];auto& c=chorusBuf[ch];
   size_t cd=std::clamp<size_t>(size_t(rate*(.016+.005*std::sin(phase+(ch?1.57:0)))),1,c.size()-1);
   float cx=c[(cpos[ch]+c.size()-cd)%c.size()];c[cpos[ch]]=x;cpos[ch]=(cpos[ch]+1)%c.size();x=x*(1-.5f*s.chorus)+cx*.5f*s.chorus;
   size_t dd=std::clamp<size_t>(size_t(rate*30/std::max(30.,bpm)),1,d.size()-1);float dx=d[(dpos[ch]+d.size()-dd)%d.size()];d[dpos[ch]]=x+dx*s.feedback;dpos[ch]=(dpos[ch]+1)%d.size();x+=dx*s.delay;
   float vx=v[vpos[ch]];damp[ch]+=.28f*(vx-damp[ch]);v[vpos[ch]]=x+damp[ch]*.66f;vpos[ch]=(vpos[ch]+1)%v.size();x=x*(1-.25f*s.reverb)+vx*s.reverb*.65f;
   if(s.crush>0){float levels=std::exp2(15-12*s.crush);x=std::round(x*levels)/levels;}
   env[ch]+=(std::abs(x)>env[ch]?.08f:.002f)*(std::abs(x)-env[ch]);float threshold=.65f-.47f*s.compression;if(env[ch]>threshold)x*=std::pow(threshold/env[ch],s.compression*.8f);
   float pan=ch?std::sqrt(.5f*(1+s.pan)):std::sqrt(.5f*(1-s.pan));*vals[ch]=x*pan*s.volume*1.41421356f;
  }phase=std::fmod(phase+tau*.35/rate,tau);
 }
};
}
