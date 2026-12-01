/* SPDX-License-Identifier: GPL-3.0-only */
/* FUNC executes ordered statements once per sample. No allocation, jumps,
 * recursion or data-dependent loops: at most FVM_MAXINS operations/sample. */
static int fvm_func_sblk(const fvm_prog_t *p,const fvm_env_t *e,fvm_scratch_t *sc,uint32_t n,uint32_t *out);
/* (v1.1b12) the locals fvm_func_sblk gives p (its scratch's slots above the stack's deepest); -1: it cannot (a user
 * state, too deep: the sample loop; a library program refused so by the compiler) */
static __attribute__((noinline)) int fvm_func_nloc(const fvm_prog_t *p)
{
    uint32_t nloc=0,pc;
    for(pc=0;pc<p->n;pc++){const fvm_ins_t*in=&p->ins[pc];
        if(in->md==FM_STATE&&in->op!=FO_LIB)return -1;
        if(in->md==FM_LOCAL&&in->k+1u>nloc)nloc=in->k+1u;}
    return p->depth+nloc>FVM_DEPTH?-1:(int)nloc;
}
static __attribute__((noinline)) void fvm_func_run(const fvm_prog_t *p,const fvm_env_t *e,fvm_scratch_t *sc,uint32_t n,uint32_t *out)
{
    if(n>FVM_BLK)n=FVM_BLK;
    if(!(p->lib&FL_YRUN)&&(p->lib&31u)&&sc&&fvm_func_sblk(p,e,sc,n,out))return;   /* (B2: y, the sample loop below) */  /* (v1.1b12) the library's: a block at a time (ph lp hp alone: the
                                                         * sample loop as before, their path unchanged; fvm_func_sblk gives the
                                                         * same samples for them too: tests/funclib_test.c) */
    for(uint32_t i=0;i<n;i++){
        uint32_t stack[FVM_DEPTH],local[10]={0},sp=0;
        for(uint32_t pc=0;pc<p->n;pc++){
            const fvm_ins_t*in=&p->ins[pc];uint32_t op=in->op,b=in->k,a;
            if(op==FO_LIB&&(in->k&63u)==FL_Y){stack[sp++]=e->ls?(uint32_t)e->ls[FL_ST-1u]:0u;continue;}
            if(op==FO_LIB){uint32_t na=in->sl&3u,z=na>2u?stack[--sp]:0,y=na>1u?stack[--sp]:0;sp+=!na;   /* (funclib B2: y's
                                                         * programs here, a sample at a time) */
                fvm_lib_blk(in,e,i,1,&stack[sp-1],na>1u?&y:0,na>2u?&z:0);continue;}
            if(op==FO_SAVE){
                a=stack[--sp];
                if(in->md==FM_STATE)e->state[b]=(int32_t)a;else local[b]=a;
                continue;
            }
            if(in->md==FM_ARR)b=e->arr[b]?e->arr[b][i]:0;
            else if(in->md==FM_UNI)b=e->u[b];
            else if(in->md==FM_LOCAL)b=local[b];
            else if(in->md==FM_STATE)b=(uint32_t)e->state[b];
            if(op==FO_PUSH){stack[sp++]=b;continue;}
            if(FO_ISBIN(op)||op==FO_LP||op==FO_HP){if(in->md==FM_STK)b=stack[--sp];}
            a=stack[sp-1];
            if(FO_ISBIN(op)){stack[sp-1]=fvm_op2(op,a,b);continue;}
            if(FO_ISUN(op)){stack[sp-1]=fvm_op1(op,a);continue;}
            switch(op){
            case FO_MUSIC:{uint32_t z=0,y=0;if(in->k<2u){z=stack[--sp];y=stack[--sp];}stack[sp-1]=fvm_music(in->k,stack[sp-1],y,z,e,i);break;}
            case FO_SEL:{uint32_t y=stack[--sp],x=stack[--sp];stack[sp-1]=stack[sp-1]?x:y;break;}
            case FO_TAB:stack[sp-1]=p->pool[(in->k>>8)+a%(in->k&255u)];break;
            case FO_PH:{uint32_t q=(uint32_t)e->state[in->sl&7u];q+=(uint32_t)(((int64_t)(int32_t)a*FVM_PH_K)>>16);e->state[in->sl&7u]=(int32_t)q;stack[sp-1]=q>>16;break;}
            case FO_LP:case FO_HP:{int32_t *q=&e->state[in->sl&7u],k=clamp((int32_t)b,0,65536);*q+=(int32_t)((((int64_t)(int32_t)a-*q)*k)>>16);stack[sp-1]=op==FO_LP?(uint32_t)*q:a-(uint32_t)*q;break;}
            }
        }
        out[i]=sp?stack[0]:0;
        if((p->lib&FL_YRUN)&&e->ls)e->ls[FL_ST-1u]=(int32_t)out[i];   /* (y: the result kept for the next sample) */
    }
}

