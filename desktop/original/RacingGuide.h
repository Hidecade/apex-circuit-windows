// Authored-course guide generation. No ROM routes or speed tuning are embedded.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace apex {
struct RacingGuide {
    struct Road {double yaw,width;};
    struct Corner {double entry,apex,exit,sign,amplitude;};
    std::vector<double> offsets;
    std::vector<Corner> corners;
    double length=0,step=0;
    static double smooth(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
    void build(const std::vector<Road>&road,double spacing,double edgeClearance=3.7,double maxAmplitude=5.,double maxSlope=.020){
        int n=int(road.size());step=spacing;length=n*step;offsets.assign(n,0);corners.clear();if(n<16||step<=0)return;
        constexpr double tau=6.283185307179586;
        auto wrap=[&](int i){return(i%n+n)%n;};
        // Average heading over a physical distance, so small Blender tessellation
        // changes do not turn one long bend into many artificial apexes.
        int radius=std::max(1,int(std::round(30/step)));
        std::vector<double> curvature(n);
        for(int i=0;i<n;i++)curvature[i]=std::remainder(road[wrap(i+radius)].yaw-road[wrap(i-radius)].yaw,tau)/(2*radius*step);
        int origin=int(std::min_element(curvature.begin(),curvature.end(),[](double a,double b){return std::abs(a)<std::abs(b);})-curvature.begin());
        struct Run {double begin,end,weight,moment,sign;};std::vector<Run> runs;
        for(int j=0;j<n;){
            int i=wrap(origin+j);double k=curvature[i];int sign=k>.0014?1:k<-.0014?-1:0;
            if(!sign){j++;continue;}
            int begin=j;double weight=0,moment=0;
            while(j<n){double v=curvature[wrap(origin+j)];int side=v>.0014?1:v<-.0014?-1:0;if(side!=sign)break;double w=std::abs(v)*step;weight+=w;moment+=(origin+j)*step*w;j++;}
            if((j-begin)*step>=35&&weight>=.12){
                Run run{(origin+begin)*step,(origin+j)*step,weight,moment,double(sign)};
                if(!runs.empty()&&runs.back().sign==run.sign&&run.begin-runs.back().end<90){auto&last=runs.back();last.end=run.end;last.weight+=run.weight;last.moment+=run.moment;}
                else runs.push_back(run);
            }
        }
        // Merge a turn that straddles the periodic array seam.
        if(runs.size()>1&&runs.front().sign==runs.back().sign&&runs.front().begin+length-runs.back().end<90){
            auto first=runs.front();runs.erase(runs.begin());auto&last=runs.back();last.end=first.end+length;last.weight+=first.weight;last.moment+=first.moment+length*first.weight;
        }
        for(const auto&run:runs){
            double apex=run.moment/run.weight;
            double margin=std::clamp((run.end-run.begin)*.22,65.,135.);
            double amplitude=1e9;
            for(double s=run.begin-margin;s<=run.end+margin;s+=step)amplitude=std::min(amplitude,std::max(0.,road[wrap(int(std::floor(s/step)))].width/2-edgeClearance));
            // Keep room for per-car route variation and parallel traffic.
            amplitude=std::min(maxAmplitude,amplitude)*std::clamp(run.weight/.55,0.,1.);
            corners.push_back({run.begin-margin,apex,run.end+margin,run.sign,amplitude});
        }
        for(int i=0;i<n;i++){
            double total=0,weights=0,coverage=0,s=i*step;
            for(const auto&c:corners){
                double at=s+std::round((c.apex-s)/length)*length;
                double u=at<c.apex?(at-c.entry)/(c.apex-c.entry):(c.exit-at)/(c.exit-c.apex);
                if(u<=0)continue;
                // Outside before/after the turn, inside at the apex. Overlapping
                // turns blend, rather than demanding two incompatible exits.
                double fade=smooth(u/.22),weight=fade*(.1+.9*u*u*u*u),d=c.sign*c.amplitude*(-1+2*smooth(u));
                total+=weight*d;weights+=weight;coverage+=fade;
            }
            offsets[i]=total/std::max(.000001,weights)*std::min(1.,coverage);
        }
        // Constrain the spatial slope to match the existing lateral controller.
        // This modifies guides only, never the source speed or heading functions.
        double slope=maxSlope;
        auto lower=offsets,upper=offsets;
        // Periodic Lipschitz envelopes: their midpoint bounds both directions
        // without the one-sided bias of clipping only the next sample.
        for(int pass=0;pass<2;pass++){
            for(int i=0;i<n;i++){int j=wrap(i-1);lower[i]=std::min(lower[i],lower[j]+slope*step);upper[i]=std::max(upper[i],upper[j]-slope*step);}
            for(int i=n-1;i>=0;i--){int j=wrap(i+1);lower[i]=std::min(lower[i],lower[j]+slope*step);upper[i]=std::max(upper[i],upper[j]-slope*step);}
        }
        for(int i=0;i<n;i++)offsets[i]=(lower[i]+upper[i])*.5;
    }
    double at(double s,int profile=0)const{
        if(offsets.empty()||length<=0)return 0;
        double f=std::fmod(s,length)/step;if(f<0)f+=offsets.size();int i=std::min(int(offsets.size())-1,int(f));double t=f-i;
        // Deterministic small differences; no time oscillation or pace multiplier.
        double variation=((profile*7)%5-2)*1.0;
        return offsets[i]*(1-t)+offsets[(i+1)%offsets.size()]*t+variation;
    }
};
}
