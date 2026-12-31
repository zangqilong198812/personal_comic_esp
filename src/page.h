static const char page[] = R"WEB(<!doctype html>
<html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Comic Sense · 录音机</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f5f3ed;color:#222723;font:15px "PingFang SC",sans-serif}
main{width:min(94%,520px);margin:clamp(18px,6vh,70px) auto;padding:0 8px}
header,.row,footer{display:flex;align-items:center;justify-content:space-between;gap:10px}
header{margin:0 2px 24px}b{font:bold 23px Georgia;letter-spacing:-1px}
#link{font-size:13px}#link:before{content:"";display:inline-block;border-radius:50%;width:8px;height:8px;background:#999;margin-right:6px}
#link.ok:before{background:#279869}
section{background:#202824;color:#f5f4e8;padding:24px;border-radius:25px;box-shadow:0 6px 0 #131915,0 14px 22px #17281c20}
small,footer{font:12px Menlo,monospace;letter-spacing:1px;color:#a7b4ab}
#time{text-align:center;font:clamp(52px,14vw,82px) Menlo,monospace;letter-spacing:-4px;margin:26px 0 16px}
canvas{display:block;width:100%;height:92px;background:repeating-linear-gradient(90deg,#ffffff09 0 1px,transparent 1px 10%);border-block:1px solid #ffffff20;margin-bottom:24px}
button,a{font-weight:600;font-family:inherit;font-size:15px;border:0;border-radius:14px;padding:13px 19px;cursor:pointer;text-decoration:none;background:#202824;color:white}
button:disabled{opacity:.52;cursor:default}#rec{width:100%;font-weight:bold;font-size:17px;background:#ff724e;color:#271e17;padding:17px}
#rec:before{content:"";display:inline-block;background:currentColor;border-radius:50%;width:14px;height:14px;margin-right:10px;vertical-align:-1px}
#rec.stop:before{border-radius:3px}#state{color:#c4efb7}
article{margin:32px 0 20px;padding:20px;background:#fffefa;border-radius:19px;border:1px solid #dddcd5}
h2{font-size:17px;margin:0}p{color:#696e68;font-size:13px;line-height:1.65;margin:12px 0 0}
audio{display:block;width:100%;margin:18px 0}#clear{background:#ecece6;color:#353932}
footer{color:#747b75;font-size:11px}#err{color:#b23414}
</style>
<main>
<header><b>Comic Sense</b><span id="link">连接中</span></header>
<section>
<div class="row"><small>MIC 01 / MONO</small><span id="state">等待设备</span></div>
<div id="time">00:00.0</div><canvas width="800" height="180" id="meter" aria-label="实时音量"></canvas>
<button disabled id="rec">录制 WAV</button>
<button disabled id="sd" style="width:100%;margin-top:10px;background:#c4efb7;color:#202824">启动 SD 语音录音</button>
<p id="stats"></p>
<small>SD · Opus · 每段最长 5 分钟。断开热点仍会持续监听，请先征得同意。停止并等待保存后再断电取卡。</small>
</section>
<p id="err" role="alert"></p>
<article><div class="row"><h2>最近的 WAV</h2><span id="size"></span></div>
<div id="clip" hidden><audio controls id="player"></audio><div class="row"><button id="clear">删除</button><a id="save">下载 WAV ↓</a></div></div>
<p id="hint">单次最长 2 分钟。设备只保留最近一条，断电前请下载。</p>
</article>
<footer><span>XIAO ESP32-S3</span><span>16 kHz · 16 bit</span></footer>
</main>
<script>
const el=id=>document.getElementById(id),rec=el('rec'),link=el('link'),ctx=el('meter').getContext('2d')
let historyBars=Array(80).fill(0),busy=false,has=false,lock=false,url='',last=-1,timer
function draw(level){
 historyBars.shift(); historyBars.push(Math.min(1,Math.sqrt(level/14000)))
 ctx.clearRect(0,0,800,180)
 historyBars.forEach((v,i)=>{ctx.fillStyle=v>.85?'#ff724e':'#c4efb7';let h=4+v*164;ctx.fillRect(i*10,90-h/2,5,h)})
}
function reset(){
 if(url)URL.revokeObjectURL(url)
 url='';el('clip').hidden=true;el('player').removeAttribute('src');el('player').load()
}
async function request(path,post=false){
 const c=new AbortController(),t=setTimeout(()=>c.abort(),path=='clip.wav'?45000:4000)
 try{
 const r=await fetch('/'+path,{signal:c.signal,cache:'no-store',...(post?{method:'POST',headers:{'X-Sense':'1'}}:{})})
 if(!r.ok)throw Error(r.status)
 return await (path=='clip.wav'?r.blob():r.json())
 }finally{clearTimeout(t)}
}
async function sync(path='status'){
 if(lock){if(path!='status')setTimeout(()=>sync(path),50);return}
 lock=true;clearTimeout(timer)
 if(path!='status')rec.disabled=el('sd').disabled=true
 try{
 const s=await request(path,path!='status')
 busy=!!s.busy;has=!busy&&!s.sd&&s.ms>0
 link.textContent='已连接';link.className='ok'
 el('err').textContent=s.error?'麦克风读取异常，请检查扩展板。':''
 el('state').textContent=s.usb?'USB 录音中':busy?'录音中':has?'录音完成':'就绪'
 if(s.sd){
   el('err').textContent=['','未识别 microSD，请断电检查 FAT32 卡','内存不足','写卡或编码失败，请检查卡内空间','麦克风读取失败','写入跟不上录音，录音已中止','存储空间不足'][s.sdError]
   el('state').textContent=busy?(s.writing?'正在保存语音':'监听中'):s.sdError?'SD 录音异常':'已停止监听'
 }
 el('stats').textContent=s.sd?'本次已保存 '+s.saved+' 段':''
 el('time').textContent=s.sd?Math.floor(s.ms/3600000)+new Date(s.ms).toISOString().slice(13,19):new Date(s.ms).toISOString().slice(14,21)
 el('sd').disabled=busy||has
 el('sd').hidden=busy
 if(has)el('stats').textContent='启动 SD 前请先下载并删除 WAV。'
 rec.textContent=busy?'停止录音':'录制 WAV';rec.className=busy?'stop':''
 draw(s.level)
 if(url&&(!has||last!=s.id))reset()
 el('size').textContent=has?(s.ms/1000).toFixed(1)+' 秒':''
 if(has&&!url){
 rec.disabled=true;el('state').textContent='正在读取录音…'
 const blob=await request('clip.wav')
 if(blob.size!==s.ms*32+44)throw Error('length')
 last=s.id;url=URL.createObjectURL(blob)
 el('player').src=url;el('save').href=url;el('save').download='Sense-'+Date.now()+'.wav'
 el('clip').hidden=false;el('state').textContent='录音完成'
 }
 rec.disabled=!!s.usb
 }catch(e){
 rec.disabled=el('sd').disabled=true;link.className='';link.textContent='重连中'
 el('err').textContent='请确认已连接 Comic-Sense。断线时 SD 仍可能在录音。'
 }finally{lock=false;timer=setTimeout(()=>sync(),busy?145:1500)}
}
el('sd').onclick=()=>{sync('sd/start')}
rec.onclick=()=>{if((busy||!has||confirm('新录音会覆盖上一条，确定已下载或无需保留？')))sync(busy?'stop':'start')}
el('clear').onclick=()=>{if(confirm('删除设备上的录音？'))sync('clear')}
draw(0);sync()
</script></html>)WEB";
