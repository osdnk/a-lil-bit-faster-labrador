#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pack.h"
#include "proofsystem.h"
#include "polx.h"
#include "polz.h"
#include "test_proofsystem_setup.h"
#include "randombytes.h"
#include "comkey.h"
#include "fips202.h"
#include "labrador.h"

static shake128incctx rng;
static int rng_init = 0;

void randombytes(uint8_t *out, size_t outlen){
  if(!rng_init){
    shake128_inc_init(&rng);
    shake128_inc_absorb(&rng, (const uint8_t *)"labrador-fp", 11);
    shake128_inc_finalize(&rng);
    rng_init = 1;
  }
  shake128_inc_squeeze(out, outlen, &rng);
}

static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+1e-9*t.tv_nsec; }

static size_t mlen(const lab_params p){
  if(p->compressed) return 4*p->kappa[2];
  if(!p->tail) return 2*p->kappa[1] + LIFTS;
  return p->len[LAB_INCOM] + p->len[LAB_QUADG] + p->len[LAB_LIFT] + p->len[LAB_LING];
}

static void run(size_t r, size_t len, size_t ncnst, int zk, int reps, int quiet){
  size_t nn, iwtbits, pibits, nonce, i, j, nnout;
  polxvec sxl, *sxq; statement ist; witness iwt; pack_params pp; pack_proof pi;
  uint8_t seed[16] = {0x5e, (uint8_t)r, (uint8_t)(len>>8), (uint8_t)len, (uint8_t)ncnst, (uint8_t)zk};
  uint8_t fp[16];
  double tp = 1e9, tv = 1e9;
  int ok = 1;
  shake128incctx h;

  for(int it=0; it<reps; it++){
    rng_init = 0;
    nonce = 0;
    witness_init(iwt, r, r);
    ps_witness_set(iwt, sxl, &sxq, &nn, &iwtbits, len, seed, &nonce);
    comkey_init(nn);
    statement_init(ist, iwt->r, iwt->r);
    ps_statement_set(ist, iwt, sxl, sxq, nn, ncnst, seed, &nonce);
    if(!verify(ist, iwt)){ fprintf(stderr,"input statement fails\n"); exit(1); }
    pack_params_gen(pp, &pibits, ist, zk, iwtbits);
    double t0 = now();
    pack_prove(pi, ist, iwt, pp);
    double t1 = now();
    ok &= pack_verify(ist, pp, pi);
    double t2 = now();
    if(t1-t0 < tp) tp = t1-t0;
    if(t2-t1 < tv) tv = t2-t1;

    shake128_inc_init(&h);
    for(i=0;i<pp->np;i++){
      if(pp->zkp != NULL && i == pp->zkround) continue;
      shake128_inc_absorb(&h, (const uint8_t *)pi->p[i]->m[0], mlen(pp->p[i])*sizeof(polz));
      if(!pp->p[i]->compressed && !pp->p[i]->tail)
        shake128_inc_absorb(&h, (const uint8_t *)pi->p[i]->p, sizeof(pi->p[i]->p));
    }
    nnout = 0;
    for(j=0;j<pi->owt->r;j++) nnout += pi->owt->n[j];
    shake128_inc_absorb(&h, (const uint8_t *)pi->owt->n, pi->owt->r*sizeof(size_t));
    shake128_inc_absorb(&h, (const uint8_t *)pi->owt->s[0], nnout*sizeof(poly));
    shake128_inc_finalize(&h);
    shake128_inc_squeeze(fp, 16, &h);

    free(sxq); polxvec_free(sxl); statement_free(ist); witness_free(iwt);
    pack_proof_free(pi); pack_params_free(pp); comkey_free();
  }
  printf("r=%-3zu len=%-6zu ncnst=%zu zk=%d  prove=%8.4fs verify=%8.4fs ok=%d fp=", r, len, ncnst, zk, tp, tv, ok);
  for(i=0;i<8;i++) printf("%02x", fp[i]);
  printf("\n");
  fflush(stdout);
  (void)quiet;
}