/* (funcplay) eu() through DENSITY: thinned (its hits taken away) or filled (steps added), by a hash of the step */
static __attribute__((noinline)) uint32_t fu_eu(const fu_cx_t*c,uint32_t s,uint32_t seed)
{
    int32_t h=(int32_t)(fvm_hash(s*0x85EBCA77u^seed^c->seed)&127u);
    return c->dens<0?(h<-2*c->dens?0u:fvm_eu(s,seed)):h<2*c->dens?1u:fvm_eu(s,seed);
}
static uint32_t fvm_func_sop(const fvm_prog_t*,const fvm_env_t*,fvm_scratch_t*,uint32_t);
/* (BYTE 0.16, the owner: "MATH in FUNC is what costs most") a FUNC with no state of its own (no state, ph, lp, hp: every
 * sample its own, none depending on the one before) runs as the block machine does: each instruction over the block's
 * samples at once, not the whole program a sample (its decoding once a block, not 32 times). Its locals in the scratch's
 * slots above the stack's deepest (no stack, no RAM of its own); 0: it does not fit, the sample loop runs it */
static __attribute__((noinline)) int fvm_func_block(const fvm_prog_t *p,const fvm_env_t *e,fvm_scratch_t *sc,uint32_t n,uint32_t *out)
{
    uint32_t nloc=0,pc,i,sp=0,base;
    for(pc=0;pc<p->n;pc++){const fvm_ins_t*in=&p->ins[pc];
        if(in->md==FM_STATE||in->op==FO_PH||in->op==FO_LP||in->op==FO_HP)return 0;
        if(in->md==FM_LOCAL&&in->k+1u>nloc)nloc=in->k+1u;}
    if(p->depth+nloc>FVM_DEPTH)return 0;
    base=FVM_DEPTH-nloc;
    if(n>FVM_BLK)n=FVM_BLK;
    for(pc=0;pc<p->n;pc++){
        const fvm_ins_t*in=&p->ins[pc];uint32_t op=in->op,b=in->k,md=in->md;const uint32_t*R=0;uint32_t*L;
        if(op==FO_SAVE){sp--;uint32_t*d=sc->s[base+b];const uint32_t*q=sc->s[sp];for(i=0;i<n;i++)d[i]=q[i];continue;}
        if(md==FM_ARR){R=e->arr[b];if(!R)b=0;}
        else if(md==FM_UNI)b=e->u[b];
        else if(md==FM_LOCAL)R=sc->s[base+b];
        if(op==FO_PUSH){L=sc->s[sp++];if(R)for(i=0;i<n;i++)L[i]=R[i];else for(i=0;i<n;i++)L[i]=b;continue;}
        if(FO_ISBIN(op)&&md==FM_STK)R=sc->s[--sp];
        L=sc->s[sp-1];
        if(FO_ISBIN(op)||FO_ISUN(op)){                 /* (cpupass: every operator its own loop, fvm_blk_op, the
                                                         * machine's; no copy of a constant: the stack's bytes counted) */
            if(op==FO_EU&&e->fx&&e->fx->dens){for(i=0;i<n;i++)L[i]=fu_eu(e->fx,L[i],R?R[i]:b);continue;}   /* (funcplay) */
            fvm_blk_op(op,L,R,b,n);
            continue;}
        switch(op){
        case FO_MUSIC:{const uint32_t*Z=0,*Y=0;if(in->k<2u){Z=sc->s[--sp];Y=sc->s[--sp];}L=sc->s[sp-1];
            for(i=0;i<n;i++){uint32_t x=L[i],y=Y?Y[i]:0u;   /* (funcplay: FUNC's groove on its calls, fu_music) */
                L[i]=e->fx&&fu_music(in->k,&x,&y,e,i)?0u:fvm_music(in->k,x,y,Z?Z[i]:0u,e,i);}break;}
        case FO_SEL:{const uint32_t*Y=sc->s[--sp],*X=sc->s[--sp];L=sc->s[sp-1];for(i=0;i<n;i++)L[i]=L[i]?X[i]:Y[i];break;}
        case FO_TAB:{const uint8_t*tb=p->pool+(in->k>>8);uint32_t len=in->k&255u;for(i=0;i<n;i++)L[i]=tb[L[i]%len];break;}
        default:break;
        }
    }
    {const uint32_t*r=sp?sc->s[0]:0;for(i=0;i<n;i++)out[i]=r?r[i]:0u;}
    return 1;
}

