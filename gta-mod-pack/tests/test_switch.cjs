// The real programs: a new version from a file on the computer, and back, all in the browser.  After test_update.sh, which builds them.
const {chromium}=require('playwright'),cp=require('child_process'),assert=require('assert'),W='/tmp/e2e/';
(async()=>{cp.execSync('rm -rf '+W+'log');const L=cp.spawn('python3',['-I',__dirname+'/loader.py']);cp.spawn(W+'a');
const b=await chromium.launch(),p=await b.newPage({viewport:{width:1300,height:800}}),w=t=>p.waitForTimeout(t),T=s=>p.innerText(s);p.setDefaultTimeout(8000);p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});
const on=v=>p.waitForFunction(v=>document.getElementById('state').textContent.startsWith(v+' '),v,{timeout:15000});
await p.route('https://**',r=>r.abort());await w(700);await p.goto('http://127.0.0.2:9895/');await on('3.21');await p.click('#t-updates');await w(200);await p.screenshot({path:'/tmp/s1.png'});
await p.setInputFiles('#file','/bin/ls');await w(500);assert((await T('#main')).includes('not a file of GTA 6 Mod Manager'));
await p.setInputFiles('#file',W+'b');await on('3.22');await p.click('#t-updates');await w(200);assert((await T('#main')).includes('Go back to 3.21'));
await p.setInputFiles('#file',W+'c');await on('3.24');await p.click('#t-updates');await p.click('#back');await p.click('#d-yes');await on('3.22');
await p.click('#t-updates');await w(200);assert((await T('#main')).includes('Change to 3.24'));
await p.setInputFiles('#file',W+'broken');await p.waitForFunction(()=>document.body.innerText.includes('Version 3.23 did not start'),null,{timeout:20000});await on('3.22');await p.screenshot({path:'/tmp/s2.png'});
console.log('switch: all ok');await b.close();L.kill();cp.execSync("pkill -f '^/tmp/e2e/' || true");process.exit()})().catch(e=>{console.log(e.stack.slice(0,900));cp.execSync("pkill -f '^/tmp/e2e/|loader.py' || true");process.exit(1)})
