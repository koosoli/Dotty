"""Pure pre-package local WebView asset contract. No installed paths, GUI, or profiles.

The native LocalPreviewPort deliberately maps only an exact closed asset tree.
Every local panel uses the same port. Packaging must prove the *ZIP/extracted
layout* against that whitelist, not just the temporary build fixture.
"""
from pathlib import Path,PurePosixPath
from html.parser import HTMLParser
import hashlib,re,stat,zipfile,argparse,json,ast

class ContractError(ValueError): pass

def require(ok,message):
    if not ok: raise ContractError(message)

def read_source(repo,name):
    return (repo/name).read_text(encoding='utf-8-sig')

def source_contract(repo,native_source_root=None):
    native_root=native_source_root or repo/'native/webview2'
    header=read_source(native_root,'local-preview-port.hpp')
    match=re.search(r'local_files\s*\[\s*\]\s*=\s*\{([^}]+)\}',header)
    require(match,'native local_files whitelist missing')
    whitelist=tuple(re.findall(r'L"([^"\\]+)"',match.group(1)))
    require(whitelist and len(set(whitelist))==len(whitelist),'duplicate/empty local whitelist')
    require(all(str(PurePosixPath(n))==n and not PurePosixPath(n).is_absolute() and '..' not in PurePosixPath(n).parts for n in whitelist),'unsafe local whitelist')
    main=read_source(native_root,'preview-main.cpp')
    roots=re.findall(r'local_->open\([^,]+,\s*module_dir_\s*/\s*L"([^"\\]+)"',main)
    require(len(roots)==1,'native local controller asset root changed or ambiguous')
    prefix=roots[0]+'/'
    boundary=read_source(native_root,'local-panel.cpp')
    route=re.search(r'case LocalOp::panel\s*:\s*\{(.*?)case LocalOp::send',boundary,re.S)
    require(route,'LocalBoundary panel validation not found')
    routes=set(re.findall(r'name\s*!=\s*L"([^"\\]+)"',route.group(1)))
    expected={'none','chat','reply','peek','history','settings','brain','coding'}
    require(routes==expected,f'panel route inventory changed: {sorted(routes)}')
    placement=read_source(repo,'native/webview2/preview-placement.hpp')
    logical=re.search(r'inline Size logicalPanel.*?inline Size minimumPanel',placement,re.S)
    require(logical and set(re.findall(r'panel==L"([^"\\]+)"',logical.group(0)))==routes,'logical panel placement no longer matches boundary routes')
    return prefix,whitelist,tuple(sorted(routes-{'none'}))

def validate_mapped_names(names,prefix,whitelist):
    """Use on package result keys *before ZIP write*. Exact native tree."""
    names=list(names)
    require(len(names)==len(set(names)),'duplicate archive member name')
    expected={prefix+n for n in whitelist}
    # Native filesystem permits only root and fonts directory; ZIP files need
    # not contain explicit directory entries. Unknown empty dir is rejected.
    allowed_dirs={prefix}
    for n in whitelist:
        p=PurePosixPath(n)
        for parent in p.parents:
            if str(parent)!='.': allowed_dirs.add(prefix+str(parent)+'/')
    mapped={n for n in names if n.startswith(prefix)}
    unknown=mapped-expected-allowed_dirs;missing=expected-mapped
    require(not unknown and not missing,f'local mapped asset mismatch; missing={sorted(missing)} extra={sorted(unknown)} (all local panel routes blocked)')
    return expected

class References(HTMLParser):
    def __init__(self):super().__init__();self.refs=set();self.ids=set()
    def handle_starttag(self,tag,attrs):
        a=dict(attrs)
        if 'id' in a:self.ids.add(a['id'])
        if tag in ('script','img') and a.get('src'):self.refs.add(a['src'])
        if tag=='link' and a.get('href'):self.refs.add(a['href'])

def validate_ui_bytes(files,prefix,whitelist,routes):
    html=files[prefix+'avatar.html'].decode('utf-8-sig');css=files[prefix+'avatar.css'].decode('utf-8-sig');js=files[prefix+'avatar.js'].decode('utf-8-sig')
    parser=References();parser.feed(html)
    refs=parser.refs|set(re.findall(r'url\(\s*[\"\']?([^\"\')\s]+)[\"\']?\s*\)',css))
    require(refs<=set(whitelist),f'HTML/CSS references missing/unknown mapped assets: {sorted(refs-set(whitelist))}')
    # Every current local route has its original DOM root and the application
    # shares one source-driven panel switch. No claim of live rendering here.
    route_ids={'chat':'chat','reply':'reply-panel','peek':'peek-panel','history':'history-panel','settings':'settings','brain':'brain','coding':'coding'}
    for route in routes:require(route_ids[route] in parser.ids,f'panel root missing: {route}')
    require('document.body.dataset.panel=panel' in js,'original local panel render route missing')
    return sorted(refs)

def sha(b):return hashlib.sha256(b).hexdigest()

