// Headless Chrome load of the page from file://. navigator.requestMIDIAccess is replaced by a counting mock BEFORE page
// scripts run, so no real MIDI permission or device can be touched. No clicks are made.
import {spawn} from 'node:child_process';
const page='file://'+process.argv[2];
const ch=spawn('/opt/google/chrome/chrome',['--headless=new','--no-sandbox','--disable-gpu','--remote-debugging-port=9333','--user-data-dir=/tmp/poli-presets-cdp-prof','about:blank'],{stdio:'ignore'});
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
let tabs;for(let i=0;i<50;i++){try{tabs=await (await fetch('http://127.0.0.1:9333/json')).json();if(tabs.length)break;}catch{}await sleep(200);}
const t=tabs.find(x=>x.type==='page');const ws=new WebSocket(t.webSocketDebuggerUrl);await new Promise(r=>ws.onopen=r);
let id=0;const pend=new Map();ws.onmessage=m=>{const d=JSON.parse(m.data);if(d.id&&pend.has(d.id)){pend.get(d.id)(d);pend.delete(d.id);}};
const cmd=(method,params={})=>new Promise(r=>{const i=++id;pend.set(i,r);ws.send(JSON.stringify({id:i,method,params}));});
await cmd('Page.enable');
await cmd('Page.addScriptToEvaluateOnNewDocument',{source:"window.__midiCalls=0;Object.defineProperty(Navigator.prototype,'requestMIDIAccess',{value:function(){window.__midiCalls++;return Promise.reject(new Error('mock: blocked'));},configurable:true});"});
await cmd('Page.navigate',{url:page});
let r;for(let i=0;i<120;i++){await sleep(500);r=await cmd('Runtime.evaluate',{expression:"JSON.stringify({ua:navigator.userAgent,secure:isSecureContext,env:document.getElementById('env').textContent,simsum:document.getElementById('simsum').textContent,status:document.getElementById('status').textContent,sims:[...document.querySelectorAll('#sims li')].map(l=>l.className+' '+l.textContent),flashDisabled:document.getElementById('flash').disabled,flashText:document.getElementById('flash').textContent,midiCalls:window.__midiCalls,serial:'serial' in navigator})",returnByValue:true});const v=JSON.parse(r.result.result.value);if(v.simsum){console.log(JSON.stringify(v,null,1));break;}}
ws.close();ch.kill();process.exit(0);
