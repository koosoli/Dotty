// Narrow Win32 picker candidate. UI disabled by default; build the enabled
// branch only for compilation review, never load/call in synthetic tests.
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef DOTTY_PICKER_ENABLE_UI
#define DOTTY_PICKER_ENABLE_UI 0
#endif
#define PICK_MAX_WIRE (8u + 20u * (4u + 65534u))
#define PICK_MAX_UNITS 32767u
enum { PICK_INVALID=0, PICK_SELECTED=1, PICK_CANCELLED=2, PICK_BLOCKED=3,
       PICK_OS_ERROR=4, PICK_LIMIT=5, PICK_DISABLED=6 };

typedef struct {
    uint32_t folder, multi, max_count;
    const wchar_t *title_en, *title_de, *name, *spec;
} PickPlan;

static const PickPlan plans[] = {
    {1,0,1,L"Choose project folder",L"Projektordner ausw\u00e4hlen",NULL,NULL},
    {0,0,1,L"Choose one local file",L"Lokale Datei ausw\u00e4hlen",L"JS / TS / JSON",L"*.js;*.cjs;*.mjs;*.ts;*.json"},
    {0,1,20,L"Choose files to attach",L"Dateien anh\u00e4ngen",NULL,NULL},
    {1,0,1,L"Choose workspace",L"Arbeitsordner w\u00e4hlen",NULL,NULL},
    {0,0,1,L"Choose an image copy source",L"Original f\u00fcr Bildkopie w\u00e4hlen",L"Image",L"*.png"},
    {0,0,1,L"Choose an image copy source",L"Original f\u00fcr Bildkopie w\u00e4hlen",L"Image",L"*.png;*.jpg;*.jpeg"},
    {0,0,1,L"Choose image recipe",L"Bildrezept w\u00e4hlen",L"Dotty",L"*.json"},
    {0,1,4,L"Choose 1-4 image sources",L"1-4 Originalbilder w\u00e4hlen",L"PNG / JPEG",L"*.png;*.jpg;*.jpeg"},
};

static const PickPlan *plan(uint32_t purpose) {
    return purpose < (sizeof(plans)/sizeof(plans[0])) ? &plans[purpose] : NULL;
}

uint32_t dotty_win_picker_flags(uint32_t purpose) {
    const PickPlan *p=plan(purpose);
    if (!p) return 0;
    uint32_t flags=FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR|FOS_DONTADDTORECENT;
    flags |= p->folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST;
    if (p->multi) flags|=FOS_ALLOWMULTISELECT;
    return flags;
}

uint32_t dotty_win_picker_hresult(int32_t value) {
    HRESULT hr=(HRESULT)value;
    if (hr==HRESULT_FROM_WIN32(ERROR_CANCELLED)) return PICK_CANCELLED;
    return FAILED(hr)?PICK_OS_ERROR:PICK_SELECTED;
}

// Defense in depth for the optional default path: only a local drive-rooted
// path that has already passed host canonicalization/realpath policy may be
// passed into SHCreateItemFromParsingName. The picker never resolves a remote
// or device default, and this does NOT validate any returned selected path.
static int default_path_valid(const uint16_t *d,size_t n) {
    if (!n) return 1;
    if (!d||n<3||n>PICK_MAX_UNITS) return 0;
    uint16_t letter=d[0];
    if (!((letter>='A'&&letter<='Z')||(letter>='a'&&letter<='z')) || d[1]!=':' || (d[2]!='\\'&&d[2]!='/')) return 0;
    for (size_t i=3;i<n;i++) {
        uint16_t c=d[i];
        if (c==':'||c<32||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069)) return 0;
    }
    return 1;
}

static uint64_t result(uint32_t status,uint32_t written) {
    return ((uint64_t)status<<32)|written;
}

#if DOTTY_PICKER_ENABLE_UI
static void put16(uint8_t *out,size_t at,uint16_t v) {
    out[at]=(uint8_t)(v&255); out[at+1]=(uint8_t)(v>>8);
}
#endif