/* (v1.1b12, the owner's approved FUNC library) fvm_func_block's calls with a state of their own (ph lp hp, the library's:
 * each its own, none read by another instruction) over the block's samples, the state carried sample to sample inside
 * it: the same samples as the sample loop (fvm_func_run) gives (tests/funclib_test.c). In the flash, the block runner
 * in the RAM calling it (its stack's top, the instruction, the samples: the new top back) */
static __attribute__((noinline)) uint32_t fvm_func_sop(const fvm_prog_t *p,const fvm_env_t *e,fvm_scratch_t *sc,uint32_t q)
{
    const fvm_ins_t *in=&p->ins[q>>8&255u];             /* (q: sp << 16 | pc << 8 | n: the RAM's call, its fewest words) */
    uint32_t op=in->op,b=in->k,i,sp=q>>16,n=q&255u;const uint32_t*R=0;uint32_t*L;
    if(op==FO_LIB){uint32_t na=in->sl&3u;const uint32_t*Z=na>2u?sc->s[--sp]:0,*Y=na>1u?sc->s[--sp]:0;sp+=!na;   /* (y: pushed) */
        fvm_lib_blk(in,e,0,n,sc->s[sp-1],Y,Z);return sp;}
    if(in->md==FM_STK){if(op!=FO_PH)R=sc->s[--sp];}   /* (lp hp's k: its operand as the machine reads it; ph's none) */
    else if(in->md==FM_ARR){R=e->arr[b];if(!R)b=0;}
    else if(in->md==FM_UNI)b=e->u[b];
    else if(in->md==FM_LOCAL)R=sc->s[FVM_DEPTH-(uint32_t)fvm_func_nloc(p)+b];   /* (a local: fvm_func_sblk's place for it) */
    L=sc->s[sp-1];
    if(op==FO_PH){int32_t*q=&e->state[in->sl&7u];uint32_t s=(uint32_t)*q,K=FVM_PH_K<<(p->lib?e->sh:0u);
        for(i=0;i<n;i++){s+=(uint32_t)(((int64_t)(int32_t)L[i]*K)>>16);L[i]=s>>16;}*q=(int32_t)s;}
    else if(op==FO_LP||op==FO_HP){int32_t*q=&e->state[in->sl&7u],y=*q;
        for(i=0;i<n;i++){int32_t k=clamp((int32_t)(R?R[i]:b),0,65536),x=(int32_t)L[i];y+=(int32_t)((((int64_t)x-y)*k)>>16);
            L[i]=op==FO_LP?(uint32_t)y:(uint32_t)x-(uint32_t)y;}*q=y;}
    return sp;
}