static void run_ldr(size_t r, size_t len, size_t ncnst, int reps){
  size_t nn, iwtbits, pibits, owtbits, nonce, i, j, nnout;
  polxvec sxl, *sxq; statement ist, ostp, ostv; witness iwt, owt; lab_params pp; lab_proof pi;
  uint8_t seed[16] = {0x1d, (uint8_t)r, (uint8_t)(len>>8), (uint8_t)len, (uint8_t)ncnst};
  uint8_t fp[16];
  double tp = 1e9, tv = 1e9;
  int ok = 1, ret;
  shake128incctx h;

  for(int it=0; it<reps; it++){
    rng_init = 0;
    nonce = 0;
    witness_init(iwt, r, r);
    ps_witness_set(iwt, sxl, &sxq, &nn, &iwtbits, len, seed, &nonce);
    comkey_init(nn);
    statement_init(ist, iwt->r, iwt->r);
    ps_statement_set(ist, iwt, sxl, sxq, nn, ncnst, seed, &nonce);
    if(!verify(ist, iwt)){ fprintf(stderr,"input statement fails\n"); exit(1); }
    if(lab_params_gen(pp, &pibits, &owtbits, ist, 0, 0, 0, 1, 1, JL_L2_SLACK)){ fprintf(stderr,"no params\n"); exit(1); }
    double t0 = now();
    ldr_prove(pi, ostp, owt, ist, iwt, pp);
    double t1 = now();
    ret = ldr_reduce(ostv, ist, pi, pp);
    double t2 = now();
    ok &= (ret == 0);
    if(ret == 0){ ok &= verify(ostv, owt); statement_free(ostv); }
    ok &= verify(ostp, owt);
    if(t1-t0 < tp) tp = t1-t0;
    if(t2-t1 < tv) tv = t2-t1;

    shake128_inc_init(&h);
    shake128_inc_absorb(&h, (const uint8_t *)pi->m[0], mlen(pp)*sizeof(polz));
    shake128_inc_absorb(&h, (const uint8_t *)pi->p, sizeof(pi->p));
    nnout = 0;
    for(j=0;j<owt->r;j++) nnout += owt->n[j];
    shake128_inc_absorb(&h, (const uint8_t *)owt->n, owt->r*sizeof(size_t));
    shake128_inc_absorb(&h, (const uint8_t *)owt->s[0], nnout*sizeof(poly));
    shake128_inc_finalize(&h);
    shake128_inc_squeeze(fp, 16, &h);

    free(sxq); polxvec_free(sxl); statement_free(ist); statement_free(ostp);
    witness_free(iwt); witness_free(owt); lab_params_free(pp); lab_proof_free(pi); comkey_free();
  }
  printf("LDR r=%-3zu len=%-6zu ncnst=%zu      prove=%8.4fs verify=%8.4fs ok=%d fp=", r, len, ncnst, tp, tv, ok);
  for(i=0;i<8;i++) printf("%02x", fp[i]);
  printf("\n");
  fflush(stdout);
}

int main(int argc, char **argv){
  int reps = argc > 2 ? atoi(argv[2]) : 1;
  const char *mode = argc > 1 ? argv[1] : "quick";
  if(!strcmp(mode, "quick") || !strcmp(mode, "full")){
    run(1, 1024, 2, 0, reps, 1);
    run(5, 1000, 5, 0, reps, 1);
    run(20, 1000, 5, 0, reps, 1);
    run(2, 2000, 5, 0, reps, 1);
    run(1, 4096, 2, 0, reps, 1);
    run(2, 4096, 0, 0, reps, 1);
    run(1, 1024, 2, 1, reps, 1);
    run(5, 2000, 2, 1, reps, 1);
  }
  if(!strcmp(mode, "full") || !strcmp(mode, "bench")){
    run(1, 16384, 2, 0, reps, 1);
    run(5, 10000, 2, 0, reps, 1);
    run(1, 65536, 2, 0, reps, 1);
  }
  if(!strcmp(mode, "quick") || !strcmp(mode, "full") || !strcmp(mode, "ldr")){
    run_ldr(1, 4096, 2, reps);
    run_ldr(5, 2000, 5, reps);
  }
  if(!strcmp(mode, "full") || !strcmp(mode, "bench") || !strcmp(mode, "ldr")){
    run_ldr(1, 65536, 2, reps);
    run_ldr(5, 10000, 2, reps);
  }
  if(!strcmp(mode, "ldrbig")) run_ldr(1, 65536, 2, reps);
  if(!strcmp(mode, "zk")){
    run(1, 1024, 2, 1, reps, 1);
    run(5, 2000, 2, 1, reps, 1);
  }
  if(!strcmp(mode, "altq")){
    run(1, 1024, 2, 0, reps, 1);
    run(5, 1000, 5, 0, reps, 1);
    run(20, 1000, 5, 0, reps, 1);
    run(2, 2000, 5, 0, reps, 1);
    run(1, 4096, 2, 0, reps, 1);
    run(2, 4096, 0, 0, reps, 1);
    run_ldr(1, 4096, 2, reps);
    run_ldr(5, 2000, 5, reps);
  }
  if(!strcmp(mode, "small")){
    run(20, 1000, 5, 0, reps, 1);
    run(1, 4096, 2, 0, reps, 1);
    run(1, 1024, 2, 1, reps, 1);
  }
  if(!strcmp(mode, "zkbig")) run(1, 16384, 2, 1, reps, 1);
  if(!strcmp(mode, "big")){
    run(1, 65536, 2, 0, reps, 1);
  }
  return 0;
}
