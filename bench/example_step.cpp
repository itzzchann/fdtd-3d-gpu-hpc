// Vi du mot buoc thoi gian (muc 2.5.2 cua bao cao).
// g++ -std=c++17 -Iinclude bench/example_step.cpp -o example_step && ./example_step
#include "fdtd/kernel.hpp"
#include <cstdio>
#include <vector>
using namespace fdtd;
int main(){int n=9;std::vector<double> f[6];for(auto&a:f)a.assign(n*n*n,0);double e0=8.8541878128e-12,m0=1.25663706212e-6;
std::vector<double> ce(n*n*n,1e-12/e0),ch(n*n*n,1e-12/m0);
View v{f[0].data(),f[1].data(),f[2].data(),f[3].data(),f[4].data(),f[5].data(),ce.data(),ch.data(),n,n,n,1000,1000,1000};
auto id=[&](int i,int j,int k){return (std::size_t)((i*n+j)*n+k);};v.ez[id(4,4,4)]=1;
for(int i=0;i<n-1;i++)for(int j=0;j<n-1;j++)for(int k=0;k<n-1;k++)update_h_cell(v,id(i,j,k));
const char*N[]={"Ex","Ey","Ez","Hx","Hy","Hz"};
auto d=[&](int a,int b){for(int c=a;c<b;c++)for(int i=0;i<n;i++)for(int j=0;j<n;j++)for(int k=0;k<n;k++)if(f[c][id(i,j,k)]!=0)printf("%s(%+d,%+d,%+d)=%.6g\n",N[c],i-4,j-4,k-4,f[c][id(i,j,k)]);};
d(3,6);puts("--E");
for(int i=0;i<n-1;i++)for(int j=0;j<n-1;j++)for(int k=0;k<n-1;k++)update_e_cell(v,i,j,k,id(i,j,k));d(0,3);
printf("ce/d=%g ch/d=%g\n",ce[0]*1000,ch[0]*1000);}
