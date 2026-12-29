import pathlib
p=pathlib.Path('.')
prod=(p/'preview-main.cpp').read_text(encoding='utf-8')
f=p/'preview-main-revision-fixture.cpp';s=f.read_text(encoding='utf-8')
start=prod.index(' std::wstring appearance_save_refused()')
end=prod.index(' bool save_appearance(',start)
method=prod[start:end]
anchor=' bool save_appearance('
assert s.count(anchor)==1 and 'appearance_save_refused' not in s
s=s.replace(anchor,method+anchor,1)
a='deny(tr(L"Appearance not saved. Local settings storage is unavailable, full or could not be verified.",L"Darstellung nicht gespeichert. Lokaler Speicher ist voll, nicht verf\\u00fcgbar oder nicht verifiziert."))'
assert s.count(a)==1
s=s.replace(a,'deny(appearance_save_refused())',1)
f.write_text(s,encoding='utf-8',newline='\n')
print('Preserved actual fixture Save capture, exact same production refusal')