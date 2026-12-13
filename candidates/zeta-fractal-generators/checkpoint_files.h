/* zeta-checkpoint-files-v1: guarded Windows create-new publication.
 * Single owner, ordinary trusted local directory. No replace, delete,
 * network upload, hash, or claim of unconditional crash durability.
 */
#ifndef ZETA_CHECKPOINT_FILES_H
#define ZETA_CHECKPOINT_FILES_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "zeta_checkpoint.h"

static inline int zcf_error(const char *op,const char *path,DWORD code) {
    fprintf(stderr,"CHECKPOINT_FILE_ERROR op=%s path=%s win32=%lu\n",
            op,path,(unsigned long)code);
    return 0;
}
/* Read an ordinary bounded disk file through an already opened handle.
 * Caller owns scratch; output length is assigned only on success. */
static inline int zcf_read_handle(HANDLE f,const char *path,unsigned char *out,
        size_t cap,size_t *written) {
    LARGE_INTEGER size,zero;
    zero.QuadPart=0;
    if(GetFileType(f)!=FILE_TYPE_DISK) return zcf_error("file type",path,ERROR_INVALID_DATA);
    if(!GetFileSizeEx(f,&size)) return zcf_error("size",path,GetLastError());
    if(size.QuadPart<ZCK_HEADER+2u*ZPT_COUNT ||
       size.QuadPart>ZCK_MAX || (uint64_t)size.QuadPart>cap)
        return zcf_error("bounded length",path,ERROR_INVALID_DATA);
    if(!SetFilePointerEx(f,zero,NULL,FILE_BEGIN))
        return zcf_error("seek",path,GetLastError());
    DWORD n=(DWORD)size.QuadPart,got=0;
    if(!ReadFile(f,out,n,&got,NULL)) return zcf_error("read",path,GetLastError());
    if(got!=n) return zcf_error("short read",path,ERROR_HANDLE_EOF);
    unsigned char tail;
    if(!ReadFile(f,&tail,1,&got,NULL)) return zcf_error("EOF read",path,GetLastError());
    if(got) return zcf_error("trailing bytes",path,ERROR_INVALID_DATA);
    ZckMeta meta;
    if(!zck_validate(out,n,&meta)) return zcf_error("format",path,ERROR_INVALID_DATA);
    *written=n;
    return 1;
}
static inline int zcf_load(const char *path,unsigned char *out,size_t cap,size_t *written) {
    if(!path || !path[0] || !out || !written || cap>ZCK_MAX) return 0;
    HANDLE f=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                        FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return zcf_error("open read-only",path,GetLastError());
    size_t n=0;
    int ok=zcf_read_handle(f,path,out,cap,&n);
    if(!CloseHandle(f)) ok=zcf_error("close reader",path,GetLastError());
    if(ok) *written=n;
    return ok;
}
/* final and final.partial must be absent. A failed operation retains any
 * created candidate for diagnosis; never removes a pre-existing path.
 * expected/readback must be stable, distinct nonoverlapping buffers.
 */
static inline int zcf_publish_new(const char *final,const unsigned char *expected,
        size_t bytes,unsigned char *readback,size_t cap) {
    ZckMeta meta;
    if(!final || !final[0] || !expected || !readback || expected==readback ||
       cap>ZCK_MAX || bytes>cap || !zck_validate(expected,bytes,&meta)) return 0;
    char partial[4096];
    int len=snprintf(partial,sizeof(partial),"%s.partial",final);
    if(len<0 || (size_t)len>=sizeof(partial))
        return zcf_error("partial path",final,ERROR_FILENAME_EXCED_RANGE);
    if(GetFileAttributesA(final)!=INVALID_FILE_ATTRIBUTES)
        return zcf_error("destination already exists",final,ERROR_FILE_EXISTS);
    DWORD code=GetLastError();
    if(code!=ERROR_FILE_NOT_FOUND) return zcf_error("destination check",final,code);
    HANDLE f=CreateFileA(partial,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_NEW,
                        FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return zcf_error("exclusive temporary create",partial,GetLastError());
    DWORD n=0;size_t got=0;
    int ok=1;
    if(!WriteFile(f,expected,(DWORD)bytes,&n,NULL))
        ok=zcf_error("write",partial,GetLastError());
    else if(n!=bytes) ok=zcf_error("short write",partial,ERROR_WRITE_FAULT);
    if(ok && !FlushFileBuffers(f)) ok=zcf_error("flush",partial,GetLastError());
    if(ok) ok=zcf_read_handle(f,partial,readback,cap,&got);
    if(ok && (got!=bytes || memcmp(expected,readback,bytes)))
        ok=zcf_error("temporary readback mismatch",partial,ERROR_INVALID_DATA);
    if(!CloseHandle(f)) ok=zcf_error("close writer",partial,GetLastError());
    if(!ok) return 0;
    /* Same-directory rename, without REPLACE_EXISTING or COPY_ALLOWED.
     * Even a race creating final cannot authorize replacing that file. */
    if(!MoveFileExA(partial,final,MOVEFILE_WRITE_THROUGH))
        return zcf_error("publish without replace",final,GetLastError());
    if(!zcf_load(final,readback,cap,&got)) return 0;
    if(got!=bytes || memcmp(expected,readback,bytes))
        return zcf_error("published readback mismatch",final,ERROR_INVALID_DATA);
    return 1;
}
#endif
