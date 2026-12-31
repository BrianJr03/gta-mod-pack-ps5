// The Launcher home layout, chosen once in Settings and shown on the TV (127.0.0.1) and a computer (127.0.0.2) alike.
const {chromium}=require('playwright'),fs=require('fs'),cp=require('child_process'),assert=require('assert'),pack=process.argv[2],D=process.env.SHOTS||'/tmp';let P;
(async()=>{fs.rmSync('/tmp/fake',{recursive:true,force:true});fs.mkdirSync('/tmp/fake');P=cp.spawn(pack,{stdio:'ignore'});
const b=await chromium.launch(),TV='http://127.0.0.1:9895/',PC='http://127.0.0.2:9895/',w=t=>new Promise(r=>setTimeout(r,t));
const open=async(u,width,height)=>{const p=await(await b.newContext({viewport:{width,height}})).newPage();p.setDefaultTimeout(4000);p.on('pageerror',e=>{console.log('ERR',e.message);process.exitCode=1});await p.mouse.move(width-40,height-10);await p.goto(u);await w(600);return p};
const f=p=>p.evaluate(()=>document.activeElement.id),H=p=>p.evaluate(()=>history.state),S=p=>p.evaluate(async()=>(await fetch('/state')).json());
const pad=async(p,k)=>{for(const x of k.split(' '))await p.keyboard.press('Arrow'+{U:'Up',D:'Down',L:'Left',R:'Right'}[x]);await w(150)},cross=async p=>{await p.mouse.down();await p.mouse.up();await w(300)};
await w(600);
// Start first is the default; a computer page is open while the TV changes the layout in Settings, with the D-pad
const pc=await open(PC,1300,800),t1=await open(TV,1540,700);let s=await S(t1);
assert(s.layout==='start'&&s.theme==='teal'&&!await pc.$('.tile')&&await pc.$('#detail'),'Start first at first');
assert(await t1.evaluate(()=>document.documentElement.className)==='theme-teal','the theme is a class on <html>');
await t1.focus('#t-settings');await cross(t1);await t1.focus('#l-start');assert(await t1.getAttribute('#l-start','aria-pressed')==='true');
await pad(t1,'R');assert(await f(t1)==='l-launcher',await f(t1));await cross(t1);assert((await S(t1)).layout==='launcher'&&await t1.getAttribute('#l-launcher','aria-pressed')==='true'&&await f(t1)==='l-launcher');
await t1.screenshot({path:D+'/tv-settings.png'});
// the theme: D-pad down to the picker, Cross shows it at once and on the other screen too; then back to Night teal
const bg=p=>p.evaluate(()=>getComputedStyle(document.body).backgroundColor),teal=await bg(t1);
await pad(t1,'D');assert((await f(t1)).startsWith('th-'),await f(t1));await t1.focus('#th-teal');await pad(t1,'R');assert(await f(t1)==='th-neon',await f(t1));await cross(t1);
assert((await S(t1)).theme==='neon'&&(await S(t1)).layout==='launcher'&&await t1.evaluate(()=>document.documentElement.className)==='theme-neon'&&await bg(t1)!==teal&&await f(t1)==='th-neon'&&await t1.getAttribute('#th-neon','aria-pressed')==='true','the theme on the TV');
await w(1500);assert(await pc.evaluate(()=>document.documentElement.className)==='theme-neon'&&await bg(pc)===await bg(t1),'the computer follows the theme');
await pad(t1,'L');await cross(t1);assert((await S(t1)).theme==='teal'&&await bg(t1)===teal,'back to Night teal');
await w(1500);assert(await pc.$('#p-0.tile')&&await pc.$('#m-replay')&&await pc.$('#upd')&&!await pc.$('#detail')&&await pc.$('#custom'),'the computer shows the Launcher too');
assert(await pc.getAttribute('#p-0','aria-pressed')==='true'&&(await pc.textContent('#go'))==='Start Everything');
await pc.screenshot({path:D+'/pc-home.png'});
// the TV opens on "Start <profile>"; Left/Right and Cross pick another tile, and the focus goes back to Start
const tv=await open(TV,1540,700);assert(await f(tv)==='go'&&(await tv.textContent('#go'))==='Start Everything',await f(tv));assert(await tv.$('#p-1.tile')&&await tv.$('#save.tile')&&!await tv.$('#detail')&&!await tv.$('#m-replay'));
assert((await tv.textContent('.strip')).includes('Nothing has run'));
console.log('needs scrolling, Launcher on the TV:',await tv.evaluate(()=>document.documentElement.scrollHeight-innerHeight));await tv.screenshot({path:D+'/tv-home.png'});
await pad(tv,'R');assert(await f(tv)==='p-1',await f(tv));await cross(tv);s=await S(tv);
assert(await f(tv)==='go'&&(await tv.textContent('#go'))==='Start Only Replay and Sliders'&&s.on.join()==='replay,sliders,shortcuts'&&await tv.getAttribute('#p-1','aria-pressed')==='true',await f(tv));
await pad(tv,'L');assert(await f(tv)==='p-0');await pad(tv,'R R');assert(await f(tv)==='save',await f(tv));
await w(1500);assert(await pc.getAttribute('#p-1','aria-pressed')==='true','the computer follows the pick');
// Customize mods: the list of Start first, then L1 ends a dialog, Change order, Customize, and only then leaves
await tv.focus('#custom');await cross(tv);assert(await f(tv)==='custom'&&(await tv.textContent('#custom'))==='Back to profiles'&&await tv.$('#detail')&&await tv.$('#m-replay')&&await H(tv)===1,await f(tv));
await tv.screenshot({path:D+'/tv-customize.png'});
await pad(tv,'D');assert(await f(tv)==='m-tuner',await f(tv));await cross(tv);assert((await S(tv)).on.includes('tuner'),'a switch in Customize');
await tv.focus('#order');await cross(tv);assert(await f(tv)==='d-no');await pad(tv,'L');await cross(tv);assert(await tv.$('#up-vimod'),'Change order');
await tv.focus('#add');await cross(tv);assert(await tv.$('.veil'));
await tv.goBack();await w(300);assert(!await tv.$('.veil')&&await tv.$('#up-vimod'),'L1 closes the box first');
await tv.goBack();await w(300);assert(!await tv.$('#up-vimod')&&await tv.$('#detail'),'then ends Change order');
await tv.goBack();await w(300);assert(await tv.$('.tile')&&!await tv.$('#detail')&&await f(tv)==='custom'&&await H(tv)===null,'then ends Customize: '+await f(tv));
await tv.focus('#custom');await cross(tv);await tv.keyboard.press('Escape');await w(200);assert(await tv.$('.tile')&&await H(tv)===null,'Escape ends Customize');
await tv.focus('#custom');await cross(tv);await tv.focus('#custom');await cross(tv);await w(200);assert(await tv.$('.tile')&&await H(tv)===null,'so does Back to profiles');
await tv.goBack();await w(300);assert(tv.url()!==TV,'and L1 at home leaves');
// the computer: Customize, then back to Start first, which the TV follows
await pc.mouse.move(5,5);await pc.mouse.move(300,300);await pc.click('#custom');await w(200);assert(await pc.$('#detail')&&await pc.$('#del')===null);await pc.screenshot({path:D+'/pc-customize.png'});
await pc.click('#t-settings');await w(200);assert(!await pc.$('#detail'));await pc.screenshot({path:D+'/pc-settings.png'});
await pc.click('#l-start');await w(300);assert((await S(pc)).layout==='start');
await w(1500);assert(!await t1.$('.tile')&&await t1.getAttribute('#l-start','aria-pressed')==='true','the TV follows');await t1.focus('#t-mods');await cross(t1);assert(await t1.$('#detail')&&!await t1.$('.tile')&&(await t1.textContent('#go')).startsWith('Start 4 mods'),await t1.textContent('#go'));
console.log('launcher: all ok');P.kill();await b.close()})().catch(e=>{console.log(e.stack.slice(0,900));P&&P.kill();process.exit(1)})
