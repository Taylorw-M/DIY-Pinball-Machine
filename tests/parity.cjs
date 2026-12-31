const fs=require('fs'),assert=require('assert'),exec=require('child_process').execFileSync
const wasm=fs.readFileSync('preview/engine.wasm')
assert(fs.readFileSync('preview/pinball.html','utf8').includes(wasm.toString('base64')))
const native=exec(process.argv[2],[],{maxBuffer:10000000})
let offset=0
const g=new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports
for(let b=0;b<3;b++)for(let d=0;d<3;d++){
 g.reset();g.restore(0,d,b,0,0);g.tap(200,485)
 for(let i=0;i<12000;i++){
  if(g.value(8)===2)g.tap(200,485)
  if(g.value(8)===0)g.tap(220,580)
  g.step(i<2500?0:Math.floor(i/53)%4)
  for(let j=0;j<22;j++,offset+=4){
   const expected=native.readFloatLE(offset),actual=g.value(j<12?j:j+11)
   if(actual!==expected)throw Error(JSON.stringify({d,i,j,actual,expected}))
  }
 }
}
assert.equal(offset,native.length)
console.log('PASS: embedded WASM and 108000 native/WASM steps')
