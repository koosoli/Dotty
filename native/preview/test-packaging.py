"""Pure packaging guard tests; no native host run or real package yet."""
import importlib.util
from pathlib import Path
spec=importlib.util.spec_from_file_location('packer',Path(__file__).with_name('package-preview.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
for name in ['../bad','/abs','a/../../b','C:/x','a\\b','x:ads','a//b','./b','\x00bad']:
 try:m.safe_relative(name)
 except ValueError:pass
 else:raise AssertionError(name)
assert str(m.safe_relative('generated/idle-frame.rgba'))=='generated/idle-frame.rgba'
for data in [b'',b'Electron',b'MZ'+b'\0'*300]:
 try:m.native_pe(data)
 except ValueError:pass
 else:raise AssertionError('malformed/non-native binary accepted')
print('PASS native preview package path and PE guards; actual archive awaits reviewed standalone host')
