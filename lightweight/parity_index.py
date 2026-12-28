"""Review inventory, run from repo root with tinycss2. Keep signoffs in TODO."""
import re,html.parser,subprocess,pathlib,tinycss2 as css
rev="1736dec8cfdff00d40518abcd47a6355c68c74f0"
def git(*args): return subprocess.check_output(["git",*args]).decode("utf8")
out=["# Native parity source review","","Pinned to "+rev+". Each unchecked item needs manual review and same-DPI behavior or rendering evidence. Candidate destinations are search hints. Repeated selectors and nodes on compressed lines are indexed individually. JS excerpts are shortened, follow the link for the full line.","","## Reviewed differences","","- [x] Verified the original lilac bunny has a 26-cell grid with translate(3 1) scale(5) in a 136 × 131 viewport fitted to 134 × 131.","- [ ] Compare 144 × 193 footprint, 138 × 191 wrapper, 23 px top inset, six 20 × 23 buttons with 2 px gaps and nameplate.","- [ ] Verify Dotty Pixels font, shape, drag, resize, hover and timings at 50/75/100/142/150 percent, all themes and monitor edges.","- [ ] Verify reply, compose, history, settings, Brain, Coding, capture and call states against the actual release."]
def row(n,s):
    dest="manual mapping required"
    for pattern,name in [
        ("attach","bridge.cjs attach / windows.cpp dot_request"),
        ("brain|coding|capture|vision|preset|startup|sound","TODO A — missing parity"),
        ("voice|speak|read.aloud|dictat|mic","voice.blood service / windows.cpp"),
        ("shortcut|tray|hotkey","windows.cpp keys / trayProc"),
        ("mascot|bunny|pixel|avatar|fur|eyes","art.blood sprite / windows.cpp clipPet"),
        ("resize|geometry|drag|bounds","main.blood shell / windows.cpp petProc"),
        ("history","main.blood History / history-bridge.cjs"),
        ("panel|reply|bubble|peek|timeout|outside","main.blood draw / native/model reduce"),
        ("setting|theme|font|style|pref","main.blood Settings / platform.blood"),
        ("chat|editor|send|draft","main.blood on / voice.blood service"),
        ("dot-bridge|history-bridge","shared DOM helpers"),
        ("html|css","main.blood draw")]:
        if re.search(pattern,s+" "+path,re.I):dest=name;break
    q=chr(96)
    out.append(f"- [ ] [L{n}](https://github.com/koosoli/Dotty/blob/{rev}/{path}#L{n}) "+q+" ".join(s.split()).replace(q,"'")+q+" → "+dest)
class Nodes(html.parser.HTMLParser):
    def handle_starttag(self,tag,attrs):
        row(self.getpos()[0],tag+" "+" ".join(k+"="+str(v) for k,v in attrs if k in ("id","name","class","viewbox","transform","data-title","type","href")))
def rules(seq):
    for r in seq:
        if r.type not in ("at-rule","qualified-rule"):continue
        name=getattr(r,"at_keyword","")+" "+css.serialize(r.prelude)
        row(r.source_line,name)
        if getattr(r,"at_keyword","") in ("media","keyframes","supports"):rules(css.parse_rule_list(r.content))
        elif r.content:
            for d in css.parse_declaration_list(r.content):
                if d.type=="declaration":row(d.source_line,name+" / "+d.name+"="+css.serialize(d.value))
for path in git("ls-tree","-r","--name-only",rev,"app").splitlines():
    if "/tests/" in path:continue
    out.extend(["","## "+path,""])
    if path.endswith((".ttf",".wasm",".png")):row(1,path);continue
    src=git("show",rev+":"+path)
    if path.endswith(".html"):Nodes().feed(src)
    elif path.endswith(".css"):rules(css.parse_stylesheet(src))
    else:
        for i,line in enumerate(src.splitlines(),1):
            if line.strip():row(i,line.strip()[:95])
            for hit in re.finditer(r"""function\s+\w+|(?:addEventListener|ipcMain\.handle|ipcRenderer\.on|\.on)\s*\(\s*['"][^'"]+""",line):row(i,hit.group())
pathlib.Path("lightweight/PARITY.md").write_bytes(("\n".join(out)+"\n").encode())
print(sum(x.startswith("- [ ]") for x in out),"review items")
