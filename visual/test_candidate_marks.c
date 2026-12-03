#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include "candidate_marks.h"
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"FAIL: %s\n",label);exit(1);}
}

/* Hold the real writers until all identical marks have entered their queues. */
struct RenderGpu { int unused; };
static struct RenderGpu mock_gpu;
static HANDLE render_gate;
RenderGpu *render_gpu_open(void) {return &mock_gpu;}
void render_gpu_close(RenderGpu *gpu) {(void)gpu;}
int render_gpu_live(RenderGpu *gpu,unsigned w,unsigned h,const QftVisualSettings *s,uint32_t *rgb) {
    static const uint32_t colors[]={0x123456,0x88aa33,0x00eeff,0xd20071};
    if (gpu!=&mock_gpu || w!=2 || h!=2 || s->base_fractal!=QFT_BASE_MCMULLEN || s->view!=2 ||
        s->time_im_offset!=-.5 || WaitForSingleObject(render_gate,10000)!=WAIT_OBJECT_0) return 0;
    memcpy(rgb,colors,sizeof colors);
    return 1;
}

static void verify_png(IWICImagingFactory *factory) {
    static const BYTE expected[]={0x56,0x34,0x12,0x33,0xaa,0x88,0xff,0xee,0x00,0x71,0x00,0xd2};
    BYTE pixels[sizeof expected];
    IWICBitmapDecoder *decoder=NULL;
    IWICBitmapFrameDecode *frame=NULL;
    IWICFormatConverter *converter=NULL;
    UINT w=0,h=0;
    GUID format;
    check(SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(factory,L"preview.png",NULL,
                    GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)) &&
          SUCCEEDED(IWICBitmapDecoder_GetContainerFormat(decoder,&format)) && IsEqualGUID(&format,&GUID_ContainerFormatPng) &&
          SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder,0,&frame)) && SUCCEEDED(IWICBitmapFrameDecode_GetSize(frame,&w,&h)) &&
          w==2 && h==2 && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(factory,&converter)) &&
          SUCCEEDED(IWICFormatConverter_Initialize(converter,(IWICBitmapSource *)frame,&GUID_WICPixelFormat24bppBGR,
                    WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom)) &&
          SUCCEEDED(IWICFormatConverter_CopyPixels(converter,NULL,6,sizeof pixels,pixels)) &&
          !memcmp(pixels,expected,sizeof pixels),"PNG format, dimensions and four top-down RGB pixels");
    IWICFormatConverter_Release(converter);
    IWICBitmapFrameDecode_Release(frame);
    IWICBitmapDecoder_Release(decoder);
}

static void verify_record(const wchar_t *dir) {
    FILE *f=fopen("snapshot.json","rb");
    char json[8192],id[128];
    check(f!=NULL,"open snapshot.json");
    size_t n=fread(json,1,sizeof json-1,f);
    check(feof(f) && !ferror(f) && fclose(f)==0,"read complete JSON");
    json[n]='\0';
    check(snprintf(id,sizeof id,"\"id\": \"%ls\"",dir)>0 && strstr(json,id) &&
          strstr(json,"\"captured_utc\": \"2026-03-04T05:06:07.008Z\"") &&
          strstr(json,"\"candidate_id\": 5") && strstr(json,"\"score_delta\": 1") &&
          strstr(json,"\"source\": \"key\"") && strstr(json,"\"view\": 2") &&
          strstr(json,"\"time_im_offset\": -0.5") && strstr(json,"\"depth\": {\"value\": 2.875") &&
          strstr(json,"\"physical\": 3") && strstr(json,"\"mode\": \"linear\"") &&
          strstr(json,"\"angle\": {"),"record identity, view, sample time and slider metadata");
}

