"""Prepare an opt-in, private German voice pack from verified upstream files."""
from hashlib import sha256
from pathlib import Path
import json, shutil, sys
import numpy as np
from check_german import convert

files = {
    "ap-apptor-g2p-de.json":"82759D03B9FF4AE01112A470BB4B34960B3471187A3DD6060292C4FC232FD6D5",
    "ap-apptor-g2p-de.onnx":"D981694E7A03030B2169BE46B2094775DDE4EC5A3E9406C92A3FC8F1ED8BBEC3",
    "vocab.json":"F96BA7BAAC25095152C28D9D23BCA33685CD7411AAD802F9FB1C9A3D2B06D046",
    "kitten_tts_2_nano_de_int4.onnx":"74597D6263A5643563FCEDBBA72B718935524905926CF265D7763746B4799C87",
    "voices_de.npz":"6E2D792497A0097CE8DEEC3EC1EAD649653DCAF7C1819FAADC2789E89AC31827",
    "runtime/onnxruntime/capi/onnxruntime.dll":"B7D046825412FE3D6C582145F527A197817B2ED717A3A3F21C6E81896F5FCE48",
}
for name, digest in files.items():
    if sha256(Path(name).read_bytes()).hexdigest().upper()!=digest:
        sys.exit("Unexpected file "+name)
out=Path(sys.argv[1])
out.mkdir(exist_ok=True,parents=True)
for name in files:
    if name.endswith((".onnx",".dll")):
        shutil.copyfile(name,out/Path(name).name)
with np.load("voices_de.npz",allow_pickle=False) as pack:
    voice=pack["anna"]
    if voice.shape!=(510,256) or voice.dtype!=np.float32 or not np.isfinite(voice).all():
        sys.exit("Unexpected voice")
    voice.tofile(out/"anna.f32")
meta=json.loads(Path("ap-apptor-g2p-de.json").read_text(encoding="utf8"))
vocab=json.loads(Path("vocab.json").read_text(encoding="utf8"))
with open("nano_map.h","w",encoding="ascii") as f:
    for name,mapping in [("letters",{x:i for i,x in enumerate(meta["chars"])}),("symbols",vocab)]:
        print("static const std::map<wchar_t,int> "+name+"={",file=f)
        for c,i in mapping.items():
            if len(c)==1:
                print("{%d,%d},"%(ord(c),i),file=f)
        print("};",file=f)
    print("static const std::vector<int64_t> units[]={",file=f)
    for item in meta["units"]:
        print("{"+",".join(str(vocab.get(c,-1)) for c in convert(item))+"},",file=f)
    print("};",file=f)