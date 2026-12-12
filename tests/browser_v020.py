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
 b=p.chromium.launch(headless=True,args=['--no-sandbox','--autoplay-policy=no-user-gesture-required']);c=b.new_context(locale='en-US',accept_downloads=True);page=c.new_page();errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.goto(url);page.wait_for_function("document.querySelector('#savestate').textContent==='Local storage enabled'");assert page.locator('html').get_attribute('lang')=='en';assert page.locator('h1').text_content()=='Make it your player.'
 page.locator('#language').select_option('ja');assert page.locator('h1').text_content()=='自分だけのプレイヤー。';page.reload();assert page.locator('html').get_attribute('lang')=='ja'
 page.locator('#language').select_option('en')
 page.locator('#files').set_input_files('/tmp/'+longname);page.wait_for_function("document.querySelector('#libcount').textContent==='1 FILES'")
 page.locator('#library .item').get_by_role('button',name='＋').click()
 for selector in ['#library .name','#tracks .name']:
  el=page.locator(selector).first;assert el.text_content().endswith(longname);assert el.evaluate('(e)=>e.scrollWidth>e.clientWidth');assert el.evaluate('(e)=>{e.scrollLeft=e.scrollWidth;return e.scrollLeft>0}')
 page.locator('#tracks select').select_option('natural')
 page.wait_for_function("document.querySelector('#savestate').textContent==='Saved locally'")
 page.reload();page.wait_for_function("document.querySelector('#trackcount').textContent==='1 TRACKS'");assert page.locator('#tracks select').input_value()=='natural'
 page.locator('#ab button').nth(0).locator('span').click();assert page.locator('#ab button.on').get_attribute('data-ab')=='original'
 page.locator('#install').click();page.wait_for_function("!document.querySelector('#downloadFwsc').disabled",timeout=60000)
 assert page.locator('#installSummary').text_content().startswith('FM-1_965 · 1 tracks');assert page.locator('#writeFirmware').is_disabled()
 assert page.evaluate('()=>{const b=titleRaster("日本語 初音ミク");return b.length===540&&b.some(v=>v!==0)}')
 assert page.evaluate('()=>{const c=document.createElement("canvas").getContext("2d");c.canvas.width=c.canvas.height=240;const a={index:0,count:1,mode:0,rate:8000,wave:new Uint8Array(32).fill(255),title:titleRaster("日本語"),elapsed:"0:00",duration:"3:25",ratio:0,playing:false};lcdFrame(c,a);let pixel=(x,y)=>Array.from(c.getImageData(x,y,1,1).data).slice(0,3).join(",");let unplayed=pixel(18,89);a.ratio=.5;lcdFrame(c,a);return pixel(18,89)!==unplayed&&pixel(18+31*6,89)===unplayed&&pixel(0,0)==="0,0,0"}')
 with page.expect_download() as d:page.locator('#downloadFwsc').click()
 d.value.save_as('/tmp/senpai-browser-test.fwsc')
 assert pathlib.Path('/tmp/senpai-browser-test.fwsc').stat().st_size>600000
 page.locator('#closeInstall').click();assert not errors,errors
 ja=b.new_context(locale='ja-JP').new_page();ja.goto(url);assert ja.locator('html').get_attribute('lang')=='ja'
 other=b.new_context(locale='fr-FR').new_page();other.goto(url);assert other.locator('html').get_attribute('lang')=='en'
 print('PASS: full filename, extension and horizontal scrolling; compact MDCT browser worker; en/ja/fallback and saved language; IndexedDB reload; A/B label click; actual browser auto-convert and FWSC download; no unconfirmed write')
 b.close()
server.shutdown()
