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

typedef struct { const char *folder; int count; } Observed;
static void observed_mark(void *context,const char *mark_id) {
    Observed *o=context;
    char file[180];
    check(snprintf(file,sizeof file,"%s/%s/snapshot.json",o->folder,mark_id)>0 &&
          GetFileAttributesA(file)!=INVALID_FILE_ATTRIBUTES,"observer receives the published mark ID");
    ++o->count;
}

/* Hold the real writers until all identical marks have entered their queues. */
struct RenderGpu { int unused; };
static struct RenderGpu mock_gpu;
static HANDLE render_gate;
RenderGpu *render_gpu_open(void) {return &mock_gpu;}
void render_gpu_close(RenderGpu *gpu) {(void)gpu;}
int render_gpu_live(RenderGpu *gpu,unsigned w,unsigned h,const QftVisualSettings *s,uint32_t *rgb) {
    static const uint32_t colors[]={0x123456,0x88aa33,0x00eeff,0xd20071};
    if (gpu!=&mock_gpu || w!=2 || h!=2 || s->view!=2 || s->time_im_offset!=-.5 ||
        WaitForSingleObject(render_gate,10000)!=WAIT_OBJECT_0) return 0;
    memcpy(rgb,colors,sizeof colors);
    if (s->base_fractal==QFT_BASE_LINKED_TWIST && s->shear_reversal==.625) rgb[0]=0x1234ff;
    else if (s->base_fractal==QFT_BASE_PASCAL_CARRY) rgb[0]=0x123433;
    else if (s->base_fractal==QFT_BASE_FORCED_LOGISTIC) rgb[0]=0x123478;
    else if (s->base_fractal==QFT_BASE_TALBOT) rgb[0]=0x123445;
    else if (s->base_fractal==QFT_BASE_GGH_TORUS) rgb[0]=0x123414;
    else if (s->base_fractal==QFT_BASE_QQRH_WEDGE) rgb[0]=0x123415;
    else if (s->base_fractal==QFT_BASE_WITNESS_RELAY && s->seed==0) rgb[0]=0x123420;
    else if (s->base_fractal==QFT_BASE_SCHUR_DISK && s->seed==UINT64_C(0x8000000000000001)) rgb[0]=0x123421;
    else if (s->base_fractal!=QFT_BASE_MCMULLEN) return 0;
    return 1;
}

