#define WIN32_LEAN_AND_MEAN
#include "review_feedback.h"
#include <objbase.h>
#include <stdlib.h>
#include <wchar.h>

enum { ANSWER_EDIT=1001 };

typedef struct {
    const wchar_t *candidate,*path;
} Feedback;

static wchar_t *read_answer(HWND edit,int *length) {
    int capacity=GetWindowTextLengthW(edit)+1;
    if (capacity<=1) return NULL;
    wchar_t *text=malloc((size_t)capacity*sizeof *text);
    if (!text) return NULL;
    *length=GetWindowTextW(edit,text,capacity);
    for (int i=0;i<*length;++i) {
        WORD type;
        if (GetStringTypeW(CT_CTYPE1,text+i,1,&type) && !(type&C1_SPACE)) return text;
    }
    free(text);
    return NULL;
}

/* Stage in the same directory as the session. A unique temporary file and
   a non-replacing rename also protect the first reply to a given session. */
static int save_answer(const wchar_t *path,const wchar_t *text,int length) {
    int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,length,NULL,0,NULL,NULL);
    char *utf8=bytes>0?malloc((size_t)bytes):NULL;
    size_t capacity=wcslen(path)+64;
    wchar_t *stage=malloc(capacity*sizeof *stage);
    GUID id;
    wchar_t guid[40];
    int ok=utf8 && stage && WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,text,length,
                                                utf8,bytes,NULL,NULL)==bytes &&
           SUCCEEDED(CoCreateGuid(&id)) && StringFromGUID2(&id,guid,40) &&
           swprintf(stage,capacity,L"%ls.%ls.tmp",path,guid)>0;
    HANDLE file=ok?CreateFileW(stage,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL):INVALID_HANDLE_VALUE;
    ok=0;
    if (file!=INVALID_HANDLE_VALUE) {
        DWORD written=0;
        ok=WriteFile(file,utf8,(DWORD)bytes,&written,NULL) && written==(DWORD)bytes && FlushFileBuffers(file);
        if (!CloseHandle(file)) ok=0;
        if (ok) ok=MoveFileExW(stage,path,MOVEFILE_WRITE_THROUGH)!=0;
        if (!ok) DeleteFileW(stage);
    }
    free(stage);free(utf8);
    return ok;
}

static HWND add_control(HWND dialog,const wchar_t *cls,const wchar_t *label,DWORD ex,DWORD style,
                        int id,int x,int y,int width,int height) {
    RECT r={x,y,x+width,y+height};
    MapDialogRect(dialog,&r);
    HWND child=CreateWindowExW(ex,cls,label,WS_CHILD|WS_VISIBLE|style,r.left,r.top,
                               r.right-r.left,r.bottom-r.top,dialog,(HMENU)(INT_PTR)id,
                               (HINSTANCE)GetWindowLongPtrW(dialog,GWLP_HINSTANCE),NULL);
    SendMessageW(child,WM_SETFONT,SendMessageW(dialog,WM_GETFONT,0,0),FALSE);
    return child;
}