int main(void) {
    wchar_t temp[MAX_PATH],root[MAX_PATH],guid[40];
    GUID uid;
    DWORD len=GetTempPathW(MAX_PATH,temp);
    check(len>0 && len<MAX_PATH && SUCCEEDED(CoCreateGuid(&uid)) && StringFromGUID2(&uid,guid,40)==39,
          "unique temporary directory name");
    int total=swprintf(root,MAX_PATH,L"%lsqft-mark-test-%ls",temp,guid);
    check(total>0 && total<MAX_PATH && CreateDirectoryW(root,NULL) &&
          SetEnvironmentVariableW(L"QFT_SNAPSHOT_DIR",root) && SetCurrentDirectoryW(root),"isolate test registry");
    CandidateMarks *a=candidate_marks_open(NULL),*b=candidate_marks_open(NULL);
    check(a && b && candidate_marks_count(a)==0 && candidate_marks_count(b)==0,"empty on open");
    render_gate=CreateEventW(NULL,TRUE,FALSE,NULL);
    check(render_gate!=NULL,"render gate");
    CandidateMark m={.captured={.wYear=2026,.wMonth=3,.wDay=4,.wHour=5,.wMinute=6,.wSecond=7,.wMilliseconds=8},
        .width=2,.height=2,.settings={.depth=3,.view=2,.base_fractal=QFT_BASE_MCMULLEN,.time_im_offset=-.5},
        .controls={.source="key",.rails={[DEPTH]={.value=2.875,.physical=3,.mode=1}}}};
    check(candidate_marks_enqueue(a,&m) && candidate_marks_enqueue(b,&m) && candidate_marks_enqueue(a,&m),
          "two concurrent stores accept three identical marks");
    m.controls.rails[DEPTH].value=99;
    m.settings.view=1;
    check(candidate_marks_count(a)==0 && SetEvent(render_gate),"pending work excluded from count");
    candidate_marks_close(a);
    candidate_marks_close(b);
    CloseHandle(render_gate);

    CandidateMarks *reopened=candidate_marks_open(NULL);
    check(reopened && candidate_marks_count(reopened)==3,"close drained both queues, reopen counts duplicates");
    check(SetCurrentDirectoryW(L"mcmullen") && CreateDirectoryW(L"mark-incomplete",NULL),"incomplete mark fixture");
    FILE *partial=_wfopen(L"mark-incomplete\\snapshot.json",L"wb");
    check(partial && fclose(partial)==0 && candidate_marks_count(reopened)==3,"metadata alone does not count");
    candidate_marks_close(reopened);
    check(DeleteFileW(L"mark-incomplete\\snapshot.json") && RemoveDirectoryW(L"mark-incomplete"),"remove incomplete fixture");

    IWICImagingFactory *factory=NULL;
    check(SUCCEEDED(CoInitializeEx(NULL,COINIT_MULTITHREADED)) &&
          SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,
                    (void **)&factory)),"initialize Windows image decoder");
    WIN32_FIND_DATAW entry;
    HANDLE find=FindFirstFileW(L"mark-*",&entry);
    check(find!=INVALID_HANDLE_VALUE,"enumerate published marks");
    wchar_t names[3][MAX_PATH];
    int records=0;
    do {
        check((entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && !(entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) &&
              records<3,"published mark directory");
        wcscpy(names[records++],entry.cFileName);
    } while (FindNextFileW(find,&entry));
    check(GetLastError()==ERROR_NO_MORE_FILES && records==3,"three separate marks");
    FindClose(find);
    for (int i=0;i<records;++i) {
        check(SetCurrentDirectoryW(names[i]),"enter published directory");
        verify_png(factory);
        verify_record(names[i]);
        check(DeleteFileW(L"preview.png") && DeleteFileW(L"snapshot.json") && SetCurrentDirectoryW(L"..") &&
              RemoveDirectoryW(names[i]),"clean verified record");
    }
    IWICImagingFactory_Release(factory);
    CoUninitialize();
    check(SetCurrentDirectoryW(root) && RemoveDirectoryW(L"mcmullen") && SetCurrentDirectoryW(temp) &&
          RemoveDirectoryW(root),"clean isolated registry");
    puts("PASS candidate marks: duplicates, concurrent queues, PNG pixels, metadata and reopened count");
    return 0;
}
