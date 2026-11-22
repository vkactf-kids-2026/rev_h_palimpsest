#include "common_io.h"

typedef struct { unsigned op,d,s,r; uint32_t k; } Instruction;
enum { MOV,ADD,XOR,ROL,MULI,ADDI,XORI,SWAP,NOT,BSWAP,LOADI,SUB,ROR,MULR,NOP,HALT };

static uint32_t fnv(const unsigned char *p,size_t n) {
    uint32_t h=UINT32_C(0x811c9dc5);
    for (size_t i=0;i<n;i++) h=(h^p[i])*UINT32_C(0x01000193);
    return h;
}
static uint32_t bswap(uint32_t x) {
    return (x<<24)|((x&0xff00)<<8)|((x>>8)&0xff00)|(x>>24);
}

static int unpack(const unsigned char *p,size_t size,Instruction **out,unsigned *total,uint32_t target[8]) {
    if (size<120 || memcmp(p,"PLM3",4) || p[4]!=1 || p[5]!=16 || p[6]!=16 || !p[7]) return 0;
    unsigned pages=p[7],count=le32(p+8),physical=le32(p+12);
    if (!count || count>pages*16 || count<=(pages-1)*16 || physical>=pages || size!=88+pages*144+32) return 0;
    for (unsigned b=0;b<4;b++) {
        unsigned mask=0;
        for (unsigned j=0;j<16;j++) { unsigned v=p[24+b*16+j]; if (v>15) return 0; mask|=1u<<v; }
        if (mask!=65535) return 0;
    }
    Instruction *code=(Instruction*)calloc(count,sizeof(Instruction));
    if (!code) return 0;
    unsigned char seen[256]={0}; unsigned ordinal=0;
    uint32_t ink=le32(p+16);
    for (unsigned page=0;page<pages;page++) {
        if (physical>=pages || seen[physical]) { free(code); return 0; }
        seen[physical]=1;
        const unsigned char *record=p+88+144*physical;
        uint32_t next=le32(record),used=le32(record+4),nonce=le32(record+8),digest=le32(record+12);
        if (!used || used>16 || (page+1<pages && used!=16) || ordinal+used>count) { free(code); return 0; }
        uint32_t key=ink^nonce^(physical*UINT32_C(0x9e3779b9));
        unsigned char raw[128];
        for (unsigned j=0;j<128;j++) {
            key=xs32(key); raw[j]=record[16+j]^(unsigned char)key;
            key+=raw[j]+17*j;
        }
        if (fnv(raw,128)!=digest) { free(code); return 0; }
        for (unsigned j=0;j<used;j++,ordinal++) {
            const unsigned char *v=raw+j*8;
            unsigned bank=(ordinal/16+(ink&3))&3;
            if (v[0]>15) { free(code); return 0; }
            Instruction ins={p[24+bank*16+v[0]],v[1]^((ink>>8)&15),v[2]^((ink>>12)&15),v[3]^((ink>>16)&31),le32(v+4)^rol32(ink,ordinal&31)};
            if (ins.d>15 || ins.s>15 || ins.r>31) { free(code); return 0; }
            code[ordinal]=ins;
        }
        ink=rol32(ink^digest^nonce,7)+UINT32_C(0x6d2b79f5);
        physical=next;
    }
    if (physical!=UINT32_MAX || ordinal!=count || code[count-1].op!=HALT) { free(code); return 0; }
    uint32_t key=ink^le32(p+20);
    unsigned char bytes[32];
    for (unsigned i=0;i<32;i++) { key=xs32(key); bytes[i]=p[88+pages*144+i]^(unsigned char)key; }
    for (unsigned i=0;i<8;i++) target[i]=le32(bytes+4*i);
    *out=code; *total=count; return 1;
}

static int run(const Instruction *code,unsigned count,uint32_t *v) {
    for (unsigned ip=0;ip<count;ip++) {
        Instruction i=code[ip];
        switch (i.op) {
            case MOV: v[i.d]=v[i.s]; break;
            case ADD: v[i.d]+=v[i.s]; break;
            case XOR: v[i.d]^=v[i.s]; break;
            case ROL: v[i.d]=rol32(v[i.d],i.r); break;
            case MULI: v[i.d]*=i.k; break;
            case ADDI: v[i.d]+=i.k; break;
            case XORI: v[i.d]^=i.k; break;
            case SWAP: { uint32_t tmp=v[i.d]; v[i.d]=v[i.s]; v[i.s]=tmp; } break;
            case NOT: v[i.d]=~v[i.d]; break;
            case BSWAP: v[i.d]=bswap(v[i.d]); break;
            case LOADI: v[i.d]=i.k; break;
            case SUB: v[i.d]-=v[i.s]; break;
            case ROR: v[i.d]=rol32(v[i.d],32-i.r); break;
            case MULR: v[i.d]*=v[i.s]; break;
            case NOP: break;
            case HALT: return ip+1==count;
            default: return 0;
        }
    }
    return 0;
}

int main(int argc,char **argv) {
    if (help(argc,argv,"PALIMPSEST / second-hand exercise book","classroom.palm")) return 0;
    size_t size=0; unsigned count=0; Instruction *code=NULL; uint32_t target[8];
    unsigned char *p=asset(argv[0],argc>2?argv[2]:NULL,"classroom.palm",&size);
    if (!p || !unpack(p,size,&code,&count,target)) { free(p); puts("The pages cannot be read."); return 2; }
    free(p);
    puts("Every erasure leaves a layer. Enter the original inscription.");
    char line[256]; const char *flag=input_flag(argc,argv,line,sizeof(line));
    if (strlen(flag)!=32 || memcmp(flag,"vka{",4) || flag[31]!='}') {
        free(code); puts("This is a later layer."); return 1;
    }
    uint32_t regs[16]={0};
    for (unsigned i=0;i<8;i++) regs[i]=le32((const unsigned char*)flag+4*i);
    int halted=run(code,count,regs); free(code);
    uint32_t diff=0;
    for (unsigned i=0;i<8;i++) diff|=regs[i]^target[i];
    int ok=halted && !diff;
    puts(ok?"Original layer recovered. Hand this flag to the organizers.":"This is a later layer.");
    return ok?0:1;
}
