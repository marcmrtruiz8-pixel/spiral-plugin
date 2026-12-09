// Runs the C++ engine on the same input and schedule as make_ref.js and compares.
#include "../Source/SpiralDSP.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
static std::vector<float> rd (const std::string& f){std::ifstream i(f,std::ios::binary|std::ios::ate);size_t n=i.tellg();i.seekg(0);std::vector<float> v(n/4);i.read((char*)v.data(),n);return v;}
int main (int argc, char** argv){
  std::string dir = argc > 1 ? argv[1] : ".";
  auto inL=rd(dir+"/in_l.f32"),inR=rd(dir+"/in_r.f32"),refL=rd(dir+"/ref_l.f32"),refR=rd(dir+"/ref_r.f32");
  FILE* f=fopen((dir+"/sched.txt").c_str(),"r");double sr;int B,blocks;fscanf(f,"%lf %d %d",&sr,&B,&blocks);
  bool exact = argc > 2 && std::string(argv[2])=="exact";
  spiral::SpiralDSP d; d.cubic=!exact; d.smoothing=!exact;
  spiral::Params p; p.timeMs=250; d.setParams(p); d.prepare(sr);
  std::vector<float> oL(inL.size()),oR(inL.size());
  for(int b=0;b<blocks;b++){int on,fz,b0,b1,b2;float ms,dep,gl,fbm,df,tone,wd,vol;
    fscanf(f,"%d %d %f %f %f %d %d %d %f %f %f %f %f",&on,&fz,&ms,&dep,&gl,&b0,&b1,&b2,&fbm,&df,&tone,&wd,&vol);
    p.on=on;p.freeze=fz;p.timeMs=ms;p.depth=dep;p.glideMs=gl;p.bands[0]=b0;p.bands[1]=b1;p.bands[2]=b2;p.fbMax=fbm;p.diffusion=df;p.colourHz=tone;p.width=wd;p.volume=vol;
    d.setParams(p); size_t o=(size_t)b*B; d.process(&inL[o],&inR[o],&oL[o],&oR[o],B);}
  double mx=0,err=0,ref=0;for(size_t i=0;i<oL.size();i++){double e=oL[i]-refL[i],e2=oR[i]-refR[i];mx=std::max({mx,std::fabs(e),std::fabs(e2)});err+=e*e+e2*e2;ref+=refL[i]*refL[i]+refR[i]*refR[i];}
  double snr=10*std::log10(ref/std::max(err,1e-30));
  printf("%s mode: max abs diff %.6g, signal/difference %.1f dB\n", exact?"exact":"plugin", mx, snr);
  FILE* g=fopen((dir+(exact?"/cpp_exact.raw":"/cpp_plugin.raw")).c_str(),"wb");
  for(size_t i=0;i<oL.size();i++){fwrite(&oL[i],4,1,g);fwrite(&oR[i],4,1,g);} fclose(g);
  return exact ? (mx < 1e-3 ? 0 : 1) : 0;
}
