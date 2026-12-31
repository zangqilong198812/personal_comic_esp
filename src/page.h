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
#stats{color:#c4efb7}summary{cursor:pointer;font-weight:600}input{display:block;width:100%;border:1px solid #dddcd5;background:#faf8f1;padding:12px;border-radius:10px;font-size:16px;margin:10px 0}
#cloud button{margin:6px 4px 0 0;padding:12px}#forget{background:#ebe7de;color:#813e21}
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
<article id="cloud"><details><summary>自动同步 · <span id="binding">未设置</span></summary>
<p>先登录 oat.rethinking.art，在日记的「吊坠同步」生成密钥。绑定后只上传新录制的 SD 片段到该账号，原件留在卡上。请先征得在场人员同意。</p>
<form id="pair" autocomplete="off">
<input id="ssid" aria-label="家庭 Wi-Fi 名称" maxlength="32" placeholder="家庭 Wi-Fi 名称 · 2.4 GHz" required>
<input type="password" id="pass" aria-label="家庭 Wi-Fi 密码" placeholder="Wi-Fi 密码" minlength="8" maxlength="63" required autocomplete="new-password">
<input id="key" type="password" aria-label="设备密钥" placeholder="64 位设备密钥" required pattern="[0-9a-f]{64}" autocomplete="new-password">
<button id="bind">保存并开启自动同步</button></form>
<button id="push">立即同步</button><button id="forget">清除本机绑定</button>
<p id="report" role="status"></p><p id="feedback" role="status"></p>
</details><p>离开控制页 3 分钟后热点关闭。长按星形键 3 秒后松开可重开热点。同步期间热点暂时断开。</p></article>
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
async function request(path,post=false,body){
 const c=new AbortController(),t=setTimeout(()=>c.abort(),path=='clip.wav'?45000:4000)
 try{
 const r=await fetch('/'+path,{signal:c.signal,cache:'no-store',...(post?{method:'POST',body,headers:{'X-Sense':'1','X-Oat-Time':String(Math.floor(Date.now()/1000))}}:{})})
 if(!r.ok)throw Error(r.status)
 return await (path=='clip.wav'?r.blob():r.json())
 }finally{clearTimeout(t)}
}
async function sync(path='status'){
 if(document.hidden && path=='status'){timer=setTimeout(()=>sync(),1500);return}
 if(lock){if(path!='status')setTimeout(()=>sync(path),50);return}
 lock=true;clearTimeout(timer)
 if(path!='status')rec.disabled=el('sd').disabled=true
 try{
 const s=await request(path,path!='status')
 busy=!!s.busy;has=!busy&&!s.sd&&s.ms>0
 el('binding').textContent=s.bound?'已配置':'未设置'
 el('push').disabled=el('forget').disabled=busy||!s.bound
 el('bind').disabled=busy
 el('report').textContent=s.bound?(['等待同步','正在联网','正在上传','队列已清空','家庭 Wi-Fi 未连接','请检查 SD 卡','校时失败','上传失败，请检查网络','密钥无效，请重新绑定','达到限额或授权失效','可用内存不足'][s.result]+' · 最近一批 '+s.sent+' 段'+(s.queueError?' · 有片段未能加入队列，请保留原卡':'')):''
 link.textContent='已连接';link.className='ok'
 el('err').textContent=s.error?'麦克风读取异常，请检查扩展板。':''
 el('state').textContent=s.usb?'USB 录音中':busy?'录音中':has?'录音完成':'就绪'
 if(s.sd){
   el('err').textContent=['','未识别 microSD，请断电检查 FAT32 卡','内存不足','写卡或编码失败，请检查卡内空间','麦克风读取失败','写入跟不上录音，录音已中止','存储空间不足'][s.sdError]
   el('state').textContent=busy?(s.writing?'正在保存语音':'监听中'):s.sdError?'SD 录音异常':'已停止监听'
 }
 el('stats').textContent=s.sd?'本次已保存 '+s.saved+' 段'+(s.marks?' · 标记 '+s.marks+' 次':''):''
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
async function setup(path,data){
 const feedback=el('feedback')
 try{
  const r=await request(path,true,data&&JSON.stringify(data))
  if(!r.ok)throw Error()
  el('pair').reset()
  feedback.textContent=path==='bind'?'已保存。停止 SD 录音后热点将关闭并尝试上传，首段上传时验证密钥。':path==='forget'?'本机已清除，建议在日记中同时撤销授权。':'正在切换网络，稍后在日记查看结果。'
  sync()
 }catch{feedback.textContent='设置失败。请停止录音，检查热点连接、名称和密钥后重试。'}
}
el('pair').onsubmit=e=>{
 e.preventDefault()
 if(confirm('允许将今后录制的 SD 音频自动上传到密钥对应的账号？更换密钥后原队列不再上传。'))setup('bind',{ssid:el('ssid').value,password:el('pass').value,token:el('key').value.trim()})
}
el('forget').onclick=()=>{if(confirm('清除设备保存的 Wi-Fi 和密钥？已保存的音频会保留。'))setup('forget')}
el('push').onclick=()=>setup('sync')
draw(0);sync()
</script></html>)WEB";