static void verify_png(IWICImagingFactory *factory,unsigned candidate_id) {
    BYTE expected[]={0x56,0x34,0x12,0x33,0xaa,0x88,0xff,0xee,0x00,0x71,0x00,0xd2};
    if (candidate_id==QFT_BASE_LINKED_TWIST) expected[0]=0xff;
    if (candidate_id==QFT_BASE_PASCAL_CARRY) expected[0]=0x33;
    if (candidate_id==QFT_BASE_FORCED_LOGISTIC) expected[0]=0x78;
    if (candidate_id==QFT_BASE_TALBOT) expected[0]=0x45;
    if (candidate_id==QFT_BASE_GGH_TORUS) expected[0]=0x14;
    if (candidate_id==QFT_BASE_QQRH_WEDGE) expected[0]=0x15;
    if (candidate_id==QFT_BASE_WITNESS_RELAY) expected[0]=0x20;
    if (candidate_id==QFT_BASE_SCHUR_DISK) expected[0]=0x21;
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

static void verify_record(const wchar_t *dir,unsigned candidate_id) {
    FILE *f=fopen("snapshot.json","rb");
    char json[8192],id[128];
    check(f!=NULL,"open snapshot.json");
    size_t n=fread(json,1,sizeof json-1,f);
    check(feof(f) && !ferror(f) && fclose(f)==0,"read complete JSON");
    json[n]='\0';
    check(snprintf(id,sizeof id,"\"id\": \"%ls\"",dir)>0 && strstr(json,id) &&
          strstr(json,"\"captured_utc\": \"2026-03-04T05:06:07.008Z\"") &&
          strstr(json,"\"score_delta\": 1") && strstr(json,"\"presentation_id\": \"session-test-") &&
          strstr(json,"\"source\": \"key\"") && strstr(json,"\"view\": 2") &&
          strstr(json,"\"time_im_offset\": -0.5") && strstr(json,"\"depth\": {\"value\": 2.875") &&
          strstr(json,"\"physical\": 3") && strstr(json,"\"mode\": \"linear\"") &&
          strstr(json,"\"angle\": {"),"record identity, view, sample time and slider metadata");
    if (candidate_id==QFT_BASE_WITNESS_RELAY)
        check(strstr(json,"\"seed\": \"0000000000000000\"")!=NULL,"zero is a replayable seed");
    else if (candidate_id==QFT_BASE_SCHUR_DISK)
        check(strstr(json,"\"seed\": \"8000000000000001\"")!=NULL,"high and low seed bits survive the queue and JSON");
    else if (candidate_id==QFT_BASE_MCMULLEN)
        check(strstr(json,"\"candidate\": \"mcmullen\", \"candidate_id\": 5, \"operator_revision\": \"mcmullen-pole-v1\"") &&
              strstr(json,"\"view_name\": \"mcmullen_orbit_trap\"") && !strstr(json,"shear_reversal"),
              "McMullen preserves its ten-rail format");
    else if (candidate_id==QFT_BASE_LINKED_TWIST)
        check(strstr(json,"\"candidate\": \"linked_twist\", \"candidate_id\": 10, \"operator_revision\": \"linked-twist-v2\"") &&
              strstr(json,"\"view_name\": \"twist_return\"") &&
              strstr(json,"\"shear_reversal\": {\"value\": 0.625, \"unit\": 0.75, \"physical\": 0.625"),
              "Linked Twist records the reversal setting and its operator revision");
    else if (candidate_id==QFT_BASE_PASCAL_CARRY)
        check(strstr(json,"\"candidate\": \"pascal_carry\", \"candidate_id\": 11, \"operator_revision\": \"pascal-carry-v1\"") &&
              strstr(json,"\"view_name\": \"carry_scales\"") && !strstr(json,"shear_reversal"),
              "Pascal Carry records its view and ten controls");
    else if (candidate_id==QFT_BASE_FORCED_LOGISTIC)
        check(strstr(json,"\"candidate\": \"forced_logistic\", \"candidate_id\": 12, \"operator_revision\": \"forced-logistic-v1\"") &&
              strstr(json,"\"view_name\": \"logistic_itinerary\"") && !strstr(json,"shear_reversal"),
              "Forced Logistic records its view and ten controls");
    else if (candidate_id==QFT_BASE_TALBOT)
        check(strstr(json,"\"candidate\": \"talbot_diffraction\", \"candidate_id\": 13, \"operator_revision\": \"talbot-diffraction-v1\"") &&
              strstr(json,"\"view_name\": \"talbot_current\"") && !strstr(json,"shear_reversal"),
              "Talbot Diffraction records its view and ten controls");
    else if (candidate_id==QFT_BASE_GGH_TORUS)
        check(strstr(json,"\"candidate\": \"ggh_torus\", \"candidate_id\": 14, \"operator_revision\": \"ggh-torus-v1\"") &&
              strstr(json,"\"view_name\": \"ggh_enstrophy\"") && !strstr(json,"shear_reversal"),
              "GGH Torus records its view and ten controls");
    else
        check(strstr(json,"\"candidate\": \"qqrh_wedge\", \"candidate_id\": 15, \"operator_revision\": \"qqrh-wedge-v1\"") &&
              strstr(json,"\"view_name\": \"qqrh_factor_roots\"") && !strstr(json,"shear_reversal"),
              "QQRH Wedge records its view and ten controls");
}

static void verify_folder(IWICImagingFactory *factory,const wchar_t *folder,unsigned candidate_id,int expected_count) {
    check(SetCurrentDirectoryW(folder),"enter candidate folder");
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
    check(GetLastError()==ERROR_NO_MORE_FILES && records==expected_count,"candidate folder contains every expected mark");
    FindClose(find);
    for (int i=0;i<records;++i) {
        check(SetCurrentDirectoryW(names[i]),"enter published directory");
        verify_png(factory,candidate_id);
        verify_record(names[i],candidate_id);
        check(DeleteFileW(L"preview.png") && DeleteFileW(L"snapshot.json") && SetCurrentDirectoryW(L"..") &&
              RemoveDirectoryW(names[i]),"clean verified record");
    }
    check(SetCurrentDirectoryW(L"..") && RemoveDirectoryW(folder),"clean candidate folder");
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
    CandidateMarks *a=candidate_marks_open(NULL,QFT_BASE_MCMULLEN),*b=candidate_marks_open(NULL,QFT_BASE_MCMULLEN);
    CandidateMarks *twist=candidate_marks_open(NULL,QFT_BASE_LINKED_TWIST);
    static const unsigned candidates[]={QFT_BASE_PASCAL_CARRY,QFT_BASE_FORCED_LOGISTIC,QFT_BASE_TALBOT,
        QFT_BASE_GGH_TORUS,QFT_BASE_QQRH_WEDGE,QFT_BASE_WITNESS_RELAY,QFT_BASE_SCHUR_DISK};
    CandidateMarks *stores[sizeof candidates/sizeof candidates[0]];
    for (size_t i=0;i<sizeof candidates/sizeof candidates[0];++i) {
        stores[i]=candidate_marks_open(NULL,candidates[i]);
        check(stores[i] && candidate_marks_count(stores[i])==0,"each candidate starts with its own empty registry");
    }
    Observed oa={.folder="mcmullen"},ob={.folder="mcmullen"},ot={.folder="linked_twist"};
    candidate_marks_set_observer(a,observed_mark,&oa);candidate_marks_set_observer(b,observed_mark,&ob);
    candidate_marks_set_observer(twist,observed_mark,&ot);
    check(a && b && twist && candidate_marks_count(a)==0 && candidate_marks_count(b)==0 && candidate_marks_count(twist)==0,
          "both candidates empty on open");
    check(candidate_marks_open(NULL,0)==NULL && candidate_marks_open(NULL,65535)==NULL,"unregistered candidates rejected");
    render_gate=CreateEventW(NULL,TRUE,FALSE,NULL);
    check(render_gate!=NULL,"render gate");
    CandidateMark m={.captured={.wYear=2026,.wMonth=3,.wDay=4,.wHour=5,.wMinute=6,.wSecond=7,.wMilliseconds=8},
        .width=2,.height=2,.settings={.depth=3,.view=2,.base_fractal=QFT_BASE_MCMULLEN,.time_im_offset=-.5},
        .controls={.source="key",.rails={[DEPTH]={.value=2.875,.physical=3,.mode=1}}}};
    check(!candidate_marks_enqueue(a,&m),"missing presentation rejected");
    strcpy(m.presentation_id,"session-test-1");
    check(candidate_marks_enqueue(a,&m) && candidate_marks_enqueue(b,&m) && candidate_marks_enqueue(a,&m),
          "two concurrent stores accept three identical marks");
    check(!candidate_marks_enqueue(twist,&m),"McMullen mark excluded from Linked Twist registry");
    for (size_t i=0;i<sizeof candidates/sizeof candidates[0];++i) {
        m.settings.base_fractal=candidates[i];
        m.settings.seed=candidates[i]==QFT_BASE_SCHUR_DISK?UINT64_C(0x8000000000000001):0;
        snprintf(m.presentation_id,sizeof m.presentation_id,"session-test-%u",candidates[i]);
        check(!candidate_marks_enqueue(twist,&m) && candidate_marks_enqueue(stores[i],&m),
              "mark enters only its own candidate registry");
    }
    m.settings.base_fractal=QFT_BASE_LINKED_TWIST;
    strcpy(m.presentation_id,"session-test-2");
    m.settings.shear_reversal=.625;
    m.controls.rails[SHEAR_REVERSAL]=(InspectorMarkRail){.value=.625,.unit=.75,.physical=.625};
    check(!candidate_marks_enqueue(a,&m) && candidate_marks_enqueue(twist,&m),"Linked Twist mark confined to its own registry");
    m.width=0;
    check(candidate_marks_enqueue(twist,&m),"queued render failure fixture");
    m.controls.rails[DEPTH].value=99;
    m.settings.view=1;
    check(candidate_marks_count(a)==0 && candidate_marks_count(twist)==0 && SetEvent(render_gate),"pending work excluded from count");
    candidate_marks_close(a);
    candidate_marks_close(b);
    candidate_marks_close(twist);
    for (size_t i=0;i<sizeof candidates/sizeof candidates[0];++i) candidate_marks_close(stores[i]);
    check(oa.count==2 && ob.count==1 && ot.count==1,"observers enumerate only successful commits from their own queues");
    CloseHandle(render_gate);

    CandidateMarks *reopened=candidate_marks_open(NULL,QFT_BASE_MCMULLEN);
    twist=candidate_marks_open(NULL,QFT_BASE_LINKED_TWIST);
    check(twist && candidate_marks_count(twist)==1,"reopened Linked Twist counts its own mark");
    candidate_marks_close(twist);
    for (size_t i=0;i<sizeof candidates/sizeof candidates[0];++i) {
        stores[i]=candidate_marks_open(NULL,candidates[i]);
        check(stores[i] && candidate_marks_count(stores[i])==1,"reopened candidate score");
        candidate_marks_close(stores[i]);
    }
    check(reopened && candidate_marks_count(reopened)==3,"close drained both queues, reopen counts duplicates");
    check(SetCurrentDirectoryW(L"mcmullen") && CreateDirectoryW(L"mark-incomplete",NULL),"incomplete mark fixture");
    FILE *partial=_wfopen(L"mark-incomplete\\snapshot.json",L"wb");
    check(partial && fclose(partial)==0 && candidate_marks_count(reopened)==3,"metadata alone does not count");
    candidate_marks_close(reopened);
    check(DeleteFileW(L"mark-incomplete\\snapshot.json") && RemoveDirectoryW(L"mark-incomplete") && SetCurrentDirectoryW(root),
          "remove incomplete fixture");

    IWICImagingFactory *factory=NULL;
    check(SUCCEEDED(CoInitializeEx(NULL,COINIT_MULTITHREADED)) &&
          SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,
                    (void **)&factory)),"initialize Windows image decoder");
    verify_folder(factory,L"mcmullen",QFT_BASE_MCMULLEN,3);
    verify_folder(factory,L"linked_twist",QFT_BASE_LINKED_TWIST,1);
    verify_folder(factory,L"pascal_carry",QFT_BASE_PASCAL_CARRY,1);
    verify_folder(factory,L"forced_logistic",QFT_BASE_FORCED_LOGISTIC,1);
    verify_folder(factory,L"talbot_diffraction",QFT_BASE_TALBOT,1);
    verify_folder(factory,L"ggh_torus",QFT_BASE_GGH_TORUS,1);
    verify_folder(factory,L"qqrh_wedge",QFT_BASE_QQRH_WEDGE,1);
    verify_folder(factory,L"witness_relay",QFT_BASE_WITNESS_RELAY,1);
    verify_folder(factory,L"schur_disk",QFT_BASE_SCHUR_DISK,1);
    IWICImagingFactory_Release(factory);
    CoUninitialize();
    check(SetCurrentDirectoryW(temp) && RemoveDirectoryW(root),"clean isolated registry");
    puts("PASS candidate marks: independent candidate scores, duplicate marks, concurrent queues, PNG pixels and metadata");
    return 0;
}
