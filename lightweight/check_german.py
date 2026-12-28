"""Local DE cross-model test. Fixed public examples only. No playback or network."""
import json, re, sys, time, unicodedata
from pathlib import Path
import numpy as np
import onnxruntime as ort

def load(path):
    return json.loads(Path(path).read_text(encoding="utf8"))

def session(path):
    options = ort.SessionOptions()
    options.intra_op_num_threads = 2
    options.inter_op_num_threads = 1
    options.enable_cpu_mem_arena = False
    options.add_session_config_entry("session.intra_op.allow_spinning", "0")
    return ort.InferenceSession(path, options, providers=["CPUExecutionProvider"])

digits = "null eins zwei drei vier fünf sechs sieben acht neun zehn elf zwölf dreizehn vierzehn fünfzehn sechzehn siebzehn achtzehn neunzehn".split()
tens = "null zehn zwanzig dreißig vierzig fünfzig sechzig siebzig achtzig neunzig".split()
def number(n):
    if not 0 <= n <= 9999:
        raise ValueError(n)
    if n < 20:
        return digits[n]
    if n < 100:
        q, r = divmod(n, 10)
        return (("ein" if r == 1 else digits[r])+"und" if r else "") + tens[q]
    q, r = divmod(n, 1000 if n >= 1000 else 100)
    return ("ein" if q == 1 else digits[q]) + ("tausend" if n >= 1000 else "hundert") + (number(r) if r else "")

# Kitten v1 uses single vocabulary symbols for tied phonemes.
tied = dict(zip("aɪ aʊ dz dʒ eɪ oʊ əʊ ss ts tʃ ɔɪ".split(), "IWʣʤAOQSʦʧY"))
def convert(unit):
    return "".join(c for c in unit if c in "ˈˌ") + tied.get(unit.rstrip("ˈˌ"),unit.rstrip("ˈˌ")).replace("-","")

def word(w):
    if len(w)>meta["max_len"] or not all(c in chars for c in w):
        raise ValueError(w)
    ids=np.asarray([[chars[c] for c in w]],np.int64)
    logits=g2p.run(None,{"chars":ids})[0][0]
    last=None
    phones=[]
    for label in logits.argmax(axis=-1):
        if label != last and label != meta["blank"]:
            phones.append(convert(meta["units"][label]))
        last=label
    if not phones:
        raise ValueError(w)
    return "".join(phones)

def encode(text):
    text=unicodedata.normalize("NFC",text)
    if re.search(r"\d[,.:/-]\d|(?<!\w)0\d|[^\w\s.,!?;:]|_",text):
        raise ValueError("unsupported text")
    normalized=re.sub(r"[0-9]+",lambda m:number(int(m[0])),text)
    phones=re.sub(r"\w+",lambda m:word(m[0]),normalized)
    if len(phones)>350 or not set(phones)<=vocab.keys():
        raise ValueError(ascii(set(phones)-vocab.keys()))
    return normalized,phones,[0,*map(vocab.__getitem__,phones),10,0]

samples=["Guten Morgen! Wie geht es dir?", "Ich habe 2 neue Nachrichten.", "Heute ist es schön, aber kalt.",
         "Der nächste Zug fährt um 12 Uhr.", "Bitte öffne das Fenster.", "Das kostet 42 Euro.",
         "Die Straße führt über eine Brücke.", "Wir treffen uns am Hauptbahnhof.",
         "Du hast 3 Aufgaben und 15 Minuten.", "Vielen Dank für deine Hilfe!"]
if __name__=="__main__":
    meta=load("ap-apptor-g2p-de.json")
    chars={c:i for i,c in enumerate(meta["chars"])}
    vocab=load("vocab.json")
    print("Out of vocabulary",ascii([s for s in meta["units"] if not set(convert(s))<=vocab.keys()]))
    g2p=session("ap-apptor-g2p-de.onnx")
    nano=session("kitten_tts_2_nano_de_int4.onnx")
    with np.load("voices_de.npz",allow_pickle=False) as voices:
        anna=voices["anna"]
    if "--asr" in sys.argv:
        import ctypes as c
        lib=c.CDLL(str(Path("asr/vosk/libvosk.dll").resolve()))
        def api(name,result,*args):
            f=getattr(lib,"vosk_"+name)
            f.argtypes=args
            f.restype=result
            return f
        ptr=c.c_void_p
        api("set_log_level",None,c.c_int)(-1)
        model=api("model_new",ptr,c.c_char_p)(b"vosk-model-small-de-0.15")
        assert model
        create=api("recognizer_new",ptr,ptr,c.c_float)
        accept=api("recognizer_accept_waveform",c.c_int,ptr,c.c_char_p,c.c_int)
        final=api("recognizer_final_result",c.c_char_p,ptr)
        release=api("recognizer_free",None,ptr)
    if "--native" in sys.argv:
        import ctypes as c
        folder=Path(sys.argv[sys.argv.index("--native")+1]).resolve()
        render=c.CDLL(str(folder/"DottyNano.dll")).nano_de
        render.argtypes=[c.c_wchar_p,c.c_wchar_p,c.POINTER(c.c_int16),c.c_uint]
        render.restype=c.c_uint
        buf=(c.c_int16*1440000)()
        for unsupported in ["", "3,14", "A"*41, "🐰", "12:45"]:
            assert not render(str(folder),unsupported,buf,len(buf))
    correct=total=0
    for sample in samples:
        start=time.perf_counter()
        normalized,phones,ids=encode(sample)
        ms=round(1000*(time.perf_counter()-start))
        pcm=nano.run(None,dict(input_ids=np.array([ids],np.int64),style=anna[len(ids)-1:len(ids)],speed=np.ones(1,np.float32)))[0].ravel()
        if "--native" in sys.argv:
            when=time.perf_counter()
            count=render(str(folder),sample,buf,len(buf))
            print("native",count,round(1000*(time.perf_counter()-when)),flush=True)
            assert count==pcm.size
            pcm=np.ctypeslib.as_array(buf)[:count].astype(np.float32)/32767
        assert np.isfinite(pcm).all() and np.max(np.abs(pcm))>.01
        print(ascii(normalized),ms,round(pcm.size/24000,2),ascii(phones))
        if "--asr" in sys.argv:
            rec=create(model,24000)
            assert rec
            raw=(pcm.clip(-1,1)*32767).astype("<i2").tobytes()
            try:
                if accept(rec,raw,len(raw))<0:
                    raise RuntimeError("recognition failed")
                heard=json.loads(final(rec))["text"]
            finally:
                release(rec)
            expected=re.findall(r"\w+",normalized.lower())
            print(ascii(heard))
            total+=1
            correct+=int(expected==heard.split())
    if total:
        api("model_free",None,ptr)(model)
        print("Exact sentence matches",correct,total)