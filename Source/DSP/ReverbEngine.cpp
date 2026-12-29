#include "ReverbEngine.h"
#include <cmath>
#include <algorithm>

namespace {
struct Mode { float minMs,maxMs,diff,early,erScale,modMs,dampMul,decayMul,level; };
const Mode modes[6]={
 {31,89, .70f,.35f,1.0f, .25f,1.0f,1.0f, 1.0f},  // Hall
 {47,137,.72f,.28f,1.7f, .30f,1.2f,1.35f,1.0f},  // Church
 {9,31,  .60f,.65f,0.45f,.05f,1.3f,0.55f,0.9f},  // Room
 {23,53, .45f,.15f,0.6f, .60f,1.5f,0.8f, 1.5f},  // Spring
 {13,47, .78f,.10f,0.3f, .15f,0.4f,0.9f, 1.0f},  // Plate
 {61,173,.75f,.08f,2.0f, .90f,0.8f,1.25f,0.95f}};// Ambient
constexpr float pi=3.14159265f;
float onePole(float hz,double fs){ return 1.f-std::exp(-2.f*pi*std::min(hz,(float)fs*0.45f)/(float)fs); }
}

void ReverbEngine::prepare(double sr){
    fs=sr;
    for(auto& l:fdn) l.init((int)(fs*0.2)+8);
    for(auto& l:pre) l.init((int)(fs*0.26)+8);
    for(auto& l:early) l.init((int)(fs*0.2)+8);
    for(auto& c:diff) for(auto& l:c) l.init((int)(fs*0.02)+8);
    mode=-1; quality=-1; reset();
}
void ReverbEngine::reset(){
    for(auto& l:fdn) std::fill(l.b.begin(),l.b.end(),0.f);
    for(auto& l:pre) std::fill(l.b.begin(),l.b.end(),0.f);
    for(auto& l:early) std::fill(l.b.begin(),l.b.end(),0.f);
    for(auto& c:diff) for(auto& l:c) std::fill(l.b.begin(),l.b.end(),0.f);
    damp.fill(0); for(auto& a:spx) a.fill(0); for(auto& a:spy) a.fill(0);
    for(int c=0;c<2;++c) lpW[c]=hpW[c]=brW[c]=0;
}

void ReverbEngine::process(float* L,float* R,int n,const ReverbParams& p){
    if(mode<0){ mode=p.mode; quality=p.quality; sMix=p.mix; sPre=p.preDelayMs; sHC=p.highCut;
        sLC=p.lowCut; sDamp=p.damping; sWid=p.width; sBr=p.brightness; sDec=p.decay; fade=1; }
    const float k=1.f-std::exp(-1.f/(0.03f*(float)fs));   // smoothing
    const float fadeStep=1.f/(0.02f*(float)fs);
    for(int start=0;start<n;start+=32){
        const int count=std::min(32,n-start);
        const bool change=p.mode!=mode||p.quality!=quality;
        if(change&&fade<=0){ mode=p.mode; quality=p.quality; reset(); }
        const bool fading=p.mode!=mode||p.quality!=quality;
        const Mode& m=modes[std::clamp(mode,0,5)];
        const int nl=quality==0?8:quality==1?12:16, stages=quality==0?2:quality==1?3:4;

        const float bk=1.f-std::pow(1.f-k,(float)count);
        sHC+=bk*(p.highCut-sHC); sLC+=bk*(p.lowCut-sLC); sDamp+=bk*(p.damping-sDamp); sDec+=bk*(p.decay-sDec);
        const float T=std::max(0.05f,sDec*m.decayMul);
        for(int i=0;i<nl;++i){
            // exponential spread, slightly irregular to avoid coinciding modes
            float x=(float)i/(float)(nl-1);
            float ms=m.minMs*std::pow(m.maxMs/m.minMs,x)*(1.f+0.013f*(float)((i*7)%5-2));
            len[(size_t)i]=ms*0.001f*(float)fs;
            gain[(size_t)i]=std::pow(10.f,-3.f*ms*0.001f/T);
        }
        const float dampCoef=onePole(std::clamp(18000.f*std::pow(0.05f,sDamp*m.dampMul),700.f,18000.f),fs);
        const float lpc=onePole(sHC,fs), hpc=onePole(sLC,fs), brc=onePole(3000,fs);
        const float norm=std::sqrt(2.f/(float)nl);

        for(int s=start;s<start+count;++s){
            sMix+=k*(p.mix-sMix); sWid+=k*(p.width-sWid); sBr+=k*(p.brightness-sBr); sPre+=k*0.3f*(p.preDelayMs-sPre);
            fade=std::clamp(fade+(fading?-fadeStep:fadeStep),0.f,1.f);
            phase+=0.55f/(float)fs; if(phase>=1) phase-=1;
            const float dry[2]={L[s],R[s]}; float in[2], er[2]={0,0};
            for(int c=0;c<2;++c){
                pre[c].push(dry[c]);
                float x=pre[c].read(1.f+sPre*0.001f*(float)fs);
                early[c].push(x);
                static const float tap[2][6]={{7,13,19,29,41,53},{9,15,23,31,37,59}};
                static const float amp[6]={.8f,-.65f,.55f,.45f,-.35f,.3f};
                for(int t=0;t<6;++t) er[c]+=amp[t]*early[c].read(tap[c][t]*m.erScale*0.001f*(float)fs);
                if(mode==3) // spring: dispersive all-pass chain gives the "boing"
                    for(int a=0;a<16*(quality+1);++a){
                        float y=-0.6f*x+spx[c][a]+0.6f*spy[c][a]; spx[c][a]=x; spy[c][a]=y; x=y; }
                static const float dms[4]={4.7f,3.6f,12.7f,9.3f};
                for(int a=0;a<stages;++a){
                    float d=diff[c][a].read(dms[a]*(c?1.07f:1.f)*0.001f*(float)fs);
                    float v=x+m.diff*d; diff[c][a].push(v); x=d-m.diff*v;
                }
                in[c]=x;
            }
            float out[2]={0,0}, v[N], sum=0;
            for(int i=0;i<nl;++i){
                float mod=(i<4)?m.modMs*0.001f*(float)fs*std::sin(2*pi*(phase+0.25f*(float)i)):0.f;
                float y=fdn[(size_t)i].read(len[(size_t)i]+mod);
                out[i&1]+=((i&2)?-y:y);
                damp[(size_t)i]+=dampCoef*(y-damp[(size_t)i]);
                v[i]=damp[(size_t)i]*gain[(size_t)i]; sum+=v[i];
            }
            const float h=sum*2.f/(float)nl; // Householder feedback
            for(int i=0;i<nl;++i) fdn[(size_t)i].push(v[i]-h+in[i&1]*((i&4)?-0.5f:0.5f));
            float w[2];
            for(int c=0;c<2;++c){
                float x=(out[c]*norm+er[c]*m.early)*m.level*0.7f;
                brW[c]+=brc*(x-brW[c]); x=brW[c]+(x-brW[c])*(0.25f+1.25f*sBr);
                lpW[c]+=lpc*(x-lpW[c]); hpW[c]+=hpc*(lpW[c]-hpW[c]);
                w[c]=lpW[c]-hpW[c];
            }
            const float mid=0.5f*(w[0]+w[1]), side=0.5f*(w[0]-w[1])*sWid;
            const float dg=std::cos(sMix*pi*0.5f), wg=std::sin(sMix*pi*0.5f)*fade;
            L[s]=dry[0]*dg+(mid+side)*wg; R[s]=dry[1]*dg+(mid-side)*wg;
        }
    }
}
