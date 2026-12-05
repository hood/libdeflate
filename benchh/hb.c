#include <libdeflate.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
/* modes: c d (raw) z Z (zlib) g G (gzip) a (alloc+c+free) A (alloc+d+free) k (crc32) l (adler32) */
int main(int argc,char**argv){
  char mode=argv[1][0]; int lvl=atoi(argv[2]); size_t chunk=atol(argv[3]);
  double secs=argc>5?atof(argv[5]):1.0; int reps=argc>6?atoi(argv[6]):5;
  FILE*f=fopen(argv[4],"rb"); fseek(f,0,SEEK_END); size_t n=ftell(f); fseek(f,0,SEEK_SET);
  if(argc>7){size_t lim=atol(argv[7]); if(lim<n)n=lim;}
  unsigned char*in=malloc(n); fread(in,1,n,f); fclose(f);
  size_t nch=(n+chunk-1)/chunk;
  struct libdeflate_compressor*c=libdeflate_alloc_compressor(lvl);
  struct libdeflate_decompressor*d=libdeflate_alloc_decompressor();
  size_t bound=libdeflate_gzip_compress_bound(c,chunk);
  unsigned char*cb=malloc(bound*nch); size_t*cl=malloc(nch*sizeof(size_t)); unsigned char*out=malloc(chunk);
  size_t tot=0; unsigned long sink=0;
  for(size_t i=0;i<nch;i++){size_t l=i*chunk+chunk>n?n-i*chunk:chunk;
    cl[i]= mode=='z'||mode=='Z' ? libdeflate_zlib_compress(c,in+i*chunk,l,cb+i*bound,bound) :
           mode=='g'||mode=='G' ? libdeflate_gzip_compress(c,in+i*chunk,l,cb+i*bound,bound) :
           libdeflate_deflate_compress(c,in+i*chunk,l,cb+i*bound,bound); tot+=cl[i];}
  double res[64];
  for(int r=0;r<reps;r++){
    double t0=now(); long it=0;
    do{ for(size_t i=0;i<nch;i++){size_t l=i*chunk+chunk>n?n-i*chunk:chunk; size_t ao=0; int e=0;
        switch(mode){
        case 'c': sink+=libdeflate_deflate_compress(c,in+i*chunk,l,cb+i*bound,bound);break;
        case 'z': sink+=libdeflate_zlib_compress(c,in+i*chunk,l,cb+i*bound,bound);break;
        case 'g': sink+=libdeflate_gzip_compress(c,in+i*chunk,l,cb+i*bound,bound);break;
        case 'a': {struct libdeflate_compressor*cc=libdeflate_alloc_compressor(lvl); sink+=libdeflate_deflate_compress(cc,in+i*chunk,l,cb+i*bound,bound); libdeflate_free_compressor(cc);break;}
        case 'd': e=libdeflate_deflate_decompress(d,cb+i*bound,cl[i],out,l,&ao);break;
        case 'Z': e=libdeflate_zlib_decompress(d,cb+i*bound,cl[i],out,l,&ao);break;
        case 'G': e=libdeflate_gzip_decompress(d,cb+i*bound,cl[i],out,l,&ao);break;
        case 'A': {struct libdeflate_decompressor*dd=libdeflate_alloc_decompressor(); e=libdeflate_deflate_decompress(dd,cb+i*bound,cl[i],out,l,&ao); libdeflate_free_decompressor(dd);break;}
        case 'k': sink+=libdeflate_crc32(0,in+i*chunk,l); ao=l; break;
        case 'l': sink+=libdeflate_adler32(1,in+i*chunk,l); ao=l; break;
        default: ao=l;
        }
        if(e|| (mode!='c'&&mode!='z'&&mode!='g'&&mode!='a'&&ao!=l)){fprintf(stderr,"bad %d\n",e);return 1;}
      } it++; } while(now()-t0<secs);
    res[r]=(now()-t0)/it;
  }
  qsort(res,reps,sizeof(double),cmp);
  printf("%c L%d chunk=%zu ratio=%.3f%% median=%.1f MB/s spread=[%.1f,%.1f] per_call=%.3f us min_call=%.3f us sink=%lu\n",mode,lvl,chunk,100.0*tot/n,
    n/res[reps/2]/1e6, n/res[reps-1]/1e6, n/res[0]/1e6, res[reps/2]/nch*1e6, res[0]/nch*1e6, sink&1);
  return 0;
}
