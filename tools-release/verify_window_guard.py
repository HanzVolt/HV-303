#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""v2.2.11: the flash page's own loader-window guard, in headless Chrome (nothing real is touched: Web MIDI is a counting stub).
Per page: the window simulation's line, whether FLASH is enabled, and a forced click (FLASH enabled by hand, the image set, the box ticked):
an image past the window must be refused BEFORE MIDI permission is asked; an image inside it must pass the guard and go on to ask.
usage: verify_window_guard.py PAGE.html [...]   prints one JSON line per page"""
import asyncio, json, sys
from playwright.async_api import async_playwright
STUB = "(()=>{ window.__midi_asks = 0; navigator.requestMIDIAccess = async () => { window.__midi_asks++; return {sysexEnabled:true, inputs:new Map(), outputs:new Map(), onstatechange:null}; }; })();"
async def one(b, path):
    pg = await b.new_page(); errs = []
    pg.on('pageerror', lambda e: errs.append(str(e)))
    await pg.add_init_script(STUB); await pg.goto('file://' + path)
    for _ in range(600):
        if '/' in await pg.inner_text('#simsum') or 'failed' in (await pg.inner_text('#status')).lower(): break
        await pg.wait_for_timeout(100)
    await pg.wait_for_timeout(300)
    r = {'page': path.split('/')[-1], 'simsum': await pg.inner_text('#simsum'),
         'window_sim': [x for x in await pg.eval_on_selector_all('#sims li', 'e=>e.map(x=>x.textContent)') if 'loader window' in x],
         'flash_enabled_after_sims': await pg.evaluate("!document.getElementById('flash').disabled"),
         'windowCheck': await pg.evaluate("(() => windowCheck(PKG.logicalImage(decodeEmbedded(document.getElementById('embedded-package').textContent))))()")}
    await pg.evaluate("(() => { image = PKG.logicalImage(decodeEmbedded(document.getElementById('embedded-package').textContent)); document.getElementById('flash').disabled = false; document.getElementById('ack').checked = true; })()")
    await pg.click('#flash'); await pg.wait_for_timeout(500)
    r['forced_click_status'] = (await pg.inner_text('#status')).strip()[:220]
    r['midi_permission_asked'] = await pg.evaluate('window.__midi_asks')
    r['page_errors'] = errs
    await pg.close(); return r
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        for path in sys.argv[1:]: print(json.dumps(await one(b, path)))
        await b.close()
asyncio.run(main())
