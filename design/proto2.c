/* prototype: discretisation of the TS1 diode-ladder core; oscillation threshold k and ring frequency vs cutoff */
#include <stdio.h>
#include <math.h>
static const double r1=0.033/0.018;
static int scheme;
static double run(double G,double k,int os,int n,double *ring){
  double v[4]={0},prev=0; int last=-1,cnt=0; double per=0; double a=0,b=0;
  for(int i=0;i<n;i++){ double x=i==0?1e-3:0;
    for(int s=0;s<os;s++){ double u=x-k*2*v[3];
      if(scheme==0){ v[0]=(v[0]+G*r1*(u+v[1]))/(1+G*r1); v[1]=(v[1]+G*(v[0]+v[2]))/(1+2*G); v[2]=(v[2]+G*(v[1]+v[3]))/(1+2*G); v[3]=(v[3]+G*v[2])/(1+3*G);}
      else { v[0]+=G*r1*(u-(v[0]-v[1])); v[1]+=G*((v[0]-v[1])-(v[1]-v[2])); v[2]+=G*((v[1]-v[2])-(v[2]-v[3])); v[3]+=G*((v[2]-v[3])-2*v[3]); }
    }
    if(fabs(v[3])>1e9) return 99;
    if(i>n/3 && i<2*n/3 && fabs(v[3])>b) b=fabs(v[3]);
    if(i>=2*n/3 && fabs(v[3])>a) a=fabs(v[3]);
    if(i>n/3 && prev<0 && v[3]>=0){ if(last>=0){per+=i-last;cnt++;} last=i; }
    prev=v[3];
  }
  if(ring) *ring = cnt? 44100.0/(per/cnt):0;
  return b>0?a/b:0;
}
int main(){ int oss[]={1,2,3}; double fs[]={100,500,1000,2500,5000,8000,12000,16000};
 for(scheme=0;scheme<2;scheme++) for(int o=0;o<3;o++) for(int j=0;j<8;j++){ int os=oss[o]; double G=2*M_PI*fs[j]/1.631/(os*44100.0);
   double lo=0,hi=200; for(int it=0;it<40;it++){ double m=(lo+hi)/2; if(run(G,m,os,20000,0)>1) hi=m; else lo=m; }
   double ring; run(G,lo*0.999,os,40000,&ring);
   printf("%s os%d f%6.0f G%.4f thr %7.2f ring %8.1f\n", scheme?"gs ":"dgs",os,fs[j],G,lo*2,ring); }
}