uint64_t dotty_win_pick(
    uint64_t owner_handle, uint32_t activated, uint32_t purpose, uint32_t language,
    const uint16_t *default_dir, size_t default_len,
    uint8_t *out, size_t cap)
{
    if (!out || cap<8 || cap>PICK_MAX_WIRE) return result(PICK_INVALID,0);
    SecureZeroMemory(out,cap);
    const PickPlan *p=plan(purpose);
    if (!p || language>1 || !default_path_valid(default_dir,default_len))
        return result(PICK_INVALID,0);
    // This guard is only a final check, not an authority grant: the native UI
    // must issue one trusted, single-use gesture ticket for its exact local
    // event and owner. No webview/remote invocation is allowed.
    if (activated!=1 || !owner_handle) return result(PICK_BLOCKED,0);

#if !DOTTY_PICKER_ENABLE_UI
    // Synthetic build: even a valid-looking request cannot invoke COM or UI.
    return result(PICK_DISABLED,0);
#else
    HWND owner=(HWND)(uintptr_t)owner_handle;
    DWORD pid=0;
    if (!IsWindow(owner)) return result(PICK_BLOCKED,0);
    DWORD owner_thread=GetWindowThreadProcessId(owner,&pid);
    if (!owner_thread || owner_thread!=GetCurrentThreadId() || pid!=GetCurrentProcessId())
        return result(PICK_BLOCKED,0);

    // Caller must execute on the owned native STA UI thread from an explicitly
    // activated local control; preserve modal guard until this returns.
    HRESULT initial=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    if (FAILED(initial)) return result(PICK_OS_ERROR,0);
    HRESULT hr=E_FAIL;
    IFileOpenDialog *dialog=NULL;
    IShellItemArray *items=NULL;
    IShellItem *folder=NULL;
    IShellItem *item=NULL;
    wchar_t *dir=NULL,*selected=NULL;
    uint32_t status=PICK_OS_ERROR;
    uint32_t written=0;
    size_t pos=8;
    DWORD count=0;
    FILEOPENDIALOGOPTIONS existing=0;

    hr=CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void**)&dialog);
    if (FAILED(hr)||!dialog) goto done;
    hr=IFileOpenDialog_GetOptions(dialog,&existing);
    if (FAILED(hr)) goto done;
    existing &= ~(FOS_PICKFOLDERS|FOS_ALLOWMULTISELECT|FOS_FILEMUSTEXIST|FOS_ALLNONSTORAGEITEMS|FOS_NOVALIDATE);
    hr=IFileOpenDialog_SetOptions(dialog,existing|dotty_win_picker_flags(purpose));
    if (FAILED(hr)) goto done;
    hr=IFileOpenDialog_SetTitle(dialog,language?p->title_de:p->title_en);
    if (FAILED(hr)) goto done;
    if (p->spec) {
        COMDLG_FILTERSPEC filter={p->name,p->spec};
        hr=IFileOpenDialog_SetFileTypes(dialog,1,&filter);
        if (FAILED(hr)) goto done;
        hr=IFileOpenDialog_SetFileTypeIndex(dialog,1);
        if (FAILED(hr)) goto done;
    }
    if (default_len) {
        // Only a previously host-validated, selected local directory may be
        // supplied. SetFolder does not grant access or open file contents.
        dir=CoTaskMemAlloc((default_len+1)*sizeof(wchar_t));
        if (!dir) goto done;
        for (size_t i=0;i<default_len;i++) dir[i]=(wchar_t)default_dir[i];
        dir[default_len]=0;
        hr=SHCreateItemFromParsingName(dir,NULL,&IID_IShellItem,(void**)&folder);
        if (FAILED(hr)||!folder) goto done;
        hr=IFileOpenDialog_SetFolder(dialog,folder);
        if (FAILED(hr)) goto done;
    }
    // Never call SetForegroundWindow or activate unrelated windows.
    // The real modal dialog is permitted only by the explicit local gesture.
    hr=IFileOpenDialog_Show(dialog,owner);
    status=dotty_win_picker_hresult((int32_t)hr);
    if (status!=PICK_SELECTED) goto done;
    status=PICK_OS_ERROR;
    hr=IFileOpenDialog_GetResults(dialog,&items);
    if (FAILED(hr)||!items) goto done;
    hr=IShellItemArray_GetCount(items,&count);
    if (FAILED(hr)) goto done;
    if (!count||count>p->max_count) { status=PICK_LIMIT; goto done; }
    out[0]='D';out[1]='P';out[2]='K';out[3]='1';
    put16(out,4,(uint16_t)count);
    for (DWORD i=0;i<count;i++) {
        SFGAOF actual=0;
        hr=IShellItemArray_GetItemAt(items,i,&item);
        if (FAILED(hr)||!item) goto done;
        hr=IShellItem_GetAttributes(item,SFGAO_FILESYSTEM|SFGAO_FOLDER,&actual);
        if (FAILED(hr)||!(actual&SFGAO_FILESYSTEM)||!!(actual&SFGAO_FOLDER)!=!!p->folder) goto done;
        hr=IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&selected);
        if (FAILED(hr)||!selected) goto done;
        size_t units=0;
        while (units<=PICK_MAX_UNITS && selected[units]) units++;
        if (!units||units>PICK_MAX_UNITS||pos+4+2*units>cap) { status=PICK_LIMIT; goto done; }
        // Exact UTF-16 metadata, no canonicalization/normalization/stat/open.
        // Filesystem/folder bits are advisory, NOT a permission or safe path.
        out[pos]=p->folder?3:1;
        put16(out,pos+2,(uint16_t)units);
        pos+=4;
        for (size_t j=0;j<units;j++) {
            put16(out,pos,(uint16_t)selected[j]);
            pos+=2;
        }
        CoTaskMemFree(selected);selected=NULL;
        IShellItem_Release(item);item=NULL;
    }
    status=PICK_SELECTED;written=(uint32_t)pos;

done:
    if(selected) CoTaskMemFree(selected);
    if(item) IShellItem_Release(item);
    if(items) IShellItemArray_Release(items);
    if(folder) IShellItem_Release(folder);
    if(dir) CoTaskMemFree(dir);
    if(dialog) IFileOpenDialog_Release(dialog);
    CoUninitialize();
    if(status!=PICK_SELECTED) { SecureZeroMemory(out,cap);written=0; }
    return result(status,written);
#endif
}
