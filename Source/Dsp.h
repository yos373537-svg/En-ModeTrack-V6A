#pragma once
#include <algorithm>
#include <cmath>

struct Settings {
    float input=0, thresh=-18, attack=1, release=250, output=0, mix=1, headroom=0,
          tone=0, freq=100, sat=1, harm=0.5f;
    bool sidechain=false, link=true, limit=false, ms=false;
};

class Dsp {
public:
    float grDb = 0;
    void prepare(double rate) { sr = (float) rate; reset(); }
    void reset() { env[0]=env[1]=hp[0]=hp[1]=lp[0]=lp[1]=dcx[0]=dcx[1]=dcy[0]=dcy[1]=0; first=true; }

    void process(float* l, float* r, int n, const Settings& s) {
        const float sm = coef(20.0f), att = coef(s.attack), rel = coef(s.release);
        const float hpC = std::exp(-6.2831853f*s.freq/sr), lpC = std::exp(-6.2831853f*1000.0f/sr);
        const float dcC = std::exp(-6.2831853f*8.0f/sr);
        const float target[6] = { lin(s.input), lin(s.output), s.mix, s.thresh, s.tone, lin(-s.headroom) };
        if (first) { std::copy(target, target+6, g); first=false; }
        const float ratio = s.limit ? 20.0f : 4.0f, knee = s.limit ? 1.0f : 8.0f;
        const float drive = 0.25f + s.sat*s.sat*0.9f, bias = 0.35f*s.harm;
        const float offset = std::tanh(bias), norm = drive*(1.0f-offset*offset);
        float maxGr = 0;
        for (int i=0; i<n; ++i) {
            for (int k=0;k<6;++k) g[k] = target[k] + sm*(g[k]-target[k]);
            float dry[2] = { l[i], r ? r[i] : l[i] };
            float x[2] = { dry[0]*g[0], dry[1]*g[0] };
            const bool ms = s.ms && r;
            if (ms) { float m=(x[0]+x[1])*0.5f, sd=(x[0]-x[1])*0.5f; x[0]=m; x[1]=sd; }
            float level[2];
            for (int c=0;c<2;++c) {
                hp[c] = x[c] + hpC*(hp[c]-x[c]);                  // seguidor paso bajo
                level[c] = std::abs(s.sidechain ? x[c]-hp[c] : x[c]);
            }
            if (s.link) level[0]=level[1]=std::max(level[0],level[1]);
            for (int c=0;c<2;++c) {
                const float over = 20.0f*std::log10(level[c]+1.0e-9f) - g[3];
                float gr = 0;
                if (over >= knee*0.5f) gr = over*(1.0f-1.0f/ratio);
                else if (over > -knee*0.5f) { float k=over+knee*0.5f; gr=(1.0f-1.0f/ratio)*k*k/(2.0f*knee); }
                const float a = gr > env[c] ? att : rel;
                env[c] = gr + a*(env[c]-gr);
                maxGr = std::max(maxGr, env[c]);
                float y = x[c]*lin(-env[c]) * g[5];
                const float wet = (std::tanh(drive*y + bias) - offset) / norm;  // etapa "valvula"
                const float dc = wet - dcx[c] + dcC*dcy[c];
                dcx[c]=wet; dcy[c]=dc;
                y = dc / g[5];
                lp[c] = y + lpC*(lp[c]-y);                        // tono tipo tilt
                x[c] = y + g[4]*0.4f*((y-lp[c]) - lp[c]);
            }
            if (ms) { float m=x[0], sd=x[1]; x[0]=m+sd; x[1]=m-sd; }
            const float out[2] = { x[0]*g[1], x[1]*g[1] };
            l[i] = dry[0] + g[2]*(out[0]-dry[0]);
            if (r) r[i] = dry[1] + g[2]*(out[1]-dry[1]);
        }
        grDb = maxGr;
    }
private:
    float coef(float ms) const { return std::exp(-1.0f/(0.001f*ms*sr)); }
    static float lin(float db) { return std::pow(10.0f, db*0.05f); }
    float sr=48000, env[2]{}, hp[2]{}, lp[2]{}, dcx[2]{}, dcy[2]{}, g[6]{};
    bool first=true;
};
