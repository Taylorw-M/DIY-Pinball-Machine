from playwright.sync_api import sync_playwright
from pathlib import Path
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=__import__('os').environ.get('CHROMIUM'),args=['--no-sandbox','--disable-gpu'])
 t=b.new_page(viewport={'width':800,'height':900},has_touch=True)
 errs=[]
 t.on("pageerror",lambda e:errs.append(str(e)))
 t.add_init_script("""const draw=CanvasRenderingContext2D.prototype.fillText;
 window.words=[];CanvasRenderingContext2D.prototype.fillText=function(s,...args){if(s==='SCORE')words=[];if(s.startsWith('RUNS'))window.hasRuns=true;words.push(s);return draw.call(this,s,...args)}""")
 t.goto(Path('preview/pinball.html').resolve().as_uri())
 def check(s):
  t.wait_for_timeout(110)
  assert not errs,errs
  assert any(s in word for word in t.evaluate('words'))
 def tap(x,y):
  r=t.locator('canvas').bounding_box()
  t.touchscreen.tap(r['x']+x*r['width']/480,r['y']+y*r['height']/800)
 check('START GAME')
 tap(235,550);check('MEDIUM')
 tap(235,490);check('HIGH')
 tap(235,490);check('LOW')
 tap(235,490);check('MEDIUM')
 tap(235,490);check('HIGH')
 tap(235,550);check('START GAME')
 tap(235,485);check('LAUNCH')
 t.keyboard.down('ArrowLeft');t.keyboard.down('ArrowRight');check('LAUNCH')
 t.keyboard.up('ArrowLeft');t.keyboard.up('ArrowRight')
 tap(235,580);check('Ⅱ  PAUSE')
 tap(415,25);check('RESUME')
 tap(235,485);check('Ⅱ  PAUSE')
 t.keyboard.press('p');check('RESUME')
 tap(235,560);check('START GAME')
 t.keyboard.press('Enter');check('LAUNCH')
 t.keyboard.press('Space');check('Ⅱ  PAUSE')
 t.click('#reset');check('START GAME')
 t.reload();check('START GAME')
 assert t.evaluate('localStorage.seaLevel')=='2' and not errs
 tap(235,550);check('SEAHAWKS')
 tap(235,405);check('MARINERS')
 tap(235,550);check('MARINERS')
 t.reload();check('MARINERS')
 tap(235,485);check('LAUNCH')
 tap(220,590);check('Ⅱ  PAUSE');assert t.evaluate('window.hasRuns')
 t.click('#reset');tap(235,550);tap(235,405);check('COUGARS');tap(235,550);check('WASHINGTON STATE')
 t.reload();check('COUGARS')
 tap(235,485);check('LAUNCH')
 tap(235,580);check('BALL SAVE')
 t.click('#reset');tap(235,550);tap(235,405);tap(235,550);check('SEAHAWKS')
