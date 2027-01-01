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
console.log('repo.json offers',p.version);

// GTA Reset has its own source, gta-reset.json, and is built from the pack's own reset: the root GTA Reset.elf must carry
// the SHA-256 of the shared files as they are now, and each change of them gets a new version in gta-reset/versions.txt.
const sha=b=>require('crypto').createHash('sha256').update(b).digest('hex');
const file=f=>fs.readFileSync(path.join(root,f));
const shared=sha(Buffer.concat(['reset.c','reset.h','reset_ps5.c'].map(f=>file('gta-mod-pack/src/'+f))));
const mark=(elf,key)=>{const t=elf.toString('latin1'),at=t.indexOf(key);return at<0?null:t.slice(at+key.length).match(/^[\x20-\x7e]*/)[0]};
const reset=file('GTA Reset.elf'),rv=file('gta-reset/src/main.c').toString().match(/#define VERSION "([^"]+)"/)[1];
const made=file('gta-reset/versions.txt').toString().trim().split('\n').map(l=>l.split(/\s+/));
assert(new Set(made.map(m=>m[0])).size===made.length&&new Set(made.map(m=>m[1])).size===made.length,'gta-reset/versions.txt: one version for each source');
const last=made[made.length-1];
assert.strictEqual(last[0],rv,'gta-reset/versions.txt ends with the version of gta-reset/src/main.c');
assert.strictEqual(last[1],shared,'the shared reset changed: give GTA Reset a new version in gta-reset/src/main.c and gta-reset/versions.txt, rebuild it and commit GTA Reset.elf');
assert.strictEqual(mark(reset,'GTA-RESET-SOURCE='),shared,'GTA Reset.elf was not built from the shared reset as it is now: rebuild it (gta-reset/Makefile) and commit it');
assert.strictEqual(mark(reset,'GTA Reset '),rv,'GTA Reset.elf says it is version '+mark(reset,'GTA Reset '));
const gr=read('gta-reset.json');
assert(gr.name==='GTA Reset'&&gr.payloads.length===1,'gta-reset.json: one payload, named GTA Reset');
const g=gr.payloads[0];
assert.strictEqual(g.id,'gta-reset','the id never changes');
assert.strictEqual(g.name,'GTA Reset');
assert.strictEqual(g.filename,'GTA Reset.elf');
assert.strictEqual(g.version,rv,'gta-reset.json offers '+g.version+', GTA Reset is '+rv);
assert.strictEqual(g.checksum,sha(reset),'gta-reset.json: the checksum of GTA Reset.elf');
assert(/^https:\/\/raw\.githubusercontent\.com\/BrianJr03\/gta6-mod-manager-ps5\/[0-9a-f]{40}\/GTA%20Reset\.elf$/.test(g.url),'a new-name url to one commit');
assert(/^\d{4}-\d{2}-\d{2}$/.test(g.last_update));
// The pack carries the same mark.  Its ELF at the root changes only with a release, so it is checked when it is the version in panel.h.
const pack=file('GTA6 MM.elf'),pv=file('gta-mod-pack/src/panel.h').toString().match(/#define VERSION "([^"]+)"/)[1];
const packMark=mark(pack,'GTA-RESET-SOURCE=');
if(packMark&&mark(pack,'GTA-MOD-PACK-VERSION=')===pv)assert.strictEqual(packMark,shared,'GTA6 MM.elf '+pv+' was built from another reset than GTA Reset.elf: rebuild both');
else console.log('note: GTA6 MM.elf at the root is '+(packMark?'not '+pv:'from before the shared reset mark')+', so its reset is checked at its release');
console.log('all ok: gta-reset.json offers GTA Reset',g.version);
