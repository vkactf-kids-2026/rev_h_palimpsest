#ifndef SCHOOL_IO_H
#define SCHOOL_IO_H
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static uint32_t xs32(uint32_t x) { x ^= x<<13; x ^= x>>17; return x ^ (x<<5); }
static uint32_t rol32(uint32_t x, unsigned r) { r &= 31; return r ? (x<<r)|(x>>(32-r)) : x; }
static unsigned char rol8(unsigned char x, unsigned r) { r &= 7; return r ? (unsigned char)((x<<r)|(x>>(8-r))) : x; }
static unsigned char *asset(const char *exe, const char *explicit_path, const char *name, size_t *size) {
    char path[4096];
    if (explicit_path) {
        if (strlen(explicit_path)>=sizeof(path)) return NULL;
        strcpy(path,explicit_path);
    } else {
        const char *a=strrchr(exe,'/'), *b=strrchr(exe,'\\');
        const char *end=a;
        if (b && (!end || b>end)) end=b;
        size_t n=end ? (size_t)(end-exe+1) : 0;
        if (n+strlen(name)+1>=sizeof(path)) return NULL;
        memcpy(path,exe,n); strcpy(path+n,name);
    }
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) { fclose(f); return NULL; }
    long n=ftell(f);
    if (n<0 || n>1048576 || fseek(f,0,SEEK_SET)) { fclose(f); return NULL; }
    unsigned char *p=(unsigned char*)malloc((size_t)n+1);
    if (!p) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}
static const char *input_flag(int argc, char **argv, char *line, size_t size) {
    if (argc>1) return argv[1];
    fputs("Flag: ",stdout); fflush(stdout);
    if (!fgets(line,(int)size,stdin)) return "";
    line[strcspn(line,"\r\n")]=0;
    return line;
}
static int help(int argc, char **argv, const char *title, const char *file) {
    if (argc>1 && (!strcmp(argv[1],"--help") || !strcmp(argv[1],"-h"))) {
        printf("%s\nUsage: %s [flag [asset_file]]\nKeep %s next to the executable.\n",title,argv[0],file);
        return 1;
    }
    return 0;
}
#endif
