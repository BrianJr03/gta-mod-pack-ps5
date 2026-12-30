// repo.json (Payload Manager's source) offers the newest versions.json entry: same version, hash and commit.
const fs=require('fs'),path=require('path'),assert=require('assert');
const root=path.join(__dirname,'..','..'),read=f=>JSON.parse(fs.readFileSync(path.join(root,f),'utf8'));
const repo=read('repo.json'),list=read('versions.json').versions;
const num=v=>v.split('.').map(Number),newer=(a,b)=>{const x=num(a),y=num(b);for(let i=0;i<Math.max(x.length,y.length);i++){if((x[i]||0)!==(y[i]||0))return (x[i]||0)>(y[i]||0)}return false};
const top=list.reduce((a,b)=>newer(b.version,a.version)?b:a);
assert(repo.name==='GTA 6 Mod Manager'&&repo.payloads.length===1,'one payload, named GTA 6 Mod Manager');
const p=repo.payloads[0];
assert.strictEqual(p.id,'gta6-mod-manager','the id never changes: Autoload and Favorites keep it');
assert.strictEqual(p.name,'GTA 6 Mod Manager');
// 3.24 and older know themselves only as "mod pack": they must keep the old file name.
assert.strictEqual(p.filename,newer(p.version,'3.24')?'GTA6 MM.elf':'GTA Mod Pack.elf','file name for '+p.version);
assert.strictEqual(p.version,top.version,'repo.json offers '+p.version+', versions.json has '+top.version);
assert.strictEqual(p.checksum,top.sha256);
const at=u=>u.replace(/^https:\/\/raw\.githubusercontent\.com\/BrianJr03\/gta6-mod-(pack|manager)-ps5\//,'');
assert.strictEqual(at(p.url),at(top.url),'same commit and file as versions.json');
assert(p.url.startsWith('https://raw.githubusercontent.com/BrianJr03/gta6-mod-manager-ps5/'),'the new name, so Payload Manager needs no redirect');
assert(/^\d{4}-\d{2}-\d{2}$/.test(p.last_update));
console.log('all ok: repo.json offers',p.version);
