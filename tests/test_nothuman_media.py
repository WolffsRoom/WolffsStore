"""Host transaction tests. Synthetic files only; no game access credential."""
import hashlib,pathlib,shutil,subprocess,tempfile
def main():
    base=pathlib.Path('/project/build-host');base.mkdir(exist_ok=True)
    binary=base/'media-test'
    def manifest(package,files):
        body=''.join(f'{hashlib.sha256(value).hexdigest()}\t{len(value)}\t{path}\n' for path,value in sorted(files.items())).encode()
        identity=hashlib.sha256(body).hexdigest()
        (package/'data-manifest.tsv').write_bytes(f'NH_DATA_V1\t{identity}\t{len(files)}\n'.encode()+body)
        return identity
    def put(root,path,data):
        p=root/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
    def run(package,root,ok,space=None):
        result=subprocess.run([str(binary),'install',str(package),str(root),str(2**64-1 if space is None else space),'0','0'],capture_output=True,text=True)
        assert (result.returncode==0)==ok,result.stdout+result.stderr
    checks=0
    with tempfile.TemporaryDirectory(prefix='nh-data-tests-',dir=base) as directory:
        home=pathlib.Path(directory);package=home/'pkg';root=home/'data';package.mkdir();root.mkdir()
        old={'Media/a.txt':b'old A','Media/folder/b.bin':b'unchanged'*200}
        manifest(package,old);run(package,root,False);checks+=1
        for path,data in old.items():put(package,path,data)
        put(root,'UserMods/keep.txt',b'private user mod')
        run(package,root,True);assert all((root/p).read_bytes()==v for p,v in old.items());checks+=1
        for path in old:(package/path).unlink()
        run(package,root,True);checks+=1
        new={**old,'Media/a.txt':b'new A','Media/c.txt':b'new C'};identity=manifest(package,new)
        put(package,'updates/Media/a.txt',b'bad A');put(package,'updates/Media/c.txt',new['Media/c.txt'])
        run(package,root,False);assert(root/'Media/a.txt').read_bytes()==old['Media/a.txt'];assert not(root/'Media/c.txt').exists();checks+=1
        put(package,'updates/Media/a.txt',new['Media/a.txt'])
        run(package,root,False,0);assert(root/'Media/a.txt').read_bytes()==old['Media/a.txt'];checks+=1
        run(package,root,True);assert all((root/p).read_bytes()==v for p,v in new.items());assert(root/'UserMods/keep.txt').read_bytes()==b'private user mod';checks+=1
        interrupted={**new,'Media/a.txt':b'next AA'};identity=manifest(package,interrupted)
        put(root,f'.pending/{identity}/Media/a.txt',interrupted['Media/a.txt'])
        backup=root/f'.previous/{identity}/Media/a.txt';backup.parent.mkdir(parents=True,exist_ok=True);(root/'Media/a.txt').rename(backup)
        (package/'updates/Media/a.txt').unlink()
        run(package,root,True);assert(root/'Media/a.txt').read_bytes()==interrupted['Media/a.txt'];checks+=1
        manifest(package,{'Media/../escape':b'x'});run(package,root,False);assert not(home/'escape').exists();checks+=1
        manifest(package,interrupted);contents=(package/'data-manifest.tsv').read_bytes();(package/'data-manifest.tsv').write_bytes(contents.replace(b'NH_DATA_V1',b'NH_DATA_V2'));run(package,root,False);checks+=1
    print(f'PASS {checks} data installation scenarios: missing data, legacy migration, warm restart, corrupt update, low space, delta, recovery, traversal, manifest version')
    
    # The data archive identity remains stable while VPK deltas replace files.
    with tempfile.TemporaryDirectory(prefix='nh-ready-tests-',dir=base) as directory:
        home=pathlib.Path(directory);package=home/'pkg';root=home/'data';package.mkdir();root.mkdir()
        files={'Media/a.bin':b'first version','Media/folder/b.bin':b'second'}
        manifest(package,files)
        for path,value in files.items():put(package,path,value)
        def op(*args,ok=True):
            result=subprocess.run([str(binary),*map(str,args)],capture_output=True,text=True)
            assert (result.returncode==0)==ok,result.stdout+result.stderr
        op('ready',root,'a'*64,ok=False)
        op('install',package,root,2**64-1,1,0)
        assert all(not (package/name).exists() for name in files)
        op('record',package,root,'a'*64);op('ready',root,'a'*64)
        # A newer VPK delta can change file sizes without forcing a baseline download.
        put(root,'Media/a.bin',b'changed by a cumulative VPK delta - a different length')
        op('ready',root,'a'*64)
        op('ready',root,'b'*64,ok=False)
        (root/'Media/folder/b.bin').unlink();op('ready',root,'a'*64,ok=False)
        put(root,'Media/folder/b.bin',b'second')
        (root/'.wolffs-store-files.tsv').write_bytes(b'truncated')
        op('ready',root,'a'*64,ok=False)
        before=(root/'Media/a.bin').read_bytes()
        op('install',package,root,2**64-1,0,1,ok=False)
        assert (root/'Media/a.bin').read_bytes()==before
    print('PASS baseline cache: missing marker, verified move, valid baseline, VPK size changes, changed archive, missing file, truncated index and cancellation')

if __name__ == "__main__":main()
