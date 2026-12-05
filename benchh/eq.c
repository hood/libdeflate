/* Compress a random mix of slice sizes with ONE reused compressor and with a
 * FRESH compressor per call; print a hash of all outputs. Run against base and
 * branch: hashes must match, and reused == fresh within a build. */
#include <libdeflate.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long fnv(unsigned long h,const unsigned char*p,size_t n){for(size_t i=0;i<n;i++){h^=p[i];h*=1099511628211UL;}return h;}
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb"); fseek(f,0,SEEK_END); size_t n=ftell(f); fseek(f,0,SEEK_SET);
  unsigned char*in=malloc(n); fread(in,1,n,f); fclose(f);
  size_t sizes[]={0,1,2,3,4,5,6,7,8,9,15,16,17,31,32,33,55,56,63,64,100,255,256,257,1000,1023,1024,1025,2047,2048,2049,4095,4096,4097,8191,8192,8193,16383,16384,16385,32767,32768,32769,65536,200000,1<<20};
  int ns=sizeof(sizes)/sizeof(sizes[0]);
  unsigned char*out=malloc(2<<20),*out2=malloc(2<<20);
  int bad=0;
  for(int lvl=0;lvl<=12;lvl++){
    struct libdeflate_compressor*c=libdeflate_alloc_compressor(lvl);
    unsigned long h=14695981039346656037UL; srand(lvl*7+1);
    for(int it=0;it<400;it++){
      size_t sz=sizes[rand()%ns]; if(sz>n)sz=n; size_t off=sz<n?(size_t)rand()%(n-sz+1):0;
      /* also try highly repetitive input */
      const unsigned char*src=in+off; unsigned char rep[70000];
      if(it%13==0 && sz<=sizeof(rep)){memset(rep,'a'+it%3,sz); src=rep;}
      size_t a=libdeflate_deflate_compress(c,src,sz,out,2<<20);
      struct libdeflate_compressor*fc=libdeflate_alloc_compressor(lvl);
      size_t b=libdeflate_deflate_compress(fc,src,sz,out2,2<<20); libdeflate_free_compressor(fc);
      if(a!=b||memcmp(out,out2,a)){printf("MISMATCH reuse/fresh lvl=%d sz=%zu\n",lvl,sz);bad=1;}
      h=fnv(h,out,a); h=fnv(h,(unsigned char*)&a,sizeof a);
    }
    printf("L%d %016lx\n",lvl,h); libdeflate_free_compressor(c);
  }
  return bad;
}