static INT_PTR CALLBACK feedback_dialog(HWND dialog,UINT message,WPARAM wp,LPARAM lp) {
    if (message==WM_INITDIALOG) {
        Feedback *review=(Feedback *)lp;
        SetWindowLongPtrW(dialog,DWLP_USER,(LONG_PTR)review);
        SetWindowTextW(dialog,L"Fractal feedback");
        wchar_t question[256];
        if (swprintf(question,256,L"What stood out to you about %ls?",review->candidate)<0) {
            EndDialog(dialog,IDCANCEL);
            return TRUE;
        }
        HWND label=add_control(dialog,L"STATIC",question,0,SS_LEFT,-1,12,10,246,20);
        HWND edit=add_control(dialog,L"EDIT",L"",WS_EX_CLIENTEDGE,
                              WS_TABSTOP|ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL|WS_VSCROLL,
                              ANSWER_EDIT,12,32,246,60);
        int buttons_y=102;
        if (!review->path) {
            add_control(dialog,L"STATIC",L"Session storage is unavailable. You can copy your answer.",0,
                        SS_LEFT,-1,12,97,246,20);
            buttons_y+=22;
        }
        HWND save=add_control(dialog,L"BUTTON",L"Save",0,WS_TABSTOP|BS_DEFPUSHBUTTON,IDOK,154,buttons_y,50,16);
        HWND skip=add_control(dialog,L"BUTTON",L"Skip",0,WS_TABSTOP|BS_PUSHBUTTON,IDCANCEL,208,buttons_y,50,16);
        if (!label || !edit || !save || !skip) {EndDialog(dialog,IDCANCEL);return TRUE;}
        EnableWindow(save,FALSE);
        SetFocus(edit);
        return FALSE;
    }
    if (message==WM_CLOSE) {EndDialog(dialog,IDCANCEL);return TRUE;}
    if (message!=WM_COMMAND) return FALSE;
    if (LOWORD(wp)==IDCANCEL) {EndDialog(dialog,IDCANCEL);return TRUE;}
    Feedback *review=(Feedback *)GetWindowLongPtrW(dialog,DWLP_USER);
    if (!review || !review->path) return LOWORD(wp)==IDOK;
    if (LOWORD(wp)==ANSWER_EDIT && HIWORD(wp)==EN_CHANGE) {
        int length;
        wchar_t *answer=read_answer((HWND)lp,&length);
        EnableWindow(GetDlgItem(dialog,IDOK),answer!=NULL);
        free(answer);
        return TRUE;
    }
    if (LOWORD(wp)==IDOK) {
        int length;
        wchar_t *answer=read_answer(GetDlgItem(dialog,ANSWER_EDIT),&length);
        if (answer) {
            int saved=save_answer(review->path,answer,length);
            free(answer);
            if (saved) EndDialog(dialog,IDOK);
            else MessageBoxW(dialog,L"Your feedback could not be saved. You can retry or copy your text.",
                             L"Fractal feedback",MB_OK|MB_ICONERROR);
        }
        return TRUE;
    }
    return FALSE;
}

static wchar_t *feedback_path(const wchar_t *review_json_path) {
    if (!review_json_path) return NULL;
    size_t n=wcslen(review_json_path);
    if (n<6 || _wcsicmp(review_json_path+n-5,L".json")) return NULL;
    DWORD attr=GetFileAttributesW(review_json_path);
    if (attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_DIRECTORY)) return NULL;
    const wchar_t suffix[]=L".feedback.txt";
    wchar_t *path=malloc((n-5+sizeof suffix/sizeof *suffix)*sizeof *path);
    if (!path) return NULL;
    wmemcpy(path,review_json_path,n-5);
    wcscpy(path+n-5,suffix);
    return path;
}

void qft_review_feedback(HINSTANCE instance,const wchar_t *candidate_name,const wchar_t *review_json_path) {
    wchar_t enabled[2];
    if (GetEnvironmentVariableW(L"QFT_REVIEW_PROMPT",enabled,2)==1 && enabled[0]==L'0') return;
    if (!candidate_name) return;
    wchar_t *path=feedback_path(review_json_path);
    Feedback review={candidate_name,path};

    /* A standard empty dialog template with a native font. Child positions
       above are in dialog units, so Windows scales them with the font. */
    _Alignas(DWORD) struct {
        DLGTEMPLATE header;
        WORD menu,window_class,title,point_size;
        wchar_t face[9];
    } tmpl={.header={.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER|DS_SETFONT,
                     .cx=270,.cy=130},.point_size=10,.face=L"Segoe UI"};
    if (!path) tmpl.header.cy+=22;
    DialogBoxIndirectParamW(instance,&tmpl.header,NULL,feedback_dialog,(LPARAM)&review);
    free(path);
}
