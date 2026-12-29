"""Run inside the host test container after compiling nothuman-public."""
import copy,json,pathlib,subprocess,tempfile

def main():
    binary='/project/build-host/nothuman-public'
    subprocess.run([binary,'clock'],check=True)
    prefix='https://downloads.wolffsroom.store/v1/download/nothuman/'
    fixture={'schema':1,'slug':'no-im-not-a-human','version':'0.20-bootfix1','downloads':[
        {'type':'vpk','name':'NoNotHuman-Vita-v0.20-ExternalData.vpk','url':prefix+'0.20-bootfix1/NoNotHuman-Vita-v0.20-ExternalData.vpk','sha256':'a'*64,'size':35062529},
        {'type':'data','name':'NotHuman_Data.zip','url':prefix+'0.20/NotHuman_Data.zip','sha256':'b'*64,'size':557960396}]}
    checks=0
    with tempfile.TemporaryDirectory(dir='/project/build-host') as temp:
        path=pathlib.Path(temp)/'manifest.json'
        def parse(value,valid):
            nonlocal checks
            path.write_text(json.dumps(value));p=subprocess.run([binary,str(path)],capture_output=True,text=True)
            assert (p.returncode==0)==valid,p.stdout+p.stderr;checks+=1
        parse(fixture,True)
        clean=copy.deepcopy(fixture);clean['version']='0.20';clean['downloads'][0]['name']='NoNotHuman-Vita-Beta.vpk';clean['downloads'][0]['url']=prefix+'0.20/NoNotHuman-Vita-Beta.vpk';parse(clean,True)
        flipped=copy.deepcopy(fixture);flipped['downloads'].reverse();parse(flipped,True)
        for field,value in [('schema',2),('slug','other-game'),('version',''),('version','too long version with spaces')]:
            bad=copy.deepcopy(fixture);bad[field]=value;parse(bad,False)
        for field,value in [('url','https://example.org/file.vpk'),('url',fixture['downloads'][0]['url']+'?extra=1'),('sha256','bad'),('size',0),('size',1.5),('name','wrong.vpk')]:
            bad=copy.deepcopy(fixture);bad['downloads'][0][field]=value;parse(bad,False)
        bad=copy.deepcopy(fixture);bad['downloads'][1]=bad['downloads'][0];parse(bad,False)
        bad=copy.deepcopy(fixture);bad['downloads'].pop();parse(bad,False)
        for slug,url,kind in [('no-im-not-a-human',fixture['downloads'][0]['url'],0),('no-im-not-a-human',fixture['downloads'][1]['url'],1),('other-game',fixture['downloads'][0]['url'],-1),('no-im-not-a-human','https://github.com/WolffsRoom/NotHumanVita',-1),('no-im-not-a-human',prefix+'../NotHuman_Data.zip',-1),('no-im-not-a-human',prefix+'0.20/NotHuman_Data.zip?x=1',-1)]:
            p=subprocess.run([binary,'link',slug,url],capture_output=True,text=True);assert int(p.stdout)==kind;checks+=1
    print('PASS',checks,'public manifest and native-link cases: current metadata, ordering, origin, hash, size, duplicates and browser-link isolation')

if __name__=='__main__':main()
