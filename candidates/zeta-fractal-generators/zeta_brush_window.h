/* Optional packed-brush producer for the existing verified-step UI.
 * Include after Zwin and its status helpers. The UI owns display banks;
 * pinned HIP staging is retired before copying to a reserved UI bank.
 * Every step retains full source/index/frame diagnostic comparisons.
 */
#ifndef ZETA_BRUSH_WINDOW_H
#define ZETA_BRUSH_WINDOW_H
#include "checkpoint_files.h"

static int zwin_brush_frame(Zbh *h,unsigned slot,const ZptMap *map,
        const uint16_t *src,uint16_t *expected,Setting next) {
    Gpu *g=h->gpu;
    if(!zbh_source(h,slot,src) ||
       !zbh_submit(h,slot,map,1,g->staging)) return 0;
    const uint32_t *ind=(const uint32_t *)g->staging;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        ZptPoint p=zpt_point(i),q=zpt_inverse(map,p);
        if(ind[i]!=zpt_index(q) || !zpt_equal(zpt_forward(map,q),p)) {
            fprintf(stderr,"BRUSH_PREVIEW_INDEX_MISMATCH index=%zu\n",i);return 0;
        }
    }
    zpt_gather(map,src,expected);
    return zbh_submit(h,slot,map,0,g->staging) &&
        compare_frame((const uint16_t *)g->staging,expected,next);
}
static DWORD WINAPI zwin_brush_producer(LPVOID arg) {
    Zwin *w=(Zwin *)arg;
    Zbh *h=w->brush;
    Gpu gpu={0};
    uint16_t *a=malloc(frame_bytes),*b=malloc(frame_bytes),*expected=malloc(frame_bytes);
    void *second=NULL,*records=NULL;
    Zjh *history=calloc(1,sizeof(*history));
    unsigned char *encoded=NULL,*readback=NULL;
    uint64_t saved=0;
    LARGE_INTEGER hz;
    DWORD rc=1;
    if(!h || !a || !b || !expected || !history || !QueryPerformanceFrequency(&hz) || hz.QuadPart<=0)
        goto done;
    if(zwin_stopped(w)) {rc=0;goto done;}
    if(w->save_dir || w->restore_mode) {
        encoded=malloc(ZCK_MAX);readback=malloc(ZCK_MAX);
        if(!encoded || !readback) goto done;
    }
    if(w->restore_mode) {
        size_t bytes=0,again=0;
        ZckMeta meta;
        printf("BRUSH_PREVIEW_RESTORE\t%s\n",w->path);
        if(!zcf_load(w->path,encoded,ZCK_MAX,&bytes) ||
           !zck_validate(encoded,bytes,&meta)) goto done;
        /* This preview's fixed blue brush/red protection policy is not
         * changed by loading a generic checkpoint with another mask. */
        if(meta.protect!=UINT16_C(0xf800)) {
            fputs("BRUSH_PREVIEW_RESTORE_PROTECTION_MISMATCH\n",stderr);goto done;
        }
        if(!zck_decode(encoded,bytes,&h->brush,history,a,b) ||
           !zck_encode(&h->brush,history,readback,ZCK_MAX,&again) ||
           again!=bytes || memcmp(encoded,readback,bytes)!=0) goto done;
        puts("BRUSH_CHECKPOINT_DECODE_ROUNDTRIP_PASS");
    } else {
        printf("BRUSH_PREVIEW_BASELINE\t%s\n",w->path);
        if(!read_reference_bmp(w->path,a) ||
           !zbr_init(&h->brush,a,b,UINT16_C(0xf800),0,256)) goto done;
    }
    if(!open_gpu(&gpu) ||
       !checked(hipMalloc(&second,frame_bytes),"brush preview spare")) goto done;
    h->gpu=&gpu;h->dev[0]=gpu.dsource;h->dev[1]=second;h->packed=1;
    if(!checked(hipModuleGetFunction(&h->patch_kernel,gpu.module,
                                    "zpt_pair_patch"),"brush preview patch") ||
       !checked(hipModuleGetFunction(&h->probe_kernel,gpu.module,
                                    "zpt_pair_probe"),"brush preview probe") ||
       !checked(hipHostMalloc(&records,ZBR_REPAIR_MAX*sizeof(uint64_t),0),
                "brush preview pinned records")) goto done;
    h->records=(uint64_t *)records;
    if(!checked(hipMalloc(&h->drecords,ZBR_REPAIR_MAX*sizeof(uint64_t)),
                "brush preview device records")) goto done;
    for(unsigned i=0;i<2;++i)
        if(!checked(hipMemcpy(h->dev[i],a,frame_bytes,HOST_TO_DEVICE),
                    "brush preview initial replica") || !zbh_source(h,i,a)) goto done;
    Setting initial={h->brush.tx.active.tick,h->brush.tx.active.bend};
    if(!zwin_brush_frame(h,0,&h->brush.tx.active.map,a,expected,initial))
        goto done;
    memcpy(w->display[0],gpu.staging,frame_bytes);
    if(memcmp(w->display[0],expected,frame_bytes)!=0 ||
       !zpub_init(&h->pub,w->display[0],w->display[1],w->display[2],
                  initial.tick,initial.bend)) goto done;
    zwin_ready(w,&h->brush.tx,(int)history->cursor,(int)(history->length-history->cursor),0);
    puts(w->restore_mode?"BRUSH_CHECKPOINT_GPU_RESTORE_VERIFIED":
                         "BRUSH_PREVIEW_INITIAL_FRAME_VERIFIED");
    fflush(stdout);
    HANDLE events[]={w->stop,w->request};
    for(;;) {
        DWORD wait=WaitForMultipleObjects(2,events,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0) {rc=0;break;}
        if(wait!=WAIT_OBJECT_0+1) goto done;
        ZwinCommand cmd;
        AcquireSRWLockExclusive(&w->gate);
        int busy=w->status.state==ZWIN_BUSY;
        cmd=w->command;
        ReleaseSRWLockExclusive(&w->gate);
        ZbrState *s=&h->brush;
        if(!busy || cmd.base!=s->tx.revision) goto done;
        if(zwin_stopped(w)) {rc=0;break;}
        if(cmd.kind==ZWIN_SAVE) {
            char final[4096];size_t bytes=0;
            if(!w->save_dir || !encoded || !readback || saved==UINT64_MAX ||
               cmd.tick!=s->tx.active.tick || cmd.bend!=s->tx.active.bend) goto done;
            int len=snprintf(final,sizeof(final),"%s\\checkpoint-r%llu-s%llu.zck",
                w->save_dir,(unsigned long long)s->tx.revision,(unsigned long long)(saved+1u));
            if(len<0 || (size_t)len>=sizeof(final) ||
               !zbh_source(h,h->active,s->tx.active.canonical) ||
               !zck_encode(s,history,encoded,ZCK_MAX,&bytes) ||
               !zcf_publish_new(final,encoded,bytes,readback,ZCK_MAX)) goto done;
            ++saved;
            printf("BRUSH_CHECKPOINT_SAVED\t%s\tbytes=%zu\trevision=%llu\tundo=%u\tredo=%u\n",
                final,bytes,(unsigned long long)s->tx.revision,history->cursor,
                history->length-history->cursor);
            fflush(stdout);
            zwin_saved(w,saved);
            continue;
        }
        const ZtxEdit *raw=NULL;size_t n=0;
        ZtxSpace space=ZTX_CANONICAL;
        ZjhKind kind=ZJH_VIEW;
        if(cmd.kind==ZWIN_EDIT) {
            if(!cmd.count || cmd.count>ZBR_MAX) goto done;
            raw=cmd.edits;n=cmd.count;space=ZTX_DISPLAY;kind=ZJH_NEW;
        } else if(cmd.kind==ZWIN_UNDO || cmd.kind==ZWIN_REDO) {
            kind=cmd.kind==ZWIN_UNDO?ZJH_UNDO:ZJH_REDO;
            const ZbrList *entry=kind==ZJH_UNDO?zjh_undo(history):zjh_redo(history);
            if(!entry) goto done;
            raw=entry->item;n=entry->n;
        } else if(cmd.kind!=ZWIN_VIEW) goto done;
        LARGE_INTEGER start,end;
        if(!now(&start)) goto done;
        uint64_t t=n?zbr_stage(s,cmd.base,cmd.tick,cmd.bend,space,raw,n):
                     ztx_stage_view(&s->tx,cmd.base,cmd.tick,cmd.bend);
        if(!t || !zjh_prepare(history,s,t,kind)) goto done;
        size_t net_words=s->edit.n;
        unsigned slot=s->edit.n?1u-h->active:h->active;
        ZbhStats st={0};
        const uint16_t *src=ztx_pending_source(&s->tx,t);
        Setting next={cmd.tick,cmd.bend};
        if(!src || !zbh_repair(h,t,0,&st) ||
           !zwin_brush_frame(h,slot,&s->tx.staged.map,src,expected,next)) goto done;
        if(zwin_stopped(w)) {
            if(!zbr_finish_prepared(s,t,0) || !zjh_resolve(history,&s->tx,t,0)) goto done;
            rc=0;break;
        }
        ZpubWrite pubwrite;
        if(!zpub_reserve(&h->pub,&s->tx,t,&pubwrite)) goto done;
        memcpy(pubwrite.pixels,gpu.staging,frame_bytes);
        if(!compare_frame(pubwrite.pixels,expected,next) ||
           !zbh_resolve(h,&pubwrite,1) || !zjh_resolve(history,&s->tx,t,1) || !now(&end) ||
           end.QuadPart<start.QuadPart) goto done;
        double ms=1000.0*(double)(end.QuadPart-start.QuadPart)/(double)hz.QuadPart;
        zwin_ready(w,&s->tx,(int)history->cursor,(int)(history->length-history->cursor),ms);
        printf("BRUSH_PREVIEW_REVISION\t%llu\ttick=%u\tbend=%d\tkind=%d\t"
               "net_edit_words=%zu\trepair_words=%zu\tpacked_records=%zu\t"
               "repair_upload_bytes=%zu\tundo=%u\tredo=%u\tverified_ms=%.6f\tverified_path_over_2.50=%u\n",
            (unsigned long long)s->tx.revision,s->tx.active.tick,s->tx.active.bend,
            cmd.kind,net_words,st.required,st.records,st.payload_bytes,history->cursor,
            history->length-history->cursor,ms,(unsigned)(ms>2.50));
        fflush(stdout);
    }
done:
    /* The UI banks are distinct from device-written pinned staging.
     * Keep the mailbox alive until the UI has closed. No device retry.
     */
    if(gpu.stream && !checked(hipStreamSynchronize(gpu.stream),"brush preview retirement")) {
        fputs("BRUSH_PREVIEW_UNRETIRED_DEVICE_RESOURCES\n",stderr);
        zwin_set_state(w,ZWIN_FAILED);return 1;
    }
    if(h && h->drecords && !checked(hipFree(h->drecords),"brush preview device records release")) rc=1;
    if(records && !checked(hipHostFree(records),"brush preview pinned records release")) rc=1;
    if(second && !checked(hipFree(second),"brush preview spare release")) rc=1;
    close_gpu(&gpu);free(readback);free(encoded);free(history);free(expected);free(b);free(a);
    if(rc) {fputs("BRUSH_PREVIEW_PRODUCER_FAILED\n",stderr);zwin_set_state(w,ZWIN_FAILED);}
    else zwin_set_state(w,ZWIN_STOPPED);
    return rc;
}
#endif
