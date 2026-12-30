// GTA Reset beside the open page, and the pack that ends and comes back.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert');
const [,,pack,reset]=process.argv;let P;const run=()=>{P=cp.spawn(pack,{stdio:'ignore'})},R=()=>cp.execFileSync(reset).toString();
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');console.log('alone:',R().trim().split('\n').pop());run();
const b=await chromium.launch(),p=await b.newPage({viewport:{width:1540,height:700}}),w=t=>p.waitForTimeout(t),T=s=>p.innerText(s);p.setDefaultTimeout(4000);p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});
await w(500);await p.goto('http://127.0.0.1:9895/');await w(500);await p.click('#go');await w(1500);assert((await T('#state')).includes('Starting'));
fs.writeFileSync('/tmp/fake/game','');let o=R();assert(o.includes('TELL GTA VI is open')&&o.includes('= 1'),o);fs.unlinkSync('/tmp/fake/game');
await w(500);o=R();assert(o.includes('stays open')&&o.trim().endsWith('= 0'),o);await w(1300);assert((await T('#state')).includes('Nothing is running')&&P.exitCode===null);
o=R();assert(o.trim().endsWith('= 0'),o);await w(1200);
await p.click('#t-mods');await p.click('#go');await w(700);P.kill('SIGKILL');await w(4500);assert((await T('#main')).includes('has stopped')&&!(await T('body')).includes('Running'));await p.screenshot({path:'/tmp/lost.png'});
await p.keyboard.press('ArrowDown');run();await w(2200);assert((await T('#state')).includes('Nothing is running'));assert(await p.getAttribute('#t-mods','aria-selected')==='true');
console.log('lost: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,500));P&&P.kill();process.exit(1)})
