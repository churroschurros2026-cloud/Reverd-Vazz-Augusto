#pragma once
#include <vector>
#include <array>

struct ReverbParams {
    float mix=0.7f, decay=2.8f, preDelayMs=30, highCut=12000, lowCut=120,
          damping=0.5f, width=1.0f, brightness=0.6f;
    int mode=0, quality=1; // Hall,Church,Room,Spring,Plate,Ambient / Low,Med,High
};

class ReverbEngine {
public:
    void prepare(double sampleRate);
    void reset();
    void process(float* left, float* right, int n, const ReverbParams&);
private:
    struct Line {
        std::vector<float> b; int w=0;
        void init(int n){ b.assign((size_t)n,0.f); w=0; }
        void push(float x){ b[(size_t)w]=x; if(++w==(int)b.size()) w=0; }
        float read(float d) const {
            float p=(float)w-d; if(p<0) p+=(float)b.size();
            int i=(int)p; float f=p-(float)i; if(i>=(int)b.size()) i=0;
            int j=i+1==(int)b.size()?0:i+1;
            return b[(size_t)i]+f*(b[(size_t)j]-b[(size_t)i]);
        }
    };
    static constexpr int N=16;
    double fs=48000;
    std::array<Line,N> fdn; std::array<float,N> damp{}, len{}, gain{};
    std::array<Line,2> pre, early; std::array<std::array<Line,4>,2> diff;
    std::array<std::array<float,48>,2> spx{}, spy{};
    float lpW[2]{}, hpW[2]{}, brW[2]{};
    float sMix=0.7f, sPre=30, sHC=12000, sLC=120, sDamp=0.5f, sWid=1, sBr=0.6f, sDec=2.8f;
    float fade=1, phase=0; int mode=-1, quality=-1;
};
