from playwright.sync_api import sync_playwright
import wave,math,struct,pathlib,threading,http.server,socketserver,os
root=pathlib.Path(__file__).resolve().parents[1]/'docs'; os.chdir(root)
for name,freq,length in [('Test bell',440,2),('Test pulse',660,3)]:
 p=pathlib.Path('/tmp')/(name+'.wav')
 with wave.open(str(p),'wb') as w:
  w.setparams((1,2,16000,0,'NONE','not compressed'));w.writeframes(b''.join(struct.pack('<h',int(13000*math.sin(i*2*math.pi*freq/16000))) for i in range(length*16000)))
server=socketserver.TCPServer(('127.0.0.1',0),http.server.SimpleHTTPRequestHandler);threading.Thread(target=server.serve_forever,daemon=True).start();url=f'http://127.0.0.1:{server.server_address[1]}/'
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox','--autoplay-policy=no-user-gesture-required']);context=b.new_context(viewport={'width':1400,'height':900},accept_downloads=True);page=context.new_page();errors=[];page.on('pageerror',lambda e:errors.append(str(e)))
 page.set_content((root/'index.html').read_text().replace('<script src="codec.js"></script>','<script>'+(root/'codec.js').read_text()+'</script>').replace('<script src="manager.js"></script>','<script>'+(root/'manager.js').read_text()+'</script>'))
 page.wait_for_function("!document.querySelector('#savestate').textContent.includes('準備中')")
 page.locator('#files').set_input_files(['/tmp/Test bell.wav','/tmp/Test pulse.wav']);page.wait_for_function("document.querySelector('#libcount').textContent==='2 FILES'")
 page.locator('#library .item').nth(0).get_by_role('button',name='＋').click();page.locator('#library .item').nth(1).get_by_role('button',name='＋').click();page.locator('#tracks select').nth(0).select_option('tiny');page.locator('#tracks select').nth(1).select_option('high');page.locator('#convert').click();page.wait_for_function("document.querySelector('#notice').textContent.includes('変換完了')",timeout=30000)
 page.locator('#tracks .trackrow').nth(1).get_by_role('button',name='↑').click();assert 'Test pulse' in page.locator('#tracks .name').nth(0).text_content()
 page.locator('#mode button').nth(1).click();assert 'Test pulse' in page.locator('#tracks .name').nth(0).text_content();assert page.locator('#tracks select').nth(0).input_value()=='high';assert page.locator('#mode button.on').text_content()=='Soundboard';assert '変換済' in page.locator('#tracks .sub').nth(0).text_content()
 with page.expect_download() as d:page.locator('#exportbank').click()
 d.value.save_as('/tmp/senpai-browser.spb');page.locator('#pads button').nth(0).click();page.wait_for_function("document.querySelector('#play').textContent==='一時停止'");page.locator('#pads button').nth(0).click();page.wait_for_function("document.querySelector('#play').textContent==='一時停止'");page.locator('#stop').click();assert page.locator('#play').text_content()=='再生';page.screenshot(path='/tmp/senpai-browser-preview.png',full_page=True);assert not errors,errors
 print('PASS browser add, per-track conversion, reorder, export, soundboard retrigger and stop; no page errors')
 # overflow check through a long fixture 50s at High
 with wave.open('/tmp/long.wav','wb') as w:w.setparams((1,2,16000,0,'NONE','not compressed'));w.writeframes(b'\0\0'*16000*50)
 page.locator('#files').set_input_files('/tmp/long.wav');page.wait_for_function("document.querySelector('#libcount').textContent==='3 FILES'");page.locator('#library .item').nth(2).get_by_role('button',name='＋').click();page.locator('#tracks select').nth(2).select_option('high');assert page.locator('#exportbank').is_disabled();assert '超過' in page.locator('#remaining').text_content();print('PASS capacity overflow blocks export')
 b.close()
server.shutdown()
