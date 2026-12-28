"""Run with Python on Windows from repository root after build. No live page, audio or microphone."""
import ctypes as c, pathlib, subprocess, tempfile, os, time, sys, winreg, uuid
from ctypes import wintypes as w
root=pathlib.Path.cwd()
sdk=root/'toolchain/wv2/build/native'
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as temp:
    tmp=pathlib.Path(temp)
    key='Software\\DottyBloodTest'+uuid.uuid4().hex
    (tmp/'dots').mkdir()
    (tmp/'dots/index.html').write_text("""<main class="thread-pane">
    <article class="message-row" data-message-id="a1"><div class="message-text">Offline reply</div></article>
    <button type="button" aria-label="Attach file" onclick="document.querySelector('.message-text').textContent='picker';this.onclick=()=>document.querySelector('.message-text').textContent='duplicate';let other=this.cloneNode(true);other.onclick=this.onclick;this.after(other)">Attach</button>
    <textarea></textarea><button aria-label="Senden" onclick="let t=document.querySelector('textarea'),a=document.querySelector('article').cloneNode(true);a.classList.add('self');a.dataset.messageId='u1';a.firstChild.textContent=t.value;t.value='';this.after(a)">Send</button>
    </main>""")
    scripts=(root/'dist/scripts.h').read_text(encoding='utf8').replace('chatgpt.com','dotty.invalid')
    (tmp/'scripts.h').write_text(scripts,encoding='utf8')
    src=(root/'lightweight/windows.cpp').read_text(encoding='utf8').replace('chatgpt.com','dotty.invalid')
    src=src.replace('Software\\\\DottyBlood',key.replace('\\','\\\\')).replace('LOCALAPPDATA','DOTTY_TEST_DIR')
    src=src.replace('ShowWindow(frame,SW_RESTORE);SetForegroundWindow(frame);','')
    src=src.replace('resize();web->Navigate(landing().c_str());',r'''
    Ptr<ICoreWebView2_3> mapping;
    if(FAILED(web.As(&mapping))) {finish(9);return;}
    wchar_t path[MAX_PATH];GetEnvironmentVariableW(L"DOTTY_TEST_DIR",path,MAX_PATH);
    mapping->SetVirtualHostNameToFolderMapping(L"dotty.invalid",path,COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY);
    resize();web->Navigate(savedSelection().empty()?L"https://dotty.invalid/dots/index.html":landing().c_str());''')
    assert 'chatgpt.com' not in src+scripts and 'SetVirtualHostNameToFolderMapping' in src
    (tmp/'test.cpp').write_text(src,encoding='utf8')
    subprocess.run(['clang-cl','/nologo','/std:c++20','/utf-8','/EHsc','/MD','/LD','/I'+str(sdk/'include'),'test.cpp','/link','windowsapp.lib','user32.lib','ole32.lib','advapi32.lib',str(sdk/'x64/WebView2LoaderStatic.lib')],cwd=tmp,check=True)
    os.environ['DOTTY_TEST_DIR']=temp
    c.windll.ole32.CoInitializeEx(None,2)
    dll=c.CDLL(str(tmp/'test.dll'))
    def pump(seconds):
        end=time.monotonic()+seconds
        msg=w.MSG()
        while time.monotonic()<end:
            while c.windll.user32.PeekMessageW(c.byref(msg),None,0,0,1):
                c.windll.user32.TranslateMessage(c.byref(msg))
                c.windll.user32.DispatchMessageW(c.byref(msg))
            time.sleep(.01)
    def request(op,expected,text=b''):
        assert dll.dot_request(op,text,c.c_size_t(len(text)))==1,op
        for _ in range(200):
            pump(.05)
            code=dll.dot_poll()
            if code:
                print('operation',op,'result',code,flush=True)
                assert code==expected
                return
        raise TimeoutError(op)
    try:
        assert dll.dot_reading(2)==0 and dll.dot_reading(1)==1
        subprocess.run([sys.executable,'-c','import ctypes;assert ctypes.CDLL(r"'+str(tmp/'test.dll')+'").dot_reading(2)==1'],check=True)
        assert dll.dot_reading(0)==0 and dll.dot_reading(3)==1
        count=dll.dot_voices()
        if count:
            assert dll.dot_voicepref(1,0)==1 and dll.dot_voicepref(4,0)==1 and dll.dot_voicepref(5,0)==0
        assert dll.dot_shell(1)==0
        first=dll.dot_shell(2)
        second=dll.dot_shell(2)
        assert first in (1,3) and second in (2,3)
        assert dll.dot_shell(2)==0 and dll.dot_shell(3)==0
        print('voice choice and shortcut presets',count,first,second,flush=True)
        assert dll.dot_consent(2)==0 and dll.dot_consent(1)==1
        subprocess.run([sys.executable,'-c','import ctypes;assert ctypes.CDLL(r"'+str(tmp/'test.dll')+'").dot_consent(2)==1'],check=True)
        assert dll.dot_consent(0)==0 and dll.dot_consent(2)==0
        print('isolated persistence and revoke passed',flush=True)
        assert dll.dot_open()
        pump(5)
        assert dll.dot_poll()==0
        assert dll.dot_request(4,b'no',c.c_size_t(2))==0
        assert dll.dot_request(7,b'',c.c_size_t(0))==0
        request(1,1)
        request(2,2)
        buf=c.create_string_buffer(1024)
        n=dll.dot_result(0,buf,c.c_size_t(1024))
        assert buf.raw[:n]==b'Offline reply'
        for attempt in range(2):
            assert dll.dot_request(7,b'',c.c_size_t(0))==1
            pump(.3)
            request(2,2)
            n=dll.dot_result(0,buf,c.c_size_t(1024))
            assert buf.raw[:n]==b'picker'
        print('attachment action and ambiguity guard passed',flush=True)
        request(5,6,b'a1')
        # User action during an outstanding background refresh.
        assert dll.dot_request(2,b'',c.c_size_t(0))==1
        request(4,4,b'example "quoted"')
        request(3,3)
        n=dll.dot_result(0,buf,c.c_size_t(1024))
        assert b'example "quoted"' in buf.raw[:n]
        assert dll.dot_target(0)==1
        subprocess.run([sys.executable,'-c','import ctypes;assert ctypes.CDLL(r"'+str(tmp/'test.dll')+'").dot_target(0)==1'],check=True)
        assert dll.dot_consent(0)==0 and dll.dot_poll()==9
        pump(1)
        assert dll.dot_open()
        pump(5)
        request(9,1)
        request(2,2)
        assert dll.dot_target(1)==1 and dll.dot_target(0)==0
        assert dll.dot_request(4,b'no',c.c_size_t(2))==0
        print('selection restored, revalidated and disconnected',flush=True)
        print('offline WebView2 passed',flush=True)
    finally:
        winreg.DeleteKey(winreg.HKEY_CURRENT_USER,key)