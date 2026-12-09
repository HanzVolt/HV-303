#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Offline checks of the streamlined HV-303 flash pages (nothing real is touched: Web MIDI is replaced by a mock device
BEFORE the page scripts run). Per board: load, count the 23 in-page simulations, then drive the whole flow with a mock FM-1 /
SMK that follows the update protocol (app -> stage 1 reads -> loader -> full image reads -> reboot as the new identity),
compare every byte the page serves with the .fwsc's logical image, and screenshot initial / ready / flashing / done.
usage: HV_RELEASE=release HV_V=v2.1 HV_D=YYYYMMDD verify_flash_pages.py   (v2.1: paths from the environment; the TCM-18 v2.0 original is in /workspace/hv303-v2)"""
import asyncio, base64, hashlib, json, re, sys
from pathlib import Path
from playwright.async_api import async_playwright
import os
R = Path(os.environ.get('HV_RELEASE', str(Path(__file__).resolve().parent.parent / 'release')))
V = os.environ.get('HV_V', 'v2.1'); VS = os.environ.get('HV_VS', V); D = os.environ.get('HV_D', ''); SH = R / 'flash-shots'; SH.mkdir(exist_ok=True)
BOARDS = {
 'fm1': dict(page=R/f'fm1/HV-303-Flash-FM1-3030-{V}.html', old=R/f'fm1/TB303-Flash-FM1-3030-{V}-{D}.html', fwsc=R/f'fm1/TB303-FM1-3030-{V}-{D}.fwsc',
             port='FM-1', pre='FM-1_015', ident='FM-1_3030', loader='ota-FM-1_900'),
 'smk37': dict(page=R/f'smk37/HV-303-Flash-SMK37-Elite-3030-{VS}.html', old=R/f'smk37/TB303-Flash-SMK37-Elite-3030-{VS}-{D}.html', fwsc=R/f'smk37/TB303-SMK37-Elite-3030-{VS}-{D}.fwsc',
             port='SMK-37 Elite', pre='SMK-37 Elite_900', ident='SMK-37 Elite_3030', loader='ota-FM-1_900'),
}
def logical(fwsc):   # same as PKG.logicalImage in the page
    BL, BLK, KEEP = 20, 0x30, 0x2F
    out = bytearray()
    for i in range(BL): out += fwsc[i*BLK:i*BLK+KEEP]
    return bytes(out + fwsc[BL*BLK:])
MOCK = r'''
(()=>{
 const IMG = Uint8Array.from(atob("@@IMG@@"), c=>c.charCodeAt(0));
 const ident=%(ident)s, pre=%(pre)s, loader=%(loader)s, NAME=%(port)s;
 const M = window.__mock = {phase:'app', requests:0, served:0, bad:0, finishE:false, finishF:false, upgrades:0, log:[]};
 function pack7(d){const o=[];let a=0,n=0;for(const b of d){a|=b<<n;n+=8;while(n>=7){o.push(a&127);a>>>=7;n-=7;}}if(n)o.push(a&127);return o;}
 function unpack7(s){const o=[];let a=0,n=0;for(const b of s){a|=(b&127)<<n;n+=7;while(n>=8){o.push(a&255);a>>>=8;n-=8;}}return o;}
 const idFrame = t => { const d=[0,0x59,0x11,0,0,0]; for(let i=0;i<27;i++) d.push(i<t.length? t.charCodeAt(i):0); d.push(0); return Uint8Array.from([0xF0,...pack7(d),0xF7]); };
 const reqFrame = (addr,len) => { const b=[0,0x59,0x30,0,0,0,0, addr&255,(addr>>>8)&255,(addr>>>16)&255,(addr>>>24)&255, len&255,len>>8,0]; let s=0; for(let i=6;i<14;i++) s+=b[i]; b.push(~s&255); return Uint8Array.from([0xF0,...pack7(b),0xF7]); };
 const input = {id:'in1',name:NAME,state:'connected',type:'input',manufacturer:'mock',onmidimessage:null,open:async()=>input,close:async()=>input};
 const emit = f => setTimeout(()=>{ if(input.onmidimessage) input.onmidimessage({data:f}); },0);
 let queue=[], pending=null, finish=null;
 function nextReq(){ if(!queue.length) return; pending=queue.shift(); M.requests++; emit(reqFrame(pending[0],pending[1])); }
 function startReads(list, fin){ queue=list.slice(); finish=fin; nextReq(); }
 const output = {id:'out1',name:NAME,state:'connected',type:'output',manufacturer:'mock',open:async()=>output,close:async()=>output,
  send(d){ const a=Array.from(d);
   if(a.length===10 && a[1]===0 && a[2]===0x32 && a[3]===0x45){ // handshake query
     emit(idFrame(M.phase==='app'?pre:M.phase==='loader'?loader:ident)); return; }
   if(a.length===6 && a[1]===0x22 && a[2]===0x24 && a[3]===0x35 && a[4]===0x7F){ // UPGRADE
     M.upgrades++;
     if(M.phase==='app'){ M.phase='stage1'; const l=[]; for(let i=0;i<16;i++) l.push([i*512,512]); l.push([0xE0000000,0]); startReads(l,()=>{M.finishE=true; setTimeout(()=>{M.phase='loader';},500);}); }
     else if(M.phase==='loader'){ M.phase='stage2'; const l=[]; for(let o=0;o<IMG.length;o+=512) l.push([o,Math.min(512,IMG.length-o)]); l.push([0xF0000000,0]); startReads(l,()=>{M.finishF=true; setTimeout(()=>{M.phase='back';},500);}); }
     return; }
   // a reply to our read request: F0 <packed body> F7
   if(a[0]===0xF0 && pending){ const u=unpack7(a.slice(1,-1)); if(u[2]===0x30){
      const [addr,len]=pending; const data=u.slice(14,-1); const text=String.fromCharCode(...data.slice(0,7));
      if(addr===0xE0000000||addr===0xF0000000){ if(text!=='success') M.bad++; }
      else { M.served++; let ok=data.length===len; if(ok) for(let i=0;i<len;i++) if(data[i]!==IMG[addr+i]){ok=false;break;} if(!ok) M.bad++; }
      const wasLast=!queue.length; pending=null;
      if(wasLast){ const f=finish; finish=null; if(f) f(); } else nextReq(); } }
  }};
 navigator.requestMIDIAccess = async () => ({sysexEnabled:true, inputs:new Map([['in1',input]]), outputs:new Map([['out1',output]]), onstatechange:null});
})();
'''
async def until(pg, fn, timeout=120):
    """poll a page function with evaluate (wait_for_function would eval a string, which the page's CSP forbids)"""
    for _ in range(int(timeout*10)):
        if await pg.evaluate(fn): return
        await pg.wait_for_timeout(100)
    raise TimeoutError(fn)
async def shot(pg, key, name):
    """desktop viewport 1280x800 from the top, and the whole page"""
    await pg.evaluate("() => window.scrollTo(0, 0)"); await pg.wait_for_timeout(150)
    await pg.screenshot(path=str(SH/f'{key}-{name}.png'))
    await pg.screenshot(path=str(SH/f'{key}-{name}-fullpage.png'), full_page=True)
async def run(b, key, c):
    res = {}
    pg = await b.new_page(viewport={'width':1280,'height':800})
    errs = []
    pg.on('console', lambda m: errs.append(m.type+': '+m.text) if m.type in ('error','warning') else None)
    pg.on('pageerror', lambda e: errs.append('pageerror: '+str(e)))
    img = logical(c['fwsc'].read_bytes())
    mock = MOCK.replace('@@IMG@@', base64.b64encode(img).decode()) % dict(ident=json.dumps(c['ident']), pre=json.dumps(c['pre']), loader=json.dumps(c['loader']), port=json.dumps(c['port'])) if False else None
    js = MOCK.replace('@@IMG@@', base64.b64encode(img).decode())
    for k, v in dict(ident=c['ident'], pre=c['pre'], loader=c['loader'], port=c['port']).items(): js = js.replace('%('+k+')s', json.dumps(v))
    await pg.add_init_script(js)
    await pg.goto('file://'+str(c['page']))
    await until(pg, "() => document.getElementById('simsum').textContent.includes('/')")
    await until(pg, "() => !document.getElementById('flash').disabled", 60)
    res['simsum'] = await pg.inner_text('#simsum')
    res['sims'] = await pg.eval_on_selector_all('#sims li', 'e=>e.map(x=>x.className+" "+x.textContent)')
    res['status0'] = await pg.inner_text('#status'); res['env'] = await pg.inner_text('#env')
    res['flash_btn0'] = await pg.inner_text('#flash')
    await pg.wait_for_timeout(400)
    await shot(pg, key, '01-initial')
    # click without the box ticked: refused, nothing sent (own page, so the log of the main run stays clean)
    pg2 = await b.new_page(viewport={'width':1280,'height':800}); await pg2.add_init_script(js); await pg2.goto('file://'+str(c['page']))
    await until(pg2, "() => !document.getElementById('flash').disabled", 60)
    await pg2.click('#flash'); await pg2.wait_for_timeout(300)
    res['no_ack_status'] = await pg2.inner_text('#log'); res['upgrades_after_no_ack'] = await pg2.evaluate('window.__mock.upgrades'); res['no_ack_target_hidden'] = await pg2.evaluate("document.getElementById('target-label').hidden")
    await pg2.close()
    await pg.check('#ack'); await pg.click('#flash'); await pg.wait_for_timeout(500)
    res['ready_status'] = await pg.inner_text('#status'); res['ready_btn'] = await pg.inner_text('#flash')
    res['target_visible'] = await pg.evaluate("!document.getElementById('target-label').hidden")
    res['target_options'] = await pg.eval_on_selector_all('#target option', 'e=>e.map(x=>x.textContent)')
    res['upgrades_before_confirm'] = await pg.evaluate('window.__mock.upgrades')
    await shot(pg, key, '02-ready')
    await pg.click('#flash')
    await until(pg, "() => (document.getElementById('status').textContent.match(/Device-controlled writing: (\\d+)/)||[0,0])[1]>=450", 120)
    await pg.wait_for_timeout(200)
    res['flashing_status'] = await pg.inner_text('#status'); res['flashing_btn_disabled'] = await pg.evaluate("document.getElementById('flash').disabled")
    res['flashing_progress_indeterminate'] = await pg.evaluate("!document.getElementById('progress').hasAttribute('value')")
    res['spinner_shown'] = await pg.evaluate("(()=>{const w=document.getElementById('trefoil-wrap');return w?!w.hidden&&getComputedStyle(w).display!=='none':null})()")
    await shot(pg, key, '03-flashing')
    await until(pg, "() => /COMPLETED|STOPPED/.test(document.getElementById('flash').textContent)", 240)
    await pg.wait_for_timeout(300)
    res['done_status'] = await pg.inner_text('#status'); res['done_btn'] = await pg.inner_text('#flash')
    res['done_progress_value'] = await pg.evaluate("document.getElementById('progress').value")
    res['log_tail'] = (await pg.inner_text('#log')).strip().split('\n')[-4:]
    res['mock'] = await pg.evaluate('(({phase,requests,served,bad,finishE,finishF,upgrades})=>({phase,requests,served,bad,finishE,finishF,upgrades}))(window.__mock)')
    res['image_bytes'] = len(img); res['expected_chunks'] = (len(img)+511)//512
    await shot(pg, key, '04-done')
    await pg.evaluate("document.getElementById('hv-details').open=true"); await pg.wait_for_timeout(400)
    await pg.screenshot(path=str(SH/f'{key}-05-details-open.png'), full_page=True)
    res['console'] = errs
    await pg.close(); return res
async def main():
    out = {}
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        for key, c in BOARDS.items():
            out[key] = await run(b, key, c)
        await b.close()
    json.dump(out, open(R/'logs/flashpage-flow-mock.json', 'w'), indent=1)
    for k, r in out.items():
        print(k, r['simsum'], '| ready:', r['ready_btn'], '| flashing:', r['flashing_status'][:60], '| done:', r['done_btn'], '|', r['done_status'][:70])
        print('  mock', r['mock'], 'expected chunks', r['expected_chunks'], 'console', r['console'])
asyncio.run(main())
