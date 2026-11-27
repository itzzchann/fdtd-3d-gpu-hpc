#include <cstdio>
int main(){cudaDeviceProp p;if(cudaGetDeviceProperties(&p,0)){puts("no device");return 1;}
printf("%s SM=%d L2=%d KB smem/SM=%zu KB maxThr/SM=%d memBus=%d bit\n",p.name,p.multiProcessorCount,p.l2CacheSize/1024,p.sharedMemPerMultiprocessor/1024,p.maxThreadsPerMultiProcessor,p.memoryBusWidth);}