def validate_archive(repo,archive,reference_tree=None,native_source_root=None):
    prefix,whitelist,routes=source_contract(repo,native_source_root)
    with zipfile.ZipFile(archive) as z:
        names=z.namelist();expected=validate_mapped_names(names,prefix,whitelist)
        files={}
        for n in expected:
            info=z.getinfo(n);mode=(info.external_attr>>16)&0xffff
            require(not info.is_dir() and not stat.S_ISLNK(mode) and not(info.external_attr&0x400),'mapped asset redirect/directory: '+n)
            require(0<info.file_size<=2*1024*1024,'mapped asset size: '+n)
            files[n]=z.read(info)
        refs=validate_ui_bytes(files,prefix,whitelist,routes)
        manifest=json.loads(z.read('manifest.json'));contents=manifest['contents']
        for n,b in files.items():require(contents.get(n)=={'bytes':len(b),'sha256':sha(b)},'archive asset manifest mismatch: '+n)
        if reference_tree is not None:
            # Only exact whitelisted test-build asset paths, no profile paths.
            for n,b in files.items():
                f=reference_tree/n.removeprefix(prefix);require(f.is_file() and not f.is_symlink() and f.resolve()==f.absolute() and f.stat().st_size==len(b) and sha(f.read_bytes())==sha(b),'package differs from verified build asset: '+n)
    return {'mapped_assets':len(expected),'panel_routes':list(routes),'source_dependencies':refs,'reference_hashes_checked':reference_tree is not None}

def packer_source_contract(repo,native_source_root=None):
    prefix,whitelist,routes=source_contract(repo,native_source_root)
    code=read_source(repo,'native/preview/package-preview.py');tree=ast.parse(code)
    fields={}
    for node in tree.body:
        if isinstance(node,ast.Assign):
            for target in node.targets:
                if isinstance(target,ast.Name) and target.id in ('UI','NONMAPPED'):
                    fields[target.id]=ast.literal_eval(node.value)
    ui=fields.get('UI',());extras=fields.get('NONMAPPED',{})
    require(isinstance(ui,(list,tuple)) and len(ui)==len(whitelist) and set(ui)==set(whitelist),'packer UI list does not equal native source whitelist')
    require(isinstance(extras,dict) and set(extras)=={'fonts/LICENSE.txt','icon.png','print.html'},'explicit ancillary source assets missing')
    require(len(set(extras.values()))==len(extras) and all(isinstance(v,str) and not v.startswith(prefix) for v in extras.values()),'ancillary files are mapped into local WebView')
    require("result['ui-assets/'+name]" in code,'packer mapped prefix implementation changed; review')
    validate_mapped_names([prefix+n for n in ui]+list(extras.values()),prefix,whitelist)
    return {'packer_mapped_assets':len(ui),'ancillary_outside_mapped':extras}

def self_test(repo,native_source_root=None):
    prefix,whitelist,routes=source_contract(repo,native_source_root);exact=[prefix+n for n in whitelist]
    require(validate_mapped_names(exact,prefix,whitelist)==set(exact),'exact package shape refused')
    extras=[prefix+'fonts/LICENSE.txt',prefix+'icon.png',prefix+'print.html']
    # Positive proof includes those necessary ancillary files outside the
    # closed root; any one extra in the mapped tree blocks all seven panels.
    validate_mapped_names(exact+['licenses/DottyPixels-LICENSE.txt','icon.png','print.html'],prefix,whitelist)
    mutations=[exact+extras,*[exact+[v] for v in extras],*[exact[:i]+exact[i+1:] for i in range(len(exact))],exact+[exact[0]],exact+[prefix+'extra/'],exact+[prefix+'Fonts/DottyPixels.ttf']]
    for bad in mutations:
        try:validate_mapped_names(bad,prefix,whitelist)
        except ContractError:pass
        else:raise AssertionError('unsafe/missing package layout admitted')
    files={prefix+n:(repo/'app'/n).read_bytes() for n in whitelist}
    refs=validate_ui_bytes(files,prefix,whitelist,routes)
    return {'self_test_mutations':len(mutations),'mapped_assets':len(whitelist),'panel_routes':list(routes),'source_dependencies':refs}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--repo',required=True,type=Path);p.add_argument('--package',type=Path);p.add_argument('--reference-tree',type=Path);p.add_argument('--expect-invalid',action='store_true');p.add_argument('--native-source-root',type=Path,help='Exact verified candidate source closure under repo/dist');a=p.parse_args();repo=a.repo.resolve()
    native=a.native_source_root.resolve() if a.native_source_root else None
    if native is not None:require(native.is_relative_to((repo/'dist').resolve()) and native!=(repo/'dist').resolve(),'candidate source root must be a specific ignored dist child')
    report=self_test(repo,native)
    report['current_packer']=packer_source_contract(repo,native)
    if a.package:
        try:report['archive']=validate_archive(repo,a.package,a.reference_tree,native)
        except ContractError as e:
            if not a.expect_invalid: raise
            report['expected_rejection']=str(e)
        else:require(not a.expect_invalid,'expected invalid old archive unexpectedly passed')
    print(json.dumps(report,indent=2))
