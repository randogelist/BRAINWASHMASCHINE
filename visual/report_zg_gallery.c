/* Create a private, local comparison page from the gallery's B-Tier
   records. Existing images are referenced in place. No renderer needed. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zg_gallery.h"
#include "model_catalogue.h"

typedef struct {
    unsigned seq,number,id,inputs,marks,depth;
    int closed;
    double span;
    char filename[180];
} Visit;
static Visit *entries;
static size_t used;

static int order(const void *p,const void *q){
    const Visit *a=p,*b=q;
    return (a->seq>b->seq)-(a->seq<b->seq);
}

static int read_visit(const char *session,unsigned id,const char *name) {
    char path[512],buf[1024],batch[160]={0};
    const char *tag=qft_model_info(id)->operator_tag;
    if(strlen(name)>=sizeof entries[0].filename || strspn(name,"session-0123456789.btirxt")!=strlen(name))return 0;
    snprintf(path,sizeof path,"reviews/%s/%s",tag,name);
    FILE *f=fopen(path,"r");
    if(!f)return 0;
    Visit item={.id=id,.span=-1.,.seq=1};
    strcpy(item.filename,name);
    if(name[strlen(session)]=='-')item.seq=(unsigned)strtoul(name+strlen(session)+1,NULL,10);
    unsigned size=0;
    while(fgets(buf,sizeof buf,f)){
        if(buf[0]=='[' && !strncmp(buf,"[initial]",9))break;
        if(!strncmp(buf,"status=closed",13))item.closed=1;
        (void)sscanf(buf,"batch_id=%159s",batch);
        (void)sscanf(buf,"batch_size=%u",&size);
        (void)sscanf(buf,"batch_index=%u",&item.number);
        (void)sscanf(buf,"slider_span_ms=%lf",&item.span);
        (void)sscanf(buf,"slider_input_count=%u",&item.inputs);
    }
    while(fgets(buf,sizeof buf,f)){
        if(!item.depth)(void)sscanf(buf,"depth=%u",&item.depth);
        if(!strncmp(buf,"mark=mark-",10))item.marks++;
    }
    fclose(f);
    if(strcmp(batch,session))return 1;
    if(size!=ZG_GALLERY_COUNT || !item.number || item.number>size ||
       zg_gallery_id(item.number-1)!=id)return 0;
    Visit *new_entries=realloc(entries,(used+1)*sizeof *entries);
    if(!new_entries)return 0;
    entries=new_entries;entries[used++]=item;
    return 1;
}
static const char *gallery_subdir(const Visit *v){
    return v->depth==16?"depth-16/":"";
}
static void model_name(FILE *out,unsigned id){
    const wchar_t *s=qft_candidate_info(id)->name;
    while(*s){
        if(*s>126 || *s=='&'|| *s=='<')fprintf(out,"&#%u;",(unsigned)*s);
        else fputc(*s,out);
        ++s;
    }
}
static int compare_marks(FILE *out,const Visit *entry){
    char path[512],buf[1024],mark[112];
    const char *tag=qft_model_info(entry->id)->operator_tag;
    snprintf(path,sizeof path,"reviews/%s/%s",tag,entry->filename);
    FILE *f=fopen(path,"r");
    if(!f)return 0;
    unsigned n=0;
    while(fgets(buf,sizeof buf,f)){
        if(sscanf(buf,"mark=%111s",mark)!=1)continue;
        if(strncmp(mark,"mark-",5)||strspn(mark+5,"0123456789-ABCDEFabcdefTZ")!=strlen(mark+5))continue;
        snprintf(path,sizeof path,"snapshots/%s/%s",tag,mark);
        char file[640];
        snprintf(file,sizeof file,"%s/preview.png",path);
        if(GetFileAttributesA(file)==INVALID_FILE_ATTRIBUTES)continue;
        snprintf(file,sizeof file,"%s/snapshot.json",path);
        if(GetFileAttributesA(file)==INVALID_FILE_ATTRIBUTES)continue;
        n++;
        fprintf(out,"<article><h2>%03u &nbsp; ",entry->number);
        model_name(out,entry->id);
        fprintf(out,"</h2><p>Visit %u &middot; Mark %u &middot; <a href=\"../%s/snapshot.json\">Exact settings</a>"
            "</p><div class=\"pair\"><figure><a href=\"../gallery/%s%03u.png\"><img src=\"../gallery/%s%03u.png\" alt=\"Starting geometry\"></a>"
            "<figcaption>Starting preset</figcaption></figure><figure><a href=\"../%s/preview.png\">"
            "<img loading=\"lazy\" src=\"../%s/preview.png\" alt=\"Saved image\"></a>"
            "<figcaption>Saved image</figcaption></figure></div></article>\n",
            entry->seq,n,path,gallery_subdir(entry),entry->number,gallery_subdir(entry),entry->number,path,path);
    }
    fclose(f);
    return n==entry->marks;
}
int main(int argc,char **argv){
    if(argc!=2 || strncmp(argv[1],"session-",8) || strlen(argv[1])>=80 ||
       strspn(argv[1]+8,"0123456789-")!=strlen(argv[1]+8))return 1;
    const char *session=argv[1];
    char path[512];
    for(unsigned id=QFT_BASE_ZG_TREE;id<=QFT_BASE_ZG_RESONANCE;++id) {
        snprintf(path,sizeof path,"reviews/%s/%s*.b-tier.txt",qft_model_info(id)->operator_tag,session);
        WIN32_FIND_DATAA row;
        HANDLE h=FindFirstFileA(path,&row);
        if(h==INVALID_HANDLE_VALUE) continue;
        do {
            if(!read_visit(session,id,row.cFileName))return 2;
        }while(FindNextFileA(h,&row));
        FindClose(h);
    }
    if(!used)return 3;
    qsort(entries,used,sizeof *entries,order);
    unsigned count=0,distinct=0,seen[ZG_GALLERY_COUNT]={0},open=0;
    for(size_t j=0;j<used;j++){
        Visit *v=&entries[j];
        if(!seen[v->number-1]++)distinct++;
        count+=v->marks;
        open+=!v->closed;
    }
    snprintf(path,sizeof path,"reviews/%s-gallery.html",session);
    FILE *out=fopen(path,"wb");
    if(!out)return 4;
    fprintf(out,"<!DOCTYPE html><html lang=\"en\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
            "<title>Zeta review &middot; Local marks</title><style>"
            "body{background:#0e1015;color:#f4f3ef;font:17px/1.45 'Segoe UI',sans-serif;max-width:1220px;margin:4vw auto;padding:0 4vw}"
            "h1{font-size:clamp(2rem,4vw,3.8rem);letter-spacing:-.04em;margin:0}h2{font-weight:550;margin:0}"
            "a{color:#b8c5ff}figure{margin:0}img{width:100%%;height:auto;display:block;border-radius:8px}article,section{margin:2em 0;border-top:1px solid #333847;padding-top:1.55em}"
            "figcaption,p{margin:.4em 0 1.3em;color:#b8bfcd}.pair{display:grid;grid-template-columns:1fr 1fr;gap:1em}"
            "table{width:100%%;border-collapse:collapse;font-variant-numeric:tabular-nums}th,td{text-align:left;padding:.6em;border-bottom:1px solid #343946}"
            ".scroll{overflow:auto}@media(max-width:640px){.pair{grid-template-columns:1fr}td,th{font-size:.875rem}}</style>"
            "<body><h1>Zeta review</h1><p>%u candidates visited &middot; %u saved marks &middot; Local session</p>"
            "<a href=\"../gallery/%sindex.html\">All 100 candidates</a> &nbsp; <a href=\"#visits\">Visit log</a>\n",distinct,count,used?gallery_subdir(entries):"");
    for(size_t j=0;j<used;j++)
        if(entries[j].marks && !compare_marks(out,&entries[j])){fclose(out);return 5;}
    fprintf(out,"<section id=\"visits\"><h2>Visit log</h2><p>Intervals run from the first slider input to the last. "
        "A dash means no input was recorded. Times exclude browsing before the first input and after the last.</p>"
        "<div class=\"scroll\"><table><thead><tr><th>Visit</th><th>Preset</th><th>Construction</th><th>Interval</th><th>Marks</th><th>Record</th></tr></thead><tbody>");
    for(size_t j=0;j<used;j++){
        const Visit *v=&entries[j];
        const char *tag=qft_model_info(v->id)->operator_tag;
        fprintf(out,"<tr><td>%u</td><td><a href=\"../gallery/%sindex.html#candidate-%03u\">%03u</a></td><td>",v->seq,gallery_subdir(v),v->number,v->number);
        model_name(out,v->id);
        fputs("</td><td>",out);
        if(v->span>=0.)fprintf(out,"%.2f s",v->span*.001);
        else fputs("&mdash;",out);
        fprintf(out,"</td><td>%u</td><td><a href=\"%s/%s\">B-Tier</a></td></tr>\n",v->marks,tag,v->filename);
        printf("%03u %-16s inputs=%u interval_ms=%.4f marks=%u\n",v->number,tag,v->inputs,v->span,v->marks);
    }
    fputs("</tbody></table></div></section></body></html>\n",out);
    int ok=!ferror(out) && fclose(out)==0;
    printf("%u distinct, %zu visits, %u marks, %u open\n",distinct,used,count,open);
    free(entries);
    return ok?0:6;
}
