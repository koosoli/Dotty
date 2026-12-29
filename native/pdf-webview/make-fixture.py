from pathlib import Path
import sys,shutil
root=Path(__file__).resolve().parents[2];out=Path(sys.argv[1]).resolve();assert out.name.startswith('dotty-pdf-fixture-') and out.parent==root/'dist' and not out.exists();out.mkdir()
shutil.copyfile(root/'app/print.html',out/'print.html');shutil.copyfile(Path(__file__).with_name('oracle.cjs'),out/'oracle.cjs')
texts=["Synthetic multilingual document\n\nSchrödi, ÄÖÜ, café, naïve, 中文、日本語, Ελληνικά.\nA simple row: 1.25, 2.50, 3.75.\nLine break and whitespace.\n    indented note",
"Report: synthetic table\n\nName | Amount | Status\nOne | 12 | OK\nTwo | 42.5 | ready\nThree | -17 | done\n\n"+("Unusually-long-unbroken-token-"*15),
"Multi-page synthetic fixture\n"+"\n".join(f"{i:03d}  A synthetic note with umlauts, 123 and punctuation. This is a safe fixed line." for i in range(110))]
for n,t in enumerate(texts):(out/f'text-{n}.txt').write_text(t,encoding='utf-8',newline='\n')