/* (v1.1b12, the owner's approved FUNC library) fvm_func_block's twin for a FUNC whose calls keep a state of their own (ph
 * lp hp, the library's: carried inside each call, fvm_func_sop): a block at a time, in the flash (the RAM's has no room:
 * the stateless one there as it was). 0: it does not fit (a user state, too deep), the sample loop runs it */
static __attribute__((noinline)) int fvm_func_sblk(const fvm_prog_t *p,const fvm_env_t *e,fvm_scratch_t *sc,uint32_t n,uint32_t *out)
{
    uint32_t pc,i,sp=0,base;int nl=fvm_func_nloc(p);
    if(nl<0)return 0;
    base=FVM_DEPTH-(uint32_t)nl;
    if(n>FVM_BLK)n=FVM_BLK;
    for(pc=0;pc<p->n;pc++){
        const fvm_ins_t*in=&p->ins[pc];uint32_t op=in->op,b=in->k,md=in->md;const uint32_t*R=0;uint32_t*L;
        if(op==FO_SAVE){sp--;uint32_t*d=sc->s[base+b];const uint32_t*q=sc->s[sp];for(i=0;i<n;i++)d[i]=q[i];continue;}
        if(md==FM_ARR){R=e->arr[b];if(!R)b=0;}
        else if(md==FM_UNI)b=e->u[b];
        else if(md==FM_LOCAL)R=sc->s[base+b];
        if(op==FO_PUSH){L=sc->s[sp++];if(R)for(i=0;i<n;i++)L[i]=R[i];else for(i=0;i<n;i++)L[i]=b;continue;}
        if(FO_ISBIN(op)&&md==FM_STK)R=sc->s[--sp];
        L=sc->s[sp-1];
        if(FO_ISBIN(op)||FO_ISUN(op)){                 /* (cpupass: every operator its own loop, fvm_blk_op, the
                                                         * machine's; no copy of a constant: the stack's bytes counted) */
            if(op==FO_EU&&e->fx&&e->fx->dens){for(i=0;i<n;i++)L[i]=fu_eu(e->fx,L[i],R?R[i]:b);continue;}   /* (funcplay) */
            fvm_blk_op(op,L,R,b,n);
            continue;}
        switch(op){
        case FO_MUSIC:{const uint32_t*Z=0,*Y=0;if(in->k<2u){Z=sc->s[--sp];Y=sc->s[--sp];}L=sc->s[sp-1];
            for(i=0;i<n;i++){uint32_t x=L[i],y=Y?Y[i]:0u;   /* (funcplay: FUNC's groove on its calls, fu_music) */
                L[i]=e->fx&&fu_music(in->k,&x,&y,e,i)?0u:fvm_music(in->k,x,y,Z?Z[i]:0u,e,i);}break;}
        case FO_SEL:{const uint32_t*Y=sc->s[--sp],*X=sc->s[--sp];L=sc->s[sp-1];for(i=0;i<n;i++)L[i]=L[i]?X[i]:Y[i];break;}
        case FO_TAB:{const uint8_t*tb=p->pool+(in->k>>8);uint32_t len=in->k&255u;for(i=0;i<n;i++)L[i]=tb[L[i]%len];break;}
        default:sp=fvm_func_sop(p,e,sc,sp<<16|pc<<8|n);break;   /* (v1.1b12: ph lp hp, the library's) */
        }
    }
    {const uint32_t*r=sp?sc->s[0]:0;for(i=0;i<n;i++)out[i]=r?r[i]:0u;}
    return 1;
}
