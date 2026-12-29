"""Build-time only expected header for trusted preview host, from already verified runtime proof."""
import sys
from pathlib import Path
root=Path(__file__).parent
sys.path.insert(0,str(root/'native/runtime-core'))
import version_proof as v
runtime=Path(sys.argv[1]).resolve();build=sys.argv[2]
import re
if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.+-]{0,80}",build):raise ValueError("invalid public build label")
binding=v.validated_runtime(runtime);desc,_=v.read_source(runtime)
def array(name,data):return "static const unsigned char "+name+"["+str(len(data))+"]={"+",".join("0x%02x"%x for x in data)+"};"
print("#pragma once")
print("#define RUNTIME_BYTES "+str(binding["runtime_bytes"])+"u")
print("#define RUNTIME_EXPORT_COUNT "+str(binding["export_count"])+"u")
print('#define RUNTIME_BUILD_VERSION "'+build+'"')
print('#define RUNTIME_SHA_HEX "'+binding["runtime_sha256"]+'"')
print('#define RUNTIME_SOURCE_BUILD_ID "'+binding["source_build_id"]+'"')
print('#define RUNTIME_EXPORT_INVENTORY_SHA "'+binding["export_inventory_sha256"]+'"')
print("#define RUNTIME_ABI_VERSION "+str(binding["abi_version"])+"u")
print(array("RUNTIME_SHA256",bytes.fromhex(binding["runtime_sha256"])))
print(array("RUNTIME_BUILD_INFO",v.info_record(desc)))
print("static const char* const RUNTIME_EXPORTS[]={"+",".join('"%s"'%n for n in desc["exports"])+"};")
