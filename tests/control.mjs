// Exercise the embedded page's polling and click handlers without hardware.
import { readFileSync } from 'node:fs'
import { runInNewContext } from 'node:vm'
import assert from 'node:assert/strict'

const script = readFileSync('src/page.h','utf8').split('<script>')[1].split('</script>')[0]
const elements = {}
const state = {sd:0,busy:0,ms:0,saved:0,level:0,sdError:0}
const calls = []
const next = () => new Promise(resolve => setImmediate(resolve))
let poll
runInNewContext(script,{
  document:{ getElementById(id) {
    return elements[id] ??= {getContext:()=>({clearRect(){},fillRect(){}})}
  }},
  AbortController,clearTimeout,
  setTimeout(fn){poll=fn},
  fetch:async (url,opts)=>{
    calls.push([url,opts.method])
    return {ok:true,json:async()=>state}
  }
})
await next()
assert.equal(elements.sd.disabled,false)
Object.assign(state,{sd:1,busy:1,ms:3601000})
elements.sd.onclick()
await next()
assert.deepEqual(calls.at(-1),['/sd/start','POST'])
assert.equal(elements.state.textContent,'监听中')
assert.equal(elements.time.textContent,'1:00:01')
state.writing=1
await poll()
assert.equal(elements.state.textContent,'正在保存语音')
Object.assign(state,{busy:0,writing:0,saved:1})
elements.rec.onclick()
await next()
assert.deepEqual(calls.at(-1),['/stop','POST'])
assert.equal(elements.state.textContent,'已停止监听')
assert.match(elements.stats.textContent,/1 段/)
state.sdError=1
await poll()
assert.match(elements.err.textContent,/FAT32/)
assert(!calls.some(([url])=>url==='/clip.wav'))
console.log('SD controls OK')
Object.assign(state,{sdError:0,bound:1,result:3,sent:2,marks:1})
await poll()
assert.equal(elements.binding.textContent,'已配置')
assert.match(elements.report.textContent,/队列已清空/)
assert.match(elements.report.textContent,/2 段/)
assert.match(elements.stats.textContent,/标记 1 次/)
state.busy=1
await poll()
assert.ok(elements.forget.disabled && elements.push.disabled && elements.bind.disabled)
console.log('Binding status, marks and busy controls OK')
