"""Offline CPU smoke. Run from the verified Nano asset directory, one process per language."""
import json, sys, time, gc
from pathlib import Path
import numpy as np
import psutil
import onnxruntime as ort

lang = sys.argv[1]
voice, phones = {
    "de": ("anna", "\u0261\u02c8u\u02d0t\u0259n m\u02c8\u0254\u0281\u0261\u0259n!"),
    "en": ("eleanor", "\u0261\u02c8\u028ad m\u02c8\u0254\u02d0n\u026a\u014b!"),
}[lang]
p = psutil.Process()
def memory():
    info = p.memory_info()
    return [round(y/1048576, 2) for y in (info.rss, info.private)]
def elapsed(t):
    return round(1000*(time.perf_counter()-t), 1)
base = memory()
start = time.perf_counter()
vocab = json.loads(Path("vocab.json").read_text(encoding="utf8"))
tokens = [0, *(vocab[ch] for ch in phones), 10, 0]
with np.load(f"voices_{lang}.npz", allow_pickle=False) as pack:
    style = pack[voice][len(tokens)-1:len(tokens)].copy()
assert style.shape == (1,256) and style.dtype == np.float32
inputs = dict(input_ids=np.array([tokens],np.int64), style=style, speed=np.ones(1,np.float32))
if "--fixture" in sys.argv:
    with open(f"{lang}.fixture","wb") as out:
        out.write(style.tobytes())
        out.write(inputs['input_ids'].tobytes())
    sys.exit(0)
opts = ort.SessionOptions()
opts.intra_op_num_threads = 2
opts.inter_op_num_threads = 1
opts.add_session_config_entry("session.intra_op.allow_spinning","0")
opts.enable_cpu_mem_arena = False
session = ort.InferenceSession(f"kitten_tts_2_nano_{lang}_int4.onnx",opts,providers=["CPUExecutionProvider"])
load = elapsed(start)
for i in range(4):
    t = time.perf_counter()
    wave, durations = session.run(None, inputs)
    ms = elapsed(t)
    if not i:
        print(lang,"load",load,"first buffer",elapsed(start),"baseline MiB",base)
    assert np.isfinite(wave).all() and wave.size>2400 and np.max(np.abs(wave))>0.01
    print(i,ms,"ms",round(wave.size/24000,3),"seconds",memory())
del session, wave, durations
gc.collect()
print("post unload",memory())