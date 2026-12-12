from playwright.sync_api import sync_playwright
import os,pathlib,threading,http.server,socketserver,wave,struct,math,time
root=pathlib.Path(__file__).resolve().parents[1]/'docs'
class Handler(http.server.SimpleHTTPRequestHandler):
 def __init__(self,*a,**k):super().__init__(*a,directory=str(root),**k)
server=socketserver.TCPServer(('127.0.0.1',0),Handler);threading.Thread(target=server.serve_forever,daemon=True).start();url=f'http://127.0.0.1:{server.server_address[1]}/'
longname='日本語 初音ミク SENPAI PLAYER '+('Long filename audio test segment ' * 5)+'.wav'
with wave.open('/tmp/'+longname,'wb') as w:
 w.setparams((1,2,16000,0,'NONE','not compressed'));w.writeframes(b''.join(struct.pack('<h',int(13000*math.sin(i*2*math.pi*443/16000))) for i in range(16000)))
with sync_playwright() as p:
 b=p.chromium.launch(headless=True,args=['--no-sandbox','--autoplay-policy=no-user-gesture-required']);c=b.new_context(locale='en-US',accept_downloads=True);page=c.new_page();errors=[];page.on('pageerror',lambda e:(errors.append(str(e)),print('Browser page error:',e,flush=True)))
 page.goto(url);page.wait_for_function("document.querySelector('#savestate').textContent==='Local storage enabled'");assert page.locator('html').get_attribute('lang')=='en';assert page.locator('h1').text_content()=='Make it your player.'
 assert page.get_by_text('Tested on physical hardware, including updates and recovery. Do not unplug USB during writing.',exact=True).is_visible()
 assert 'Independent FM-1 music player and soundboard.' in page.locator('footer').inner_text()
 page.locator('#language').select_option('ja');assert page.get_by_text('実機での動作・更新・復旧試験済み。書き込み中はUSBを抜かないでください。',exact=True).is_visible();assert page.locator('h1').text_content()=='自分だけのプレイヤー。';page.reload();assert page.locator('html').get_attribute('lang')=='ja'
 page.locator('#language').select_option('en')
 page.locator('#files').set_input_files('/tmp/'+longname);page.wait_for_function("document.querySelector('#libcount').textContent==='1 FILES'")
 page.locator('#library .item').get_by_role('button',name='＋').click()
 assert page.locator('#tracks select').input_value()=='music'
 import shutil
 shutil.copyfile('/tmp/'+longname,'/tmp/Second demo.wav')
 page.locator('#files').set_input_files('/tmp/Second demo.wav');page.wait_for_function("document.querySelector('#libcount').textContent==='2 FILES'")
 page.locator('#library .item').nth(1).get_by_role('button',name='＋').click()
 assert page.locator('#tracks .trackrow').nth(1).evaluate("(e)=>e.classList.contains('selected')")
 page.locator('#tracks .trackrow').nth(0).locator('.drag').click()
 assert page.locator('#tracks .trackrow').nth(0).evaluate("(e)=>e.classList.contains('selected')")
 page.locator('#tracks .trackrow').nth(1).locator('select').select_option('natural')
 assert page.locator('#tracks .trackrow').nth(0).evaluate("(e)=>e.classList.contains('selected')")
 page.locator('#tracks .trackrow').nth(1).get_by_role('button',name='Remove').click()
 assert page.locator('#tracks select').input_value()=='music'
 for selector in ['#library .name','#tracks .name']:
  el=page.locator(selector).first;assert el.text_content().endswith(longname);assert el.evaluate('(e)=>e.scrollWidth>e.clientWidth');assert el.evaluate('(e)=>{e.scrollLeft=e.scrollWidth;return e.scrollLeft>0}')
 page.locator('#tracks select').select_option('natural')
 page.locator('#tracks').get_by_role('button',name='Details').click();page.locator('#qualityCodec').select_option('5');page.locator('#qualityRate').select_option('10000');page.locator('#qualityBudget').select_option('19');page.locator('#qualityCutoff').fill('3000');page.locator('#qualityListen').click();page.wait_for_function('detailIsPlaying',timeout=60000);page.locator('#qualityStop').click();page.locator('#qualityOriginal').click();page.wait_for_function('detailIsPlaying');page.locator('#qualityApply').click();assert page.evaluate('()=>settings(cur()).rate===10000&&settings(cur()).codec===5&&settings(cur()).cutoff===3000')
 page.wait_for_function("document.querySelector('#savestate').textContent==='Saved locally'")
 page.reload();page.wait_for_function("document.querySelector('#trackcount').textContent==='1 TRACKS'");assert page.locator('#tracks select').input_value()=='natural';assert page.evaluate('()=>settings(cur()).rate===10000')
 page.locator('#ab button').nth(0).locator('span').click();assert page.locator('#ab button.on').get_attribute('data-ab')=='original'
 page.locator('#repeatPreview').click();assert page.locator('#repeatPreview').text_content()=='REPEAT';page.locator('#install').click();page.wait_for_function("!document.querySelector('#downloadFwsc').disabled",timeout=60000)
 assert page.locator('#installSummary').text_content().startswith('FM-1_114514 · 1 tracks');assert page.locator('#writeFirmware').is_disabled()
 assert page.get_by_text('Updates and recovery tested on physical hardware. Back up before writing and do not unplug USB during the update.',exact=True).is_visible()
 assert 'writing experimental firmware' not in page.locator('#installDialog').inner_text()
 assert page.evaluate('()=>{const b=titleRaster("日本語 初音ミク");const w=new DataView(b.buffer).getUint16(0,true);return b.length===2+12*w&&b.slice(2).some(v=>v!==0)&&b.slice(2).some(v=>v!==0&&v!==255)}')
 assert page.evaluate('()=>{const c=document.querySelector("#lcd").getContext("2d");const p=(x,y)=>Array.from(c.getImageData(x,y,1,1).data).slice(0,3).join(",");return p(0,0)==="20,23,27"&&p(14,45)==="34,39,46"&&p(14,196)==="56,64,70"}')
 assert page.evaluate('()=>{const w=titleWidth("日本語"+ " long title".repeat(30));return w>210&&titleOffset(w,0)===0&&titleOffset(w,1040)===1&&titleOffset(w,1000+(w+36)*40)===0&&titleOffset(100,5000)===0}')
 page.evaluate('()=>{marqueeStart=performance.now()-1500;draw()}')
 assert page.evaluate('()=>getComputedStyle(document.querySelector("#lcd")).imageRendering==="auto"')
 with page.expect_download() as d:page.locator('#downloadFwsc').click()
 assert d.value.suggested_filename=='SENPAI-PLAYER-v1.1.4.fwsc'
 d.value.save_as('/tmp/senpai-browser-test.fwsc')
 assert pathlib.Path('/tmp/senpai-browser-test.fwsc').stat().st_size>600000
 page.locator('#closeInstall').click();assert page.evaluate('()=>cache.has(key(cur()))');page.wait_for_function("document.querySelector('#savestate').textContent==='Saved locally'")
 page.evaluate('''async()=>{const d=await readDB();d.cache=d.cache.map(([k,v])=>[cur().id+':old-engine:balanced',v]);await new Promise((r,j)=>{const t=db.transaction('projects','readwrite');t.objectStore('projects').put(d,'current');t.oncomplete=r;t.onerror=j;});}''');page.reload();page.wait_for_function('typeof cur==="function"&&cur()&&cache.has(key(cur()))&&!busy',timeout=60000);assert page.evaluate('()=>[...cache.keys()].every(k=>k.includes(S.ENGINE_REV))');assert not errors,errors
 ja=b.new_context(locale='ja-JP').new_page();ja.goto(url);assert ja.locator('html').get_attribute('lang')=='ja'
 other=b.new_context(locale='fr-FR').new_page();other.goto(url);assert other.locator('html').get_attribute('lang')=='en'
 print('PASS: full filename, extension and horizontal scrolling; compact MDCT browser worker; en/ja/fallback and saved language; IndexedDB reload; A/B label click; actual browser auto-convert and FWSC download; no unconfirmed write')
 b.close()
server.shutdown()
