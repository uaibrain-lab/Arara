// SPDX-FileCopyrightText: Copyright 2026 Jadyx Project
// SPDX-License-Identifier: GPL-3.0-or-later
const fs=require('node:fs'),vm=require('node:vm'),crypto=require('node:crypto'),assert=require('node:assert/strict');
const header=fs.readFileSync('src/jadyx/storage/network_portal_page.h','utf8');
const script=header.match(/<script>([\s\S]*?)<\/script>/)[1];
new vm.Script(script,{filename:'network-portal-page.js'});
// /logo.png serves the app's Arara logo; its embedded bytes must match the packaged asset.
assert.ok(header.includes('<span class="word">ARARA</span>'), 'portal brand must be Arara');
const manifest=fs.readFileSync('dist/uwp/AppxManifest.xml','utf8');
assert.match(manifest, /<Identity\s+Name="Jadyx"\s+Publisher="CN=JadyxDev"/);
assert.match(manifest, /<DisplayName>Arara<\/DisplayName>/);
assert.match(manifest, /<Application\s+Id="App"\s+Executable="jadyx\.exe"\s+EntryPoint="Jadyx\.App"/);
assert.match(manifest, /<uap:VisualElements\s+DisplayName="Arara"/);
const logo=fs.readFileSync('src/jadyx/storage/network_portal_logo.h','utf8').match(/Logo\[\]=\{([\s\S]*?)\};/)[1].match(/0x[0-9a-f]{2}/g).map(Number);
assert.ok(Buffer.from(logo).equals(fs.readFileSync('dist/uwp/Assets/Square150x150Logo.scale-200.png')),'network_portal_logo.h is stale');
// An imported save must replace the selected memory card, never create a new one.
const editTarget=vm.runInNewContext('('+script.match(/function ps2EditTarget\(card,revision\)\{[\s\S]*?\n\}/)[0]+')');
const editRevision='a'.repeat(64);
for(const card of [{name:'Mcd001.ps2',folder:false},{name:'Mcd002.ps2',folder:true}]){
 const plan=editTarget(card,editRevision);
 assert.equal(plan.filename,card.name+(card.folder?'.zip':''));
 assert.equal(plan.target.tag,'ps2edit:'+editRevision);
 assert.equal(plan.target.metadata.kind,'ps2edit');
 assert.equal(plan.target.metadata.application,editRevision);
 assert.equal(plan.target.metadata.destination,'internal');
}
assert.throws(()=>editTarget({name:'Mcd001.ps2'},'bad'),/ps2_card_changed/);
assert.ok(!script.includes('Card created. Select it in the game profile:'));
assert.ok(script.includes('/api/v1/ps2/cards/archive?name='));
// Xbox 360: every refusal of the console has its words, in the three languages.
for(const word of ['remove_x360','x360_package','x360_is_game','x360_kind','x360_other','x360_incomplete','x360_split','x360_title','x360_save','x360_save_other','x360_is_content','x360_folder','dump_package','dump_exists'])
 assert.equal((script.match(new RegExp('[ ,{]'+word+":'",'g'))||[]).length,3,word);
assert.ok(header.includes('id="cat-ps2"')&&header.includes('id="ps2-wizard-import"')&&header.includes('id="dump-box"')&&header.includes('id="save-batch"'));
// The library's search folds accents, case and punctuation as the console's Library tab does.
const shelfFold=vm.runInNewContext('('+script.match(/const shelfFold=(text=>[^;]*);/)[1]+')');
assert.equal(shelfFold('Pokémon: Spider-Man 2'),'pokemonspiderman2');
assert.ok(script.includes("game.platform==='classic'?game.system")&&header.includes('id="library-search"'));
const formatDuration=vm.runInNewContext('('+script.match(/function formatDuration\(value\)\{[\s\S]*?\n\}/)[0]+')');
for(const [seconds,expected] of [[0,'0 s'],[59.1,'1 min 0 s'],[890,'14 min 50 s'],[3661,'1 h 1 min 1 s'],[90061,'25 h 1 min 1 s'],[Infinity,'—']]){
 assert.equal(formatDuration(seconds),expected);
}
const sha=script.match(/function sha256\(input\)\{[\s\S]*?\n\}/)[0];
const fingerprint=script.match(/async function fingerprint\(file\)\{[\s\S]*?\n\}/)[0];
const functions=vm.runInNewContext(sha+'\n'+fingerprint+'\n({sha256,fingerprint})',{TextEncoder});
for(const size of [0,3,55,56,63,64,65,128,131072]){
 const bytes=crypto.randomBytes(size);
 assert.equal(functions.sha256(bytes),crypto.createHash('sha256').update(bytes).digest('hex'));
}
async function saveFolderRegression(){
 const start=script.indexOf('function planSaveFolder('),end=script.indexOf('const saveStructural=',start);
 assert.ok(start>=0&&end>start);
 class TestFile extends Blob{
  constructor(parts,name,options){super(parts,options);this.name=name;this.lastModified=options?.lastModified??0;}
 }
 const {planSaveFolder,packSaveFolder,planSaveBatch}=vm.runInNewContext(script.slice(start,end)+'\n({planSaveFolder,packSaveFolder,planSaveBatch})',{TextEncoder,Uint8Array,Uint32Array,DataView,File:TestFile});
 const id='0100152000022000',other='01001F5010DFA000',file=(path,data='123456789')=>{
  const f=new TestFile([data],path.split('/').pop(),{});f.webkitRelativePath=path;return f;
 };
 assert.equal(planSaveBatch([file('backup/ff00000000000001/save.dat')],[{id:'ff00000000000001',name:'PS2',platform:'ps2'}]).length,0);
 const plan=planSaveFolder([file('backup/0000000000000000/OLD/'+id+'/save.dat'),file('backup/0000000000000000/OLD/'+other+'/other.dat')],id);
 assert.equal(plan.entries.length,1);assert.equal(plan.entries[0].path,'save.dat');
 const modern=planSaveFolder([file('nand/user/save/account/OLD/'+id+'/0/sub/save.dat')],id);
 assert.equal(modern.entries[0].path,'sub/save.dat');
 assert.throws(()=>planSaveFolder([file('backup/A/'+id+'/a'),file('backup/B/'+id+'/b')],id),/folder_multiple/);
 assert.throws(()=>planSaveFolder([file('backup/'+other+'/a')],id),/folder_missing/);
 assert.throws(()=>planSaveFolder([file('backup/'+id+'/../a')],id),/folder_unsafe/);
 assert.throws(()=>planSaveFolder([file(id+'/A'),file(id+'/a')],id),/folder_unsafe/);
 assert.throws(()=>planSaveFolder([file('backup/00000000000000000000000000000000/'+id+'/a')],id),/folder_device/);
 const zip=await packSaveFolder(plan),bytes=Buffer.from(await zip.arrayBuffer());
 assert.equal(zip.name,id+'-save.zip');assert.equal(bytes.readUInt32LE(0),0x04034b50);
 assert.equal(bytes.readUInt32LE(14),0xcbf43926);
 assert.equal(bytes.readUInt32LE(18),9);
 const n=bytes.readUInt16LE(26);
 assert.equal(bytes.subarray(30,30+n).toString(),id+'/save.dat');
 assert.equal(bytes.subarray(30+n,39+n).toString(),'123456789');
 const endOffset=bytes.length-22,centralOffset=bytes.readUInt32LE(endOffset+16);
 assert.equal(bytes.readUInt32LE(centralOffset),0x02014b50);
 assert.equal(bytes.readUInt32LE(endOffset),0x06054b50);
}
(async()=>{
 await saveFolderRegression();
 console.log('PASS: backup folder title matching, ambiguity, device save guard and ZIP CRC/headers');
 const content=crypto.randomBytes(250000),blob=new Blob([content]);
 const file={name:'prueba á.nsp',size:blob.size,lastModified:123,slice:(a,b)=>blob.slice(a,b)};
 const identity=Buffer.from(JSON.stringify([file.name,file.size,file.lastModified]));
 const expected=crypto.createHash('sha256').update(identity).update(content.subarray(0,65536)).update(content.subarray(content.length-65536)).digest('hex');
 assert.equal(await functions.fingerprint(file),expected);
 assert.notEqual(await functions.fingerprint({...file,lastModified:124}),expected);
 console.log('PASS: page syntax, SHA-256 boundary vectors and bounded resume fingerprint (HTTP without WebCrypto)');
 for(const size of [4,16,64])await browserScenario({chunk:size});
 await browserScenario({ps2:true});
 await browserScenario({lostAck:true});
 await browserScenario({resume:true});
 await browserScenario({different:true});
 await browserScenario({collision:true});
 await browserScenario({pause:true});
 await browserScenario({queue:true});
 for(const language of ['es','en','pt-BR'])await nativeScenario(language);
 console.log('PASS: browser God of War III: folder plan, console-led order, lost connection, pause and resume, refusal, PS2 and native deletion, saves (mock HTTP)');
 console.log('PASS: browser client mocked 5GiB queue/chunks4-16-64/64-bit resume/lost ACK/different file/collision/pause; no whole-file arrayBuffer');
 for(const language of ['es','en','pt-BR'])for(const kind of ['keys','firmware'])for(const zip of [false,true])await systemScenario(kind,zip,language);
 console.log('PASS: browser keys/firmware, ZIP/loose, review warning checkbox and explicit confirmation (mock HTTP)');
 for(const language of ['es','en','pt-BR'])await libraryScenario(language);
 console.log('PASS: browser library, update upload with kind/game metadata, two-press content and game deletion (mock HTTP)');
 for(const language of ['es','en','pt-BR'])await xbox360Scenario(language);
 console.log('PASS: browser Xbox 360: one list of updates and DLC, packages and saves with their own kind, refusals dropped, packages named from their header, game folders (mock HTTP)');
 for(const language of ['es','en','pt-BR'])await saveScenario(language);
 console.log('PASS: browser save tab: structure guide, file checks before upload, console refusals shown with their detail and discarded, save metadata, zip download (mock HTTP)');
 for(const language of ['es','en','pt-BR']){await amiiboScenario(language);await amiiboScenario(language,true);}
 console.log('PASS: browser amiibo: separate list, add and key panes, search and sort, per-file results, explicit replace, two-press deletion, key upload and removal (mock HTTP)');
 const verifiedDeleteApi=vm.runInNewContext(script.slice(script.indexOf('function ps2ParseSaveEntries('),script.indexOf('let ps2ExportBusy=false;'))+'\n({ps2CardEditor,ps2DeleteVerified})',{TextEncoder,TextDecoder});
 assert.equal(await testVerifiedDelete(verifiedDeleteApi),5);
 assert.equal(await testLibraryRefresh(script),4);
 for(const language of ['es','en','pt-BR'])await navigationScenario(language);
 console.log('PASS: browser navigation: library first, import from it, upload controls only with an upload, unfinished upload reopened, system panes, logs without system imports (mock HTTP)');
})().catch(error=>{console.error(error);process.exitCode=1;});

async function nativeScenario(language){
 const elements=new Map(),requests=[];
 const make=()=>{const n={...dom(),value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},attributes:{},
  setAttribute:(k,v)=>{n.attributes[k]=v;},addEventListener:(event,callback)=>{n.listeners[event]=callback;},
  append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;},click:()=>n.listeners.click?.()};return n;};
 const element=id=>{if(!elements.has(id))elements.set(id,make());return elements.get(id);};
 const text=n=>n.textContent+n.children.map(text).join('|');
 const native='ff00000000000001',ps2='ff00000000000002',job='c'.repeat(32);
 const file=(path,length)=>({name:path.split('/').pop(),size:length,webkitRelativePath:'dumps/CUSA01623/'+path,slice:(a,b)=>({size:b-a,path})});
 const big=5*1024**3+7,names={'sce_sys/param.sfo':500,'eboot.bin':40,'sce_module/libc.prx':9,'sce_module/libSceFios2.prx':9,'data/big.psarc':big};
 const files=[...Object.entries(names).map(([path,length])=>file(path,length)),file('data/.DS_Store',3),{...file('x',1),webkitRelativePath:'dumps/notes.txt'}];
 let games=[],revision=1,removal={serial:0,game:'',content:'',phase:'',error:''},dump={supported:true,id:'',phase:'idle',error:'',index:0,offset:0,received:0,length:0,files:0,available:true,destination:'internal',path:''};
 let list=[],drop=0,pause=false,refuse='',paused;
 const order=Object.keys(names),total=Object.values(names).reduce((a,b)=>a+b);
 const place=()=>{dump.received=order.slice(0,dump.index).reduce((a,p)=>a+names[p],0)+dump.offset;dump.path=order[dump.index]||'';};
 const response=(status,data={})=>({status,ok:status<300,json:async()=>JSON.parse(JSON.stringify(data)),blob:async()=>({}),headers:{get:()=>null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'s'});
  requests.push((request.method||'GET')+' '+url);
  if(url==='/api/v1/status'){
   if(dump.phase==='ready'){dump.phase='complete';games=[{id:native,name:'God of War III Remastered',developer:'Santa Monica Studio',version:'',removable:true,platform:'native'},{id:ps2,name:'PS2 Game',developer:'PlayStation 2',version:'',removable:true,platform:'ps2'}];revision++;}
   if(removal.phase==='pending'){removal={...removal,phase:'complete'};games=games.filter(g=>g.id!==removal.game);revision++;}
   return response(200,{uploads:true,transfer:{},library:true,content:{},dump,ps2_card_export:true,install:{done:0,total:0},removal});
  }
  if(url==='/api/v1/dumps'){
   if(refuse)return response(409,{error:refuse});
   const body=JSON.parse(request.body);assert.equal(body.destination,'internal');list=body.files;
   assert.deepEqual(Object.fromEntries(list),names); // Only the game's own files, named from its folder.
   if(!dump.id)dump={...dump,id:job,length:total,files:list.length};dump.phase='receiving';dump.error='';place();return response(200,dump);
  }
  if(url==='/api/v1/dumps/'+job+'/pause'){dump.phase='paused';return response(200,dump);}
  if(url==='/api/v1/library')return response(200,{revision,games});
  if(url.endsWith('/cover'))return response(404,{error:'cover'});
  if(url==='/api/v1/library/'+native+'/saves')return response(200,{saves:[{id:'1/CUSA01623/SLOT00',title:'God of War III',subtitle:'Olympia',detail:'Hades',modified:1700000000,bytes:2048}]});
  if(url==='/api/v1/library/'+native+'/saves/file?id=1%2FCUSA01623%2FSLOT00')return response(200);
  if(request.method==='DELETE'){const id=url.split('/').pop();removal={serial:removal.serial+1,game:id,content:'',phase:'pending',error:''};return response(202,{removal});}
  throw Error('unexpected request '+url);
 };
 class XHR{
  open(method,url){assert.equal(method,'PATCH');this.url=url;this.headers={};}
  setRequestHeader(k,v){this.headers[k]=v;}
  abort(){this.onabort?.();}
  send(blob){
   assert.equal(this.url,'/api/v1/dumps/'+job+'/'+dump.index);assert.equal(Number(this.headers['Upload-Offset']),dump.offset);
   assert.equal(blob.path,order[dump.index]);assert.ok(blob.size>0&&blob.size<=64*1048576);
   dump.offset+=blob.size;if(dump.offset===names[order[dump.index]]){dump.index++;dump.offset=0;}place();
   if(dump.index===order.length)dump.phase='ready';
   queueMicrotask(()=>{
    if(drop&&dump.offset&&!--drop){this.onerror();return;} // It arrived, but the answer was lost.
    if(pause&&dump.offset>1024**3){pause=false;paused=element('dump-pause').listeners.click();return;}
    this.status=200;this.responseText=JSON.stringify(dump);this.onload();
   });
  }
 }
 const links=[],context=vm.createContext({document:{getElementById:element,createElement:()=>{const n=make();links.push(n);return n;},documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},
  location:{hash:'',search:'?chunk=64'},URLSearchParams,URL:{createObjectURL:()=>'blob:x',revokeObjectURL(){}},TextEncoder,Uint8Array,Uint32Array,DataView,performance,XMLHttpRequest:XHR,fetch,
  btoa:value=>Buffer.from(value,'binary').toString('base64'),setTimeout:(callback,ms)=>{if(ms<6000)queueMicrotask(callback);return 1;},clearTimeout(){},setInterval:()=>1,clearInterval(){}});
 vm.runInContext(script,context);
 const settle=async()=>{for(let i=0;i<60;i++)await null;};
 element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});
 element('library-add').click();assert.equal(element('dump-box').hidden,false);
 // What is not one whole game never leaves the browser.
 const pick=chosen=>{element('dump-folder').files=chosen;element('dump-folder').listeners.change();};
 pick(files.filter(f=>f.name!=='eboot.bin'));assert.ok(element('dump-note').textContent.includes('eboot.bin'));assert.equal(element('dump-send').disabled,true);
 pick([...files,...files.map(f=>({...f,webkitRelativePath:'dumps/other/'+f.webkitRelativePath.split('/').slice(2).join('/')}))]);assert.equal(element('dump-send').disabled,true);
 pick(files);assert.equal(element('dump-send').disabled,false);assert.match(element('dump-picked').textContent,/^5 /);
 refuse='metadata';await element('dump-send').listeners.click();assert.match(element('dump-note').textContent,/\(metadata\)/);refuse='';
 refuse='exists';await element('dump-send').listeners.click();assert.match(element('dump-note').textContent,/God of War III/);refuse='';
 drop=2;pause=true;await element('dump-send').listeners.click();await paused;
 assert.equal(dump.phase,'paused');assert.ok(dump.received>1024**3&&dump.received<total);assert.equal(element('dump-discard').hidden,false);
 await element('dump-send').listeners.click();
 assert.equal(dump.phase,'complete');assert.equal(dump.received,total);assert.equal(element('dump-status').hidden,true);assert.match(element('dump-note').textContent,/Arara/);
 element('upload-back').click();await vm.runInContext('loadLibrary()',context);await settle();
 element('games').children.filter(c=>c.id!=='games-add')[0].click();await settle();
 assert.equal(element('native-game-tools').hidden,false);assert.equal(element('switch-game-tools').hidden,true);assert.equal(element('ps2-game-tools').hidden,true);
 assert.match(text(element('native-saves')),/Olympia.*Hades.*2 KiB.*SLOT00/);
 element('native-saves').children[0].children[1].click();await settle();assert.ok(links.some(l=>l.download==='GodOfWarIII-SLOT00.zip'));
 assert.ok(!requests.some(r=>r.endsWith('/content')));
 for(const id of [native,ps2]){
  if(id===ps2){element('games').children.filter(c=>c.id!=='games-add')[0].click();await settle();assert.equal(element('ps2-game-tools').hidden,false);}
  assert.equal(element('game-remove').hidden,false);assert.equal(element('game-remove').disabled,false);assert.ok(element('game-warning').textContent&&!element('game-warning').hidden);
  element('game-remove').click();await settle();assert.ok(!requests.includes('DELETE /api/v1/library/'+id)); // The first press only arms it.
  element('game-remove').click();await settle();await vm.runInContext('refresh()',context);await vm.runInContext('loadLibrary()',context);await settle();
  assert.ok(requests.includes('DELETE /api/v1/library/'+id));assert.ok(!games.some(g=>g.id===id));
 }
}
async function browserScenario(options){
 const elements=new Map(),callbacks=new Map();
 const element=id=>{
  if(!elements.has(id))elements.set(id,{...dom(),value:'',textContent:'',files:[],hidden:false,disabled:false,
   addEventListener:(event,callback)=>callbacks.set(id+':'+event,callback)});
  return elements.get(id);
 };
 const length=5*1024**3,id='a'.repeat(32),name=options.ps2?'base.iso':'base.nsp';
 const selected={name,size:length,lastModified:123,slice:(start,end=length)=>({size:end-start,arrayBuffer:async()=>{
  assert.ok(end-start<=65536,'large file must never be loaded as ArrayBuffer');return new Uint8Array(end-start).buffer;
 }})};
 let job={id:'',phase:'idle',offset:0,received:0,length:0,free_bytes:80*1024**3,available:true,busy:false,error:''};
 let writes=0,lost=false,controlPromise,context;const completed=[];
 const response=(status,json={},headers={})=>({status,ok:status>=200&&status<300,json:async()=>JSON.parse(JSON.stringify(json)),
  headers:{get:key=>Object.entries(headers).find(([name])=>name.toLowerCase()===key.toLowerCase())?.[1]??null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'test-session'});
  assert.equal(request.headers.Authorization,'Bearer test-session');
  if(url==='/api/v1/status')return response(200,{uploads:true,transfer:job,ps2_card_export:!!options.ps2});
  if(url==='/api/v1/uploads'){
   if(options.collision&&writes===0&&element('name').value===name)return response(409,{error:'exists'});
   assert.equal(request.headers['Tus-Resumable'],'1.0.0');
   const metadata=Object.fromEntries(request.headers['Upload-Metadata'].split(',').map(s=>{const [key,b64]=s.split(' ');return[key,Buffer.from(b64,'base64').toString('utf8')];}));
   job={...job,id,name:metadata.filename,fingerprint:metadata.fingerprint,length:Number(request.headers['Upload-Length']),offset:0,received:0,phase:'receiving',busy:true};
   return response(201,{}, {Location:'/api/v1/uploads/'+id});
  }
  assert.ok(url.startsWith('/api/v1/uploads/'+id));
  if(request.method==='HEAD')return response(200,{}, {'Upload-Offset':String(job.offset),'Upload-Length':String(job.length)});
  if(url.endsWith('/finish')){assert.equal(job.offset,length);job.phase='complete';job.busy=false;completed.push(job.name);return response(204);}
  if(url.endsWith('/pause')){job.phase='paused';job.busy=false;return response(204);}
  if(url.endsWith('/rename')){job.name=JSON.parse(request.body).name;return response(204);}
  throw Error('unexpected request '+url);
 };
 class XHR{
  open(method,url){assert.equal(method,'PATCH');this.url=url;this.headers={};}
  setRequestHeader(key,value){this.headers[key]=value;}
  getResponseHeader(key){return key==='Upload-Offset'?String(job.offset):null;}
  abort(){this.onabort?.();}
  send(blob){
   assert.equal(this.headers['Content-Type'],'application/offset+octet-stream');
   assert.equal(Number(this.headers['Upload-Offset']),job.offset);
   assert.ok(blob.size>0&&blob.size<=(options.chunk||16)*1048576);
   job.offset+=blob.size;job.received=job.offset;writes++;
   assert.equal(element('ps2-import-note').textContent,'','BIOS success does not reappear during game upload');
   queueMicrotask(()=>{
    if(options.lostAck&&!lost){lost=true;this.onerror();return;}
    this.status=204;this.onload();
    if(options.pause&&writes===1)controlPromise=vm.runInContext('control("pause")',context);
   });
  }
 }
 context=vm.createContext({document:{getElementById:element,createElement:()=>({...dom(),children:[],append(...c){this.children.push(...c);},addEventListener(){}}),documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language:'es'},
  location:{hash:'',search:'?chunk='+(options.chunk||16)},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
  performance,XMLHttpRequest:XHR,fetch,btoa:value=>Buffer.from(value,'binary').toString('base64'),
  setTimeout:callback=>{queueMicrotask(callback);return 1;},setInterval:()=>1,clearInterval:()=>{},selected});
 vm.runInContext(script,context);
 if(options.resume||options.different){
  const signature=await vm.runInContext('fingerprint(selected)',context);
  const offset=4*1024**3+1048576;
  job={...job,id,name,fingerprint:options.different?'b'.repeat(64):signature,length,offset,received:offset,phase:'paused'};
 }
 element('code').value='1234';await callbacks.get('pair:submit')({preventDefault(){}});
 
 element('files').files=options.queue?[selected,{...selected,name:'second.nsp'}]:[selected];callbacks.get('files:change')();
 if(options.ps2){assert.equal(element('iso-platform-field').hidden,false);element('iso-platform').value='ps2';}
 element('ps2-import-note').textContent='BIOS imported';
 const sending=callbacks.get('send:click')();
 assert.equal(element('ps2-import-note').textContent,'','previous BIOS status cleared on new game');
 assert.equal(element('progress').value,0,'new transfer starts at zero before fingerprint');
 await sending;
 if(controlPromise)await controlPromise;
 if(options.different){assert.equal(writes,0);assert.match(element('message').textContent,/distinto/);}
 else if(options.collision){
  assert.equal(writes,0);assert.match(element('message').textContent,/existe/);
  element('name').value='renamed.nsp';await callbacks.get('send:click')();assert.equal(job.name,'renamed.nsp');assert.equal(job.phase,'complete');
 }else if(options.pause){assert.equal(job.offset,16*1048576);assert.equal(job.phase,'paused');}
 else{assert.equal(job.offset,length);assert.equal(job.phase,'complete');}
 if(job.phase==='complete'){
  assert.equal(element('job').textContent,'Listo para importar.');
  assert.equal(element('progress').value,0);
  assert.equal(element('queue').textContent,'');
 }
 if(options.queue)assert.deepEqual(completed,[name,'second.nsp']);
 if(options.ps2)assert.deepEqual(completed,['base.ps2.iso']);
}

async function systemScenario(kind,zip,language){
 const elements=new Map(),callbacks=new Map();
 const element=id=>{if(!elements.has(id))elements.set(id,{...dom(),value:'',checked:false,textContent:'',files:[],hidden:false,disabled:false,
  addEventListener:(event,callback)=>callbacks.set(id+':'+event,callback)});return elements.get(id);};
 const id='b'.repeat(32),fileid='c'.repeat(32),length=1024*1024+1;
 const selected={name:zip?'source.zip':kind==='keys'?'prod.keys':'0'.repeat(32)+'.nca',size:length,lastModified:123,
  slice:(start,end=length)=>({size:end-start,arrayBuffer:async()=>{assert.ok(end-start<=65536);return new Uint8Array(end-start).buffer;}})};
 let system={phase:'idle',available:true,busy:false},confirmations=0,writes=0;
 const response=(status,data={},headers={})=>({status,ok:status>=200&&status<300,json:async()=>JSON.parse(JSON.stringify(data)),headers:{get:k=>headers[k]??null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'test-session'});
  assert.equal(request.headers.Authorization,'Bearer test-session');
  if(url==='/api/v1/status')return response(200,{uploads:true,transfer:{available:false},system_supported:true,system});
  if(url==='/api/v1/system/jobs'){
   assert.deepEqual(JSON.parse(request.body),{kind,format:zip?'zip':'files',count:1});
   system={...system,id,kind,format:zip?'zip':'files',count:1,completed:0,files:[],phase:'receiving',busy:true,file:{}};return response(201,{id});
  }
  if(url.endsWith('/files')){
   const body=JSON.parse(request.body);system.file={...body,id:fileid,offset:0,received:0,phase:'receiving'};
   return response(201,{}, {Location:'/api/v1/system/files/'+fileid});
  }
  if(request.method==='HEAD')return response(200,{}, {'Upload-Offset':String(system.file.offset),'Upload-Length':String(length)});
  if(url.endsWith('/finish')){assert.equal(system.file.offset,length);system.completed=1;system.file.phase='complete';system.files=[system.file];return response(204);}
  if(url.endsWith('/prepare')){system.phase='review';system.review={installed_firmware:'20.0.0',incoming_firmware:'19.0.0',installed_generation:20,incoming_generation:19,required_generation:20,warnings:['keys_downgrade','keys_firmware_old']};return response(202);}
  if(url.endsWith('/confirm')){
   if(!JSON.parse(request.body).accept_warnings)return response(409,{error:'confirm_warnings'});
   confirmations++;system.phase='complete';system.busy=false;return response(202);
  }
  throw Error('unexpected system request '+url);
 };
 class XHR{
  open(method,url){assert.equal(method,'PATCH');assert.equal(url,'/api/v1/system/files/'+fileid);this.headers={};}
  setRequestHeader(k,v){this.headers[k]=v;}
  getResponseHeader(k){return k==='Upload-Offset'?String(system.file.offset):null;}
  send(blob){assert.equal(Number(this.headers['Upload-Offset']),system.file.offset);system.file.offset+=blob.size;system.file.received=system.file.offset;writes++;queueMicrotask(()=>{this.status=204;this.onload();});}
 }
 const context=vm.createContext({document:{getElementById:element,createElement:()=>({...dom(),children:[],append(...c){this.children.push(...c);},addEventListener(){}}),documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},location:{hash:'',search:''},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
  performance,XMLHttpRequest:XHR,fetch,btoa:v=>Buffer.from(v,'binary').toString('base64'),setTimeout:cb=>{queueMicrotask(cb);return 1;},setInterval:()=>1,clearInterval:()=>{}});
 vm.runInContext(script,context);
 assert.equal(element('keys-title').textContent,language==='es'?'Importar claves':language==='pt-BR'?'Importar chaves':'Import keys','initial keys card is a title, never an error');
 element('code').value='1234';await callbacks.get('pair:submit')({preventDefault(){}});
 element(kind+'-files').files=[selected];await callbacks.get(kind+'-send:click')();
 assert.equal(writes,1);assert.equal(system.phase,'review');assert.equal(confirmations,0);
 assert.equal(element('system-confirm').disabled,true);assert.match(element('system-versions').textContent,/20\.0\.0/);
 await callbacks.get('system-confirm:click')();assert.equal(confirmations,0,'server still rejects direct unaccepted confirmation');
 element('system-warning-accept').checked=true;callbacks.get('system-warning-accept:change')();assert.equal(element('system-confirm').disabled,false);
 await callbacks.get('system-confirm:click')();assert.equal(confirmations,1);assert.equal(system.phase,'complete');
}

async function libraryScenario(language){
 const elements=new Map(),requests=[];
 const make=tag=>{const n={...dom(),tag,value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},
  addEventListener:(event,callback)=>{n.listeners[event]=callback;},
  append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;}};return n;};
 const element=id=>{if(!elements.has(id))elements.set(id,make('#'+id));return elements.get(id);};
 const click=n=>n.listeners.click();
 const app='0100000000010000',item='d'.repeat(64),upload='e'.repeat(32),length=3*1048576+5;
 const ps2='ff00000000000001';
 let games=[{id:app,name:'Game',developer:'Dev',version:'1.0.0',removable:true,platform:'switch'},{id:ps2,name:'PS2 Game',developer:'PlayStation 2',version:'',removable:false,platform:'ps2'}],contents=[{id:item,kind:'update',name:'Update',version:'1.0.1',bytes:1048576,internal:true}];
 let removal={serial:0,game:'',content:'',phase:'',error:''},content={},revision=1;
 const response=(status,data={},headers={})=>({status,ok:status>=200&&status<300,json:async()=>JSON.parse(JSON.stringify(data)),headers:{get:k=>headers[k]??null}});
 let renamed=null;
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'test-session'});
  assert.equal(request.headers.Authorization,'Bearer test-session');requests.push((request.method||'GET')+' '+url);
  // The console runs a queued deletion before the next status read.
  if(url==='/api/v1/status'){
   if(removal.phase==='pending'){removal={...removal,phase:'complete'};
    if(removal.content)contents=contents.filter(c=>c.id!==removal.content);else{games=games.filter(g=>g.id!==removal.game);revision++;}}
   return response(200,{uploads:true,transfer:{},library:true,content,install:{done:0,total:0},removal});
  }
  if(url==='/api/v1/library')return response(200,{revision,games});
  if(request.method==='POST'&&url.endsWith('/name')){renamed=JSON.parse(request.body).name;return response(204,{});}
  if(url.endsWith('/cover'))return response(404,{error:'cover'});
  if(url==='/api/v1/library/'+app+'/content')return response(200,{contents});
  if(request.method==='DELETE'&&url.startsWith('/api/v1/library/'+app)){
   const id=url.split('/content/')[1]||'';removal={serial:removal.serial+1,game:app,content:id,phase:'pending',error:''};return response(202,{removal});
  }
  if(url==='/api/v1/content/uploads'){
   const metadata=Object.fromEntries(request.headers['Upload-Metadata'].split(',').map(s=>{const [key,b64]=s.split(' ');return[key,Buffer.from(b64,'base64').toString('utf8')];}));
   assert.equal(metadata.kind,'update');assert.equal(metadata.application,app);assert.equal(metadata.filename,'patch.nsp');
   content={id:upload,name:metadata.filename,fingerprint:metadata.fingerprint,tag:'update:'+app,length,offset:0,received:0,phase:'receiving',busy:true,available:true};
   return response(201,{}, {Location:'/api/v1/content/uploads/'+upload});
  }
  if(request.method==='HEAD')return response(200,{}, {'Upload-Offset':String(content.offset)});
  if(url.endsWith('/finish')){assert.equal(content.offset,length);content={...content,phase:'complete',busy:false};
   contents=[...contents,{id:'f'.repeat(64),kind:'update',name:'Update',version:'1.0.2',bytes:length,internal:true}];return response(204);}
  throw Error('unexpected library request '+url);
 };
 class XHR{
  open(method,url){assert.equal(method,'PATCH');assert.equal(url,'/api/v1/content/uploads/'+upload);this.headers={};}
  setRequestHeader(k,v){this.headers[k]=v;}
  getResponseHeader(k){return k==='Upload-Offset'?String(content.offset):null;}
  send(blob){assert.equal(Number(this.headers['Upload-Offset']),content.offset);content.offset+=blob.size;content.received=content.offset;queueMicrotask(()=>{this.status=204;this.onload();});}
 }
 const file={name:'patch.nsp',size:length,lastModified:1,slice:(start,end=length)=>({size:end-start,arrayBuffer:async()=>new Uint8Array(end-start).buffer})};
 const context=vm.createContext({document:{getElementById:element,createElement:make,documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},location:{hash:'',search:''},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
  performance,XMLHttpRequest:XHR,fetch,URL:{createObjectURL:()=>'blob:x',revokeObjectURL(){}},btoa:v=>Buffer.from(v,'binary').toString('base64'),
  setTimeout:(cb,ms)=>{if(!(ms>=6000))queueMicrotask(cb);return 1;},clearTimeout:()=>{},setInterval:()=>1,clearInterval:()=>{}});
 vm.runInContext(script,context);
 element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});
 await delay();
 assert.equal(element('upload').hidden,true);assert.equal(element('library').hidden,false);assert.equal(element('games').children.filter(c=>c.id!=='games-add').length,2);
 // The + card comes first; each game's card has a pencil and, when it can be deleted, a bin that asks first.
 assert.equal(element('games').children[0].id,'games-add');
 {const tile=element('games').children.filter(c=>c.id!=='games-add')[0],tools=tile.children[1];
  assert.equal(tools.className,'tile-tools');assert.equal(tools.children.length,2);
  click(tools.children[1]);await delay();assert.equal(element('delete-box').hidden,false);assert.match(element('delete-title').textContent,/Game/);
  click(element('delete-no'));await delay();assert.equal(element('delete-box').hidden,true);
  assert.ok(!requests.some(r=>r.startsWith('DELETE')),'the bin never deletes without its confirmation');}
 click(element('games').children.filter(c=>c.id!=='games-add')[1]);await delay();
 assert.equal(element('game-name').textContent,'PS2 Game');
 // The pencil's editor: the name goes to the console, and an empty one is refused here.
 assert.equal(element('game-rename').value,'PS2 Game');
 element('game-rename').value='  ';click(element('game-rename-save'));await delay();assert.equal(renamed,null);
 element('game-rename').value='Meu Jogo';click(element('game-rename-save'));await delay();
 assert.equal(renamed,'Meu Jogo');assert.ok(requests.some(r=>r.startsWith('POST ')&&r.endsWith('/name')));
 assert.equal(element('switch-game-tools').hidden,true);
 assert.equal(element('ps2-game-tools').hidden,false);
 assert.equal(element('game-remove').hidden,true);
 assert.ok(!requests.some(r=>r.includes(ps2+'/content')||r.includes(ps2+'/save')));
 click(element('game-back'));await delay();
 click(element('games').children.filter(c=>c.id!=='games-add')[0]);await delay();
 assert.equal(element('switch-game-tools').hidden,false);assert.equal(element('ps2-game-tools').hidden,true);
 assert.equal(element('game').hidden,false);assert.equal(element('game-name').textContent,'Game');assert.equal(element('items').children.length,1);
 // One press arms the deletion; only the second sends it.
 let remove=()=>element('items').children[0].children[1].children.at(-1);
 await click(remove());assert.ok(!requests.some(r=>r.startsWith('DELETE')),'first press never deletes');
 await click(remove());assert.ok(requests.includes('DELETE /api/v1/library/'+app+'/content/'+item));
 await delay();assert.equal(element('items').children[0].tag,'li');assert.equal(element('items').children[0].className,'empty');
 assert.notEqual(element('library-note').textContent,'');
 element('content-files').files=[file];await click(element('content-send'));await delay();
 assert.equal(content.phase,'complete');assert.equal(element('items').children.length,1,'installed update is listed');
 await click(element('game-remove'));assert.ok(!requests.includes('DELETE /api/v1/library/'+app));
 await click(element('game-remove'));assert.ok(requests.includes('DELETE /api/v1/library/'+app));
 await delay();assert.equal(element('game').hidden,true);assert.equal(element('library-list').hidden,false);assert.equal(element('games').children.filter(c=>c.id!=='games-add').length,1);
 assert.equal(element('games').children.filter(c=>c.id!=='games-add')[0].children[0].children[1].textContent,'PS2 Game');
}
async function saveScenario(language){
 const elements=new Map(),requests=[],links=[];
 const make=tag=>{const n={...dom(),tag,value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},
  addEventListener:(event,callback)=>{n.listeners[event]=callback;},click(){links.push(n);},
  append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;}};return n;};
 const element=id=>{if(!elements.has(id))elements.set(id,make('#'+id));return elements.get(id);};
 const click=n=>n.listeners.click();
 const app='0100000000010000',upload='e'.repeat(32);
 let poll;
 let content={},refuse='',exported={status:200,body:'PK\x05\x06'};
 const response=(status,data={},headers={})=>({status,ok:status>=200&&status<300,json:async()=>JSON.parse(JSON.stringify(data)),
  blob:async()=>new Blob([data]),headers:{get:k=>headers[k]??null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'test-session'});
  assert.equal(request.headers.Authorization,'Bearer test-session');requests.push((request.method||'GET')+' '+url);
  if(url==='/api/v1/status')return response(200,{uploads:true,transfer:{busy:exported.busy},library:true,content,install:{done:0,total:0},removal:{serial:0,phase:''}});
  if(url==='/api/v1/library')return response(200,{revision:1,games:[{id:app,name:'Game',developer:'Dev',version:'1.0.0',removable:true}]});
  if(url.endsWith('/cover'))return response(404,{error:'cover'});
  if(url==='/api/v1/library/'+app+'/content')return response(200,{contents:[]});
  if(url==='/api/v1/library/'+app+'/save')return exported.status===200?response(200,exported.body):response(exported.status,{error:exported.error});
  if(url==='/api/v1/content/uploads'){
   const metadata=Object.fromEntries(request.headers['Upload-Metadata'].split(',').map(s=>{const [key,b64]=s.split(' ');return[key,Buffer.from(b64,'base64').toString('utf8')];}));
   assert.equal(metadata.kind,'save');assert.equal(metadata.application,app);assert.equal(metadata.filename,'mi partida.zip');
   content={id:upload,name:metadata.filename,fingerprint:metadata.fingerprint,tag:'save:'+app,length:Number(request.headers['Upload-Length']),offset:0,received:0,phase:'receiving',busy:true,available:true};
   return response(201,{}, {Location:'/api/v1/content/uploads/'+upload});
  }
  if(request.method==='DELETE'&&url==='/api/v1/content/uploads/'+upload){content={};return response(204);}
  if(request.method==='HEAD')return response(200,{}, {'Upload-Offset':String(content.offset)});
  if(url.endsWith('/finish')){assert.equal(content.offset,content.length);
   content=refuse?{...content,phase:'paused',busy:false,error:refuse}:{...content,phase:'complete',busy:false};return response(204);}
  throw Error('unexpected save request '+url);
 };
 class XHR{
  open(method,url){assert.equal(method,'PATCH');assert.equal(url,'/api/v1/content/uploads/'+upload);this.headers={};}
  setRequestHeader(k,v){this.headers[k]=v;}
  getResponseHeader(k){return k==='Upload-Offset'?String(content.offset):null;}
  send(blob){assert.equal(Number(this.headers['Upload-Offset']),content.offset);content.offset+=blob.size;content.received=content.offset;queueMicrotask(()=>{this.status=204;this.onload();});}
 }
 const fileOf=(name,bytes)=>{const blob=new Blob([Buffer.from(bytes)]);return{name,size:blob.size,lastModified:1,slice:(a,b)=>blob.slice(a,b)};};
 const zip=fileOf('mi partida.zip',[0x50,0x4B,0x03,0x04,...Array(60).fill(7)]);
 const context=vm.createContext({document:{getElementById:element,createElement:make,documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},location:{hash:'',search:''},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
  performance,XMLHttpRequest:XHR,fetch,URL:{createObjectURL:()=>'blob:x',revokeObjectURL(){}},btoa:v=>Buffer.from(v,'binary').toString('base64'),
  setTimeout:(cb,ms)=>{if(!(ms>=6000))queueMicrotask(cb);return 1;},clearTimeout:()=>{},setInterval:callback=>{poll=callback;return 1;},clearInterval:()=>{}});
 vm.runInContext(script,context);
 element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});
 await delay();click(element('games').children.filter(c=>c.id!=='games-add')[0]);await delay();
 click(element('kind-save'));await delay();
 assert.equal(element('save-pane').hidden,false);assert.equal(element('items').hidden,true);assert.equal(element('content-zone').hidden,true);
 assert.notEqual(element('kind-save').textContent,'');assert.notEqual(element('save-warning').textContent,'');
 // The guide names this game's folder.
 click(element('save-help-toggle'));assert.equal(element('save-help').hidden,false);
 assert.match(element('save-tree').textContent,/0100000000010000\//);assert.match(element('save-tree').textContent,/├─/);
 const error=()=>({shown:!element('save-error').hidden,text:element('save-error-text').textContent,help:!element('save-error-help').hidden});
 // Checked in the browser: nothing is uploaded.
 const before=requests.length,messages=new Set();
 for(const [file,help] of [[null,false],[fileOf('juego.nsp',[1,2,3,4]),true],[fileOf('partida.zip',[]),false],
  [fileOf('partida.zip',[0x3C,0x68,0x74,0x6D,0x6C,0x3E,0,0]),true],[{name:'grande.7z',size:2**30+1,slice:()=>{throw Error('read');}},false]]){
  element('save-file').files=file?[file]:[];await click(element('save-send'));
  const e=error();assert.ok(e.shown&&e.text,'precheck error shown');assert.equal(e.help,help,'guide link on structural errors');messages.add(e.text);
 }
 assert.equal(messages.size,5,'each precheck has its own message');
 assert.ok(!requests.slice(before).some(r=>r.includes('/content/uploads')),'prechecks never upload');
 element('save-file').listeners.change();assert.equal(element('save-error').hidden,true,'a new file clears the error');
 // Refused by the console: the page says which game it found and drops the upload.
 refuse='wrong_game:0100FFFF00000000';element('save-file').files=[zip];await click(element('save-send'));await delay();
 let e=error();assert.ok(e.shown&&e.help);assert.match(e.text,/0100FFFF00000000/);assert.match(e.text,/0100000000010000\//);
 assert.ok(requests.includes('DELETE /api/v1/content/uploads/'+upload),'refused save discarded');
 refuse='encrypted';element('save-file').files=[zip];await click(element('save-send'));await delay();
 e=error();assert.ok(e.shown&&!e.help&&!/0100FFFF/.test(e.text));
 refuse='';element('save-file').files=[zip];await click(element('save-send'));await delay();
 assert.equal(element('save-error').hidden,true);assert.notEqual(element('library-note').textContent,'');assert.equal(content.phase,'complete');
 // An unrelated upload blocks library writes, but the save can still be downloaded.
 exported.busy=true;await poll();
 assert.equal(element('save-send').disabled,true);
 assert.equal(element('save-download').disabled,false);
 await click(element('save-download'));await delay();
 assert.equal(links.length,1);assert.equal(links[0].download,'0100000000010000-save.zip');assert.equal(element('save-error').hidden,true);
 exported={status:404,error:'no_save'};await click(element('save-download'));await delay();
 e=error();assert.ok(e.shown&&e.text&&!e.help);assert.equal(links.length,1);
}
async function amiiboScenario(language,empty=false){
 const elements=new Map(),requests=[];
 const make=tag=>{const n={...dom(),tag,value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},
  addEventListener:(event,callback)=>{n.listeners[event]=callback;},
  append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;}};return n;};
 const element=id=>{if(!elements.has(id))elements.set(id,make('#'+id));return elements.get(id);};
 const click=n=>n.listeners.click();
 const stored=new Map(empty?[]:[['old.bin',new Uint8Array(540)]]);let key=false,body;
 const response=(status,data={})=>({status,ok:status>=200&&status<300,json:async()=>JSON.parse(JSON.stringify(data)),headers:{get:()=>null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'test-session'});
  assert.equal(request.headers.Authorization,'Bearer test-session');requests.push((request.method||'GET')+' '+url);
  if(url==='/api/v1/status')return response(200,{uploads:true,transfer:{},amiibo:true});
  if(url==='/api/v1/amiibo')return response(200,{files:[...stored].map(([name,bytes])=>({name,bytes:bytes.byteLength})),key});
  const [path,query]=url.split('?'),params=new URLSearchParams(query);
  if(path==='/api/v1/amiibo/files'){
   const name=params.get('name');
   if(request.method==='DELETE'){stored.delete(name);return response(204);}
   assert.equal(request.headers['Content-Type'],'application/octet-stream');body=request.body;
   if(request.body.byteLength!==540)return response(400,{error:'not_amiibo'});
   if(stored.has(name)&&params.get('replace')!=='1')return response(409,{error:'exists'});
   stored.set(name,request.body);return response(201);
  }
  if(path==='/api/v1/amiibo/key'){
   if(request.method==='DELETE'){key=false;return response(204);}
   if(request.body.byteLength!==160)return response(400,{error:'not_key'});
   key=true;return response(204);
  }
  throw Error('unexpected amiibo request '+url);
 };
 const fileOf=(name,size)=>({name,size,arrayBuffer:async()=>new ArrayBuffer(size)});
 const context=vm.createContext({document:{getElementById:element,createElement:make,documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},location:{hash:'',search:''},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
  performance,fetch,URL:{createObjectURL:()=>'blob:x',revokeObjectURL(){}},btoa:v=>Buffer.from(v,'binary').toString('base64'),
  setTimeout:(cb,ms)=>{if(!(ms>=6000))queueMicrotask(cb);return 1;},clearTimeout:()=>{},setInterval:()=>1,clearInterval:()=>{}});
 vm.runInContext(script,context);
 assert.ok(!header.includes('id="tab-amiibo"'),'amiibo is part of the Switch section, not a tab of its own');
 assert.ok(/id="cat-amiibo"[^>]* hidden/.test(header)&&/id="view-amiibo"[^>]* hidden/.test(header),'not offered before pairing');
 assert.notEqual(element('amiibo-intro').textContent,'');
 element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});
 assert.equal(element('cat-amiibo').hidden,false);assert.equal(element('view-system').hidden,true);
 click(element('tab-system'));click(element('cat-amiibo'));await delay();
 assert.equal(element('cat-switch').ariaSelected,'true');assert.equal(element('switch-nav').hidden,false);assert.equal(element('system-upload').hidden,true);
 assert.equal(element('view-amiibo').hidden,false);assert.equal(element('view-content').hidden,true);
 // With nothing to manage it opens on adding; with something, on the list.
 assert.equal(element('amiibo-pane-add').hidden,!empty);assert.equal(element('amiibo-pane-list').hidden,empty);assert.equal(element('amiibo-pane-key').hidden,true);
 assert.equal(element('amiibo-tools').hidden,empty);
 if(empty)return;
 assert.equal(element('amiibo-items').children.length,1);assert.equal(element('amiibo-key-remove').hidden,true);
 const noKey=element('amiibo-key-status').textContent;assert.notEqual(noKey,'');
 // Nothing chosen: says so and sends nothing.
 const before=requests.length;await click(element('amiibo-send'));await click(element('amiibo-key-send'));
 assert.equal(requests.length,before);assert.notEqual(element('amiibo-note').textContent,'');
 // One bad file does not stop the others; a file too big never leaves the browser.
 element('amiibo-files').files=[fileOf('uno á.bin',540),fileOf('malo.bin',16),fileOf('grande.bin',5000),fileOf('old.bin',540),fileOf('dos.bin',540)];
 await click(element('amiibo-send'));await delay();
 assert.ok(stored.has('uno á.bin')&&stored.has('dos.bin'),'good files stored');assert.ok(!stored.has('malo.bin'));
 assert.ok(requests.includes('POST /api/v1/amiibo/files?name=uno%20%C3%A1.bin'),'name encoded');
 assert.ok(!requests.some(r=>r.includes('grande')),'oversized file not sent');
 const results=element('amiibo-results').children;assert.equal(results.length,5);
 const detail=i=>results[i].children[0].children[1].textContent;
 assert.equal(detail(0),detail(4));assert.notEqual(detail(1),detail(0));assert.equal(detail(1),detail(2));
 // Only the taken name offers to replace, and it takes that press.
 assert.equal(results.filter(r=>r.children.length>1).length,1);assert.ok(!requests.some(r=>r.includes('replace=1')));
 assert.equal(element('amiibo-items').children.length,3);assert.equal(element('amiibo-picked').textContent,'');
 await click(results[3].children[1]);await delay();
 assert.ok(requests.includes('POST /api/v1/amiibo/files?name=old.bin&replace=1'));
 assert.equal(element('amiibo-results').children[3].children.length,1,'replaced: nothing left to confirm');
 // One press arms a deletion; only the second sends it.
 const row=name=>element('amiibo-items').children.find(r=>r.children[0].children[0].textContent===name);
 await click(row('dos.bin').children[1]);assert.ok(stored.has('dos.bin'),'first press never deletes');
 await click(row('dos.bin').children[1]);await delay();
 assert.ok(!stored.has('dos.bin'));assert.equal(row('dos.bin'),undefined);
 // Managing a long list: A-Z by default, numbers in order, search ignoring case and accents.
 for(const name of ['Zeta.bin','Figura 10.bin','Figura 2.bin','Piñón.bin'])stored.set(name,new Uint8Array(540));
 click(element('cat-amiibo'));await delay();
 const names=()=>element('amiibo-items').children.map(r=>r.children[0].children[0].textContent);
 const search=async text=>{element('amiibo-search').value=text;await element('amiibo-search').listeners.input();};
 assert.deepEqual(Array.from(names()),['Figura 2.bin','Figura 10.bin','old.bin','Piñón.bin','uno á.bin','Zeta.bin']);
 const total=element('amiibo-count').textContent;assert.ok(total.startsWith('6'),total);
 click(element('amiibo-sort'));assert.equal(names()[0],'Zeta.bin');click(element('amiibo-sort'));assert.equal(names()[0],'Figura 2.bin');
 await search('PINON');assert.deepEqual(Array.from(names()),['Piñón.bin']);assert.ok(element('amiibo-count').textContent.startsWith('1 '));assert.ok(element('amiibo-count').textContent.includes('6'));
 // The search survives a removal, and a press only arms the row it was pressed on.
 await search('figura');await click(row('Figura 2.bin').children[1]);await click(row('Figura 2.bin').children[1]);await delay();
 assert.ok(!stored.has('Figura 2.bin'));assert.deepEqual(Array.from(names()),['Figura 10.bin']);
 await search('nada');assert.equal(element('amiibo-items').children[0].children.length,0,'no match: a message, no rows');assert.notEqual(element('amiibo-items').children[0].textContent,'');
 await search('');assert.equal(names().length,5);
 for(const name of ['Zeta.bin','Figura 10.bin','Piñón.bin'])stored.delete(name);click(element('cat-amiibo'));await delay();
 // Each part is on its own: the list, the upload and the key are never shown together.
 const shown=()=>['list','add','key'].filter(pane=>!element('amiibo-pane-'+pane).hidden);
 assert.deepEqual(Array.from(shown()),['list']);
 click(element('amiibo-tab-add'));assert.deepEqual(Array.from(shown()),['add']);assert.equal(element('amiibo-tab-add').ariaSelected,'true');
 click(element('amiibo-tab-key'));assert.deepEqual(Array.from(shown()),['key']);
 // The key: refused with its reason, then installed, then removed in two presses.
 element('amiibo-key-file').files=[fileOf('key_retail.bin',10)];await click(element('amiibo-key-send'));await delay();
 assert.equal(key,false);const refused=element('amiibo-note').textContent;assert.notEqual(refused,'');
 element('amiibo-key-file').files=[fileOf('key_retail.bin',160)];await click(element('amiibo-key-send'));await delay();
 assert.equal(key,true);assert.notEqual(element('amiibo-note').textContent,refused);
 assert.notEqual(element('amiibo-key-status').textContent,noKey);assert.equal(element('amiibo-key-remove').hidden,false);
 await click(element('amiibo-key-remove'));assert.equal(key,true,'first press never deletes');
 await click(element('amiibo-key-remove'));await delay();
 assert.equal(key,false);assert.equal(element('amiibo-key-status').textContent,noKey);assert.equal(element('amiibo-key-remove').hidden,true);
 // Back to another tab: the section hides.
 click(element('cat-logs'));assert.equal(element('view-amiibo').hidden,true);click(element('tab-games'));assert.equal(element('view-system').hidden,true);assert.equal(element('upload').hidden,false);
}
async function navigationScenario(language){
 let wizard;
 const open=async status=>{
  const elements=new Map();
  wizard={cards:{'Mcd001.ps2':new Uint8Array(8192*1024).fill(255),'Mcd002.ps2':new Uint8Array(8192*1024).fill(255)},uploads:[],downloads:[],archived:[]};
  const make=tag=>{const n={...dom(),tag,value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},
   addEventListener:(event,callback)=>{n.listeners[event]=callback;},
   append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;},remove(){},
   querySelectorAll:selector=>n.children.flatMap(c=>[...(selector.startsWith('.')&&c.className===selector.slice(1)?[c]:[]),...c.querySelectorAll(selector)])};return n;};
  const element=id=>{if(!elements.has(id))elements.set(id,make('#'+id));return elements.get(id);};
  const response=data=>({status:200,ok:true,json:async()=>JSON.parse(JSON.stringify(data)),headers:{get:()=>null}});
  const fetch=async (url,options)=>url.startsWith('/api/v1/ps2/cards/archive?')?(()=>{const name=decodeURIComponent(url.split('name=')[1].split('&')[0]);assert.equal(options.method,'POST');assert.match(url,/revision=[a-f0-9]{64}$/);wizard.archived.push(name);delete wizard.cards[name];return response({backup:'.arara-backups/removed-test/'+name});})():url==='/api/v1/pair'?response({session:'test-session'}):url==='/api/v1/status'?response(status):
   url==='/api/v1/ps2/cards'?response({cards:Object.entries(wizard.cards).map(([name,bytes])=>({name,bytes:bytes.length,folder:false}))}):url.startsWith('/api/v1/ps2/cards/file?name=')?{...response({}),arrayBuffer:async()=>wizard.cards[decodeURIComponent(url.split('=')[1])].slice().buffer}:
   url==='/api/v1/library'?response({revision:1,games:[{id:'0100000000010000',name:'Game',removable:true},{id:'ff00000000000001',name:'PS2 CHD',developer:'PlayStation 2',platform:'ps2',removable:false},{id:'ff00000000000002',name:'PS2 ISO',developer:'PlayStation 2',platform:'ps2',removable:false}]}):response({contents:[]});
  const context=vm.createContext({document:{getElementById:element,createElement:make,documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){},appendChild(){}}},navigator:{language},location:{hash:'',search:''},URLSearchParams,TextEncoder,Uint8Array,Uint32Array,DataView,
   performance,fetch,wizard,Blob,File:class{constructor(parts,name){this.bytes=parts[0];this.name=name;}},URL:{createObjectURL:blob=>{wizard.downloads.push(blob);return 'blob:x';},revokeObjectURL(){}},btoa:v=>Buffer.from(v,'binary').toString('base64'),
   setTimeout:(cb,ms)=>{if(!(ms>=6000))queueMicrotask(cb);return 1;},clearTimeout:()=>{},setInterval:()=>1,clearInterval:()=>{}});
  vm.runInContext(script,context);
  vm.runInContext(`sendFile=async(file,name,target)=>{wizard.uploads.push({name,target});wizard.cards[name]=file.bytes.slice();}`,context);
  element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});await delay();
  return element;
 };
 const click=n=>n.listeners.click();
 // Nothing uploading: the library comes first and importing is one press away, without its controls.
 let page=await open({uploads:true,transfer:{},library:true,ps2_card_export:true,system_supported:true,system:{phase:'idle',available:true},logs:{supported:true}});
 assert.equal(page('library').hidden,false);assert.equal(page('upload').hidden,true);assert.equal(page('games').children[0].id,'games-add','the + card adds games');
 assert.equal(page('ps2-import').hidden,true);assert.equal(page('cat-ps2').hidden,false);
 click(page('tab-system'));assert.equal(page('system-check').hidden,false);assert.ok(page('check-list').children.length>=1,'the checklist lists the emulators');click(page('cat-ps2'));assert.equal(page('view-content').hidden,true);assert.equal(page('ps2-import').hidden,false);assert.equal(page('system-upload').hidden,true);
 click(page('cat-keys'));assert.equal(page('ps2-import').hidden,true);assert.equal(page('system-upload').hidden,false);
 click(page('tab-games'));assert.equal(page('view-content').hidden,false);
 click(page('library-add'));assert.equal(page('files').accept,'');assert.equal(page('upload').hidden,false);assert.equal(page('library').hidden,true);assert.equal(page('upload-back').hidden,false);
 for(const id of ['pause','discard','rename','upload-panel','name-field'])assert.equal(page(id).hidden,true,id+' waits for an upload');
 page('files').files=[{name:'a.nsp',size:1}];page('files').listeners.change();assert.equal(page('name-field').hidden,false,'one file can be named');
 page('files').files=[{name:'a.nsp',size:1},{name:'b.nsp',size:1}];page('files').listeners.change();assert.equal(page('name-field').hidden,true,'several keep their names');
 click(page('upload-back'));await delay();assert.equal(page('library').hidden,false);assert.equal(page('upload').hidden,true);
 // Games pressed again leaves a game for the library.
 click(page('games').children.filter(c=>c.id!=='games-add')[0]);await delay();assert.equal(page('game').hidden,false);
 for(const id of ['content-pause','content-discard','content-panel'])assert.equal(page(id).hidden,true,id+' waits for an upload');
 click(page('tab-games'));await delay();assert.equal(page('game').hidden,true);assert.equal(page('library-list').hidden,false);
 // PS2 discs appear beside Switch titles; no Switch-specific actions leak into PS2 details.
 assert.equal(page('games').children.filter(c=>c.id!=='games-add').length,3);
 for(const index of [1,2]){
  click(page('games').children.filter(c=>c.id!=='games-add')[index]);await delay();
  assert.equal(page('game').hidden,false);
  assert.match(page('game-name').textContent,/PS2 (CHD|ISO)/);
  assert.equal(page('switch-game-tools').hidden,true);
  assert.equal(page('ps2-game-tools').hidden,false);
  assert.equal(page('game-remove').hidden,true);
  click(page('ps2-game-cards'));assert.equal(page('view-system').hidden,false);assert.equal(page('ps2-import').hidden,false);
  await delay();assert.equal(page('ps2-card-export').hidden,false,'game shortcut opens save assistant');
  click(page('tab-games'));click(page('tab-games'));await delay();
 }
 click(page('games').children.filter(c=>c.id!=='games-add')[0]);await delay();assert.equal(page('switch-game-tools').hidden,false);assert.equal(page('ps2-game-tools').hidden,true);
 click(page('game-back'));
 // System: one pane at a time, the job only with a job.
 click(page('tab-system'));assert.equal(page('view-system').hidden,false);assert.equal(page('view-content').hidden,true);
 assert.equal(page('ps2-import').hidden,false,'last system category stays selected');
 // Guided import: explicit target, local preview, cancel, then confirm.
 await click(page('ps2-wizard-import'));assert.equal(page('ps2-card-items').children.length,2);
 const target=page('ps2-card-items').children[1],actions=target.children[1],detail=target.children[2];
 assert.equal(actions.children.length,1,'import does not expose card export');
 await click(actions.children[0]);
 const drop=detail.children.find(c=>c.className==='drop'),input=drop.children[0],review=detail.children.find(c=>c.className==='ps2-save-review'),buttons=detail.children.find(c=>c.className==='actions');
 const save=new Uint8Array(3072),v=new DataView(save.buffer);
 for(const [i,name,mode,len] of [[0,'BASLUS-99999',0x8427,3],[1,'.',0x8427,0],[2,'..',0x8427,0],[3,'DATA',0x8497,4]]){v.setUint16(i*512,mode,true);v.setUint32(i*512+4,len,true);save.set(Array.from(name,c=>c.charCodeAt(0)),i*512+64);}
 save.set([1,2,3,4],2048);input.files=[{name:'test.psu',size:save.length,arrayBuffer:async()=>save.buffer}];input.listeners.change();
 await click(buttons.children[1]);assert.equal(review.hidden,false);assert.match(review.textContent,/Mcd002\.ps2/);assert.match(review.textContent,/BASLUS-99999/);assert.equal(wizard.uploads.length,0,'preview does not write');
 click(buttons.children[0]);assert.equal(review.hidden,true);assert.equal(wizard.uploads.length,0,'cancel does not write');
 await click(buttons.children[1]);assert.equal(review.hidden,false);
 // Another client or the console changes the card after review. Even a
 // change outside allocated save data invalidates the reviewed revision.
 const unchanged=wizard.cards['Mcd002.ps2'].slice();
 wizard.cards['Mcd002.ps2'][4096]=0;
 await click(buttons.children[1]);assert.equal(wizard.uploads.length,0,'stale review must not send bytes');assert.equal(review.hidden,true);
 wizard.cards['Mcd002.ps2']=unchanged;
 await click(buttons.children[1]);assert.equal(review.hidden,false);await click(buttons.children[1]);
 assert.equal(wizard.uploads.length,1);assert.equal(wizard.uploads[0].name,'Mcd002.ps2');assert.match(wizard.uploads[0].target.tag,/^ps2edit:[a-f0-9]{64}$/);
 assert.ok(wizard.cards['Mcd001.ps2'].every(x=>x===255),'other card unchanged');assert.equal(detail.hidden,true);
 await click(page('ps2-wizard-export'));const exported=page('ps2-card-items').children[1];await click(exported.children[1].children[1]);
 const exportedDetail=exported.children[2];assert.equal(exportedDetail.children.some(c=>c.className==='drop'),false,'export has no import form');
 const row=exportedDetail.children.find(c=>c.className==='items ps2-save-grid').children[0];assert.equal(row.children[1].children.length,1,'export has no delete action');
 await click(row.children[1].children[0]);assert.equal(wizard.downloads.length,1);assert.equal(wizard.uploads.length,1,'export is read-only');
 wizard.cards['Unused.ps2']=new Uint8Array(8192*1024).fill(255);
 await click(page('ps2-cards-list'));const archiveActions=page('ps2-card-items').children[2].children[1];
 await click(archiveActions.children[2]);assert.equal(wizard.archived.length,0,'preview must not remove card');assert.equal(archiveActions.children[3].hidden,false);
 click(archiveActions.children[3]);assert.equal(wizard.archived.length,0,'cancel must not remove card');
 await click(archiveActions.children[2]);await click(archiveActions.children[2]);assert.deepEqual(wizard.archived,['Unused.ps2']);assert.equal(page('ps2-card-items').children.length,2);assert.ok(wizard.cards['Mcd002.ps2']);
 // A console where no PS2 game ever ran: importing a save makes the first card, formatted, and lists it.
 wizard.cards={};wizard.uploads.length=0;
 await click(page('ps2-wizard-export'));assert.equal(wizard.uploads.length,0,'exporting creates nothing');
 await click(page('ps2-wizard-import'));
 assert.deepEqual(wizard.uploads.map(u=>[u.name,u.target.tag]),[['Mcd001.ps2','ps2card']]);
 assert.equal(wizard.cards['Mcd001.ps2'].length,8650752);assert.equal(Buffer.from(wizard.cards['Mcd001.ps2'].slice(0,8)).toString(),'Sony PS2');
 assert.equal(page('ps2-card-items').children.length,1);assert.ok(page('ps2-card-note').textContent.length>20);
 click(page('cat-keys'));assert.equal(page('ps2-import').hidden,true);
 assert.equal(page('keys-pane').hidden,false);assert.equal(page('firmware-pane').hidden,true);assert.equal(page('log-export').hidden,true);
 assert.equal(page('system-panel').hidden,true);assert.equal(page('system-cancel').hidden,true);
 click(page('cat-firmware'));assert.equal(page('keys-pane').hidden,true);assert.equal(page('firmware-pane').hidden,false);
 // Leaving the Switch section and coming back returns to where it was.
 click(page('cat-ps2'));assert.equal(page('switch-nav').hidden,true);click(page('cat-switch'));assert.equal(page('firmware-pane').hidden,false);assert.equal(page('switch-nav').hidden,false);
 // Nothing chosen, nothing to send.
 for(const id of ['keys-send','firmware-send','ps2-import-send'])assert.equal(page(id).disabled,true,id+' waits for a file');
 page('firmware-files').files=[{name:'a.nca',size:1}];click(page('cat-firmware'));assert.equal(page('firmware-send').disabled,false);page('firmware-files').files=[];
 click(page('cat-logs'));assert.equal(page('system-upload').hidden,true);assert.equal(page('log-export').hidden,false);
 // An unfinished upload is reopened with its controls, and the library would say so.
 page=await open({uploads:true,library:true,transfer:{id:'a'.repeat(32),name:'a.nsp',phase:'paused',length:100,received:40,offset:40}});
 assert.equal(page('upload').hidden,false);assert.equal(page('library').hidden,true);
 for(const id of ['pause','discard','rename','upload-panel','name-field'])assert.equal(page(id).hidden,false,id+' with an upload');
 assert.match(page('library-add').textContent,/40 %/);assert.equal(page('cat-ps2').hidden,true);
 page=await open({uploads:true,library:true,ps2_card_export:true,transfer:{id:'b'.repeat(32),name:'a.ps2.iso',phase:'paused',length:100,received:40,offset:40}});
 assert.equal(page('upload').hidden,false);assert.equal(page('files').accept,'.chd,.iso');assert.equal(page('name').value,'a.ps2.iso');
 page=await open({uploads:true,library:true,ps2_card_export:true,transfer:{},content:{id:'c'.repeat(32),tag:'ps2card',phase:'paused'}});
 assert.equal(page('ps2-import').hidden,false);assert.equal(page('ps2-import-kind').value,'ps2card');assert.equal(page('view-content').hidden,true);
 // No system imports: the logs stay reachable. Neither: no tab.
 page=await open({uploads:true,transfer:{},logs:{supported:true}});
 assert.equal(page('tab-system').hidden,false);assert.equal(page('cat-keys').hidden,true);assert.equal(page('cat-logs').hidden,false);assert.equal(page('upload').hidden,false);
 click(page('tab-system'));assert.equal(page('log-export').hidden,false);assert.equal(page('upload-back').hidden,true);
 page=await open({uploads:true,transfer:{}});assert.equal(page('tab-system').hidden,true);assert.equal(page('cat-amiibo').hidden,true);
}
function delay(){return new Promise(resolve=>setImmediate(resolve));}
// What the page touches on any element beyond its own fields.
function dom(){return{click(){},style:{},dataset:{},classList:{add(){},remove(){},toggle(){},contains:()=>false},setAttribute(){},removeAttribute(){},focus(){},append(){},replaceChildren(){},querySelector:()=>null};}

// PS2 cards are downloaded through the authenticated API, not an unprotected link.
assert.ok(header.includes('id="ps2-cards-list"'));
assert.ok(header.includes("api('/api/v1/ps2/cards')"));
assert.ok(header.includes("api('/api/v1/ps2/cards/file?name='+encodeURIComponent(card.name))"));
assert.ok(header.includes('blob.size!==card.bytes'));
assert.ok(header.includes("link.download=card.folder?card.name+'.zip':card.name"));
assert.ok(header.includes("ps2card:'.ps2,.mcr,.mcd,.mc2,.bin,.zip'"));

// Synthetic card filesystem regression: no real save data or native build required.
async function testVerifiedDelete(api){
 const {ps2CardEditor,ps2DeleteVerified}=api;
 const check=(v,msg)=>{if(!v)throw Error(msg);};
 const save=(name,value)=>{
  const b=new Uint8Array(3072),v=new DataView(b.buffer);
  for(const [i,n,mode,len] of [[0,name,0x8427,3],[1,'.',0x8427,0],[2,'..',0x8427,0],[3,'DATA',0x8497,1]]){
   v.setUint16(i*512,mode,true);v.setUint32(i*512+4,len,true);b.set(Array.from(n,c=>c.charCodeAt(0)),i*512+64);
  }
  b[2048]=value;return b;
 };
 const id='BASLUS-12345',other='BASLUS-12346';
 const blank=new Uint8Array(8192*1024).fill(255);
 const initial=ps2CardEditor(blank).importPsu(save(other,42)).bytes;
 const imported=ps2CardEditor(initial).importPsu(save(id,7)).bytes;
 // As mymc writes them (checked against its output): both names of a save's own folder are visible.
 // A hidden ".." left the game one file short, and it said the card was corrupted.
 {
  const dots=image=>{const stride=image.length/8192/2,found=[],u16=o=>image[o]|image[o+1]<<8;
   for(let p=0;p<16384;p++){const o=p*stride;if(image[o+64]===46&&image[o+65]===46&&image[o+66]===0&&(u16(o)&0x8020)===0x8020)found.push(u16(o));}return found.sort();};
  assert.deepEqual(dots(imported),[0x8427,0x8427,0xa426]);
  // A card an earlier version wrote is mended by the next import.
  const old=initial.slice(),stride=old.length/8192/2;
  for(let p=0;p<16384;p++){const o=p*stride;if(old[o+64]===46&&old[o+65]===46&&old[o+66]===0&&old[o]===0x27&&old[o+1]===0x84)old[o]=0x26,old[o+1]=0xa4;}
  if(stride===512)assert.deepEqual(dots(ps2CardEditor(old).importPsu(save(id,7)).bytes),[0x8427,0x8427,0xa426]);
 }
 const catalog=[{name:'Mcd001.ps2',folder:false},{name:'Mcd002.ps2',folder:false}];
 const preserved=ps2CardEditor(imported).exportSave(other).bytes;
 const expectError=async(fn,code)=>{let actual;try{await fn();}catch(e){actual=e.message;}check(actual===code,'expected '+code+', got '+actual);};
 for(const scenario of ['success','unchanged','lost-other','stale','read-failed']){
  const cards=new Map([[catalog[0].name,initial.slice()],[catalog[1].name,imported.slice()]]);
  let calls=0,reads=0;
  const read=async card=>{
   check(card===catalog[1],'wrong card selected');reads++;
   if(scenario==='read-failed'&&reads===2)throw Error('disk');
   const e=ps2CardEditor(cards.get(card.name));e.revision=scenario==='stale'?'new':'old';return e;
  };
  const remove=async()=>{
   calls++;
   if(scenario!=='unchanged'){
    let e=ps2CardEditor(cards.get(catalog[1].name)),out=e.deleteSave(id).bytes;
    if(scenario==='lost-other')out=ps2CardEditor(out).deleteSave(other).bytes;
    cards.set(catalog[1].name,out);
   }
   return {backup:'backup'};
  };
  const run=()=>ps2DeleteVerified(catalog[1],id,'old',read,remove);
  if(scenario==='success'){
   check((await run()).backup==='backup','backup missing');
   const final=ps2CardEditor(cards.get(catalog[1].name));
   check(final.list().join()===other,'wrong save deleted');
   check(final.exportSave(other).bytes.every((v,i)=>v===preserved[i]),'other save changed');
  }else await expectError(run,scenario==='stale'?'ps2_card_changed':'ps2_delete_verify_failed');
  check(calls===(scenario==='stale'?0:1),'unexpected deletion count');
  check(reads===(scenario==='stale'?1:2),'unexpected read count');
  check(cards.size===2&&cards.get(catalog[0].name).every((v,i)=>v===initial[i]),'other card changed or new card created');
 }
 return 5;
}

async function testLibraryRefresh(script){
 const source=script.slice(script.indexOf('let games=[],revision='),script.indexOf('function renderGames(){'));
 const follow=script.slice(script.indexOf('function followLibrary(){'),script.indexOf('function choosePane('));
 const factory=new Function('api','URL','$',source+follow+
 "\nlet session='paired',state={library:true},pane='games';let renders=0;function renderGames(){renders++;}function openGame(){}function libraryReason(e){return e.message;}return {loadLibrary,showCover,followLibrary,setState:s=>state=s,get:()=>({games,revision,renders,covers}),setSession:s=>session=s};");
 const pending=[],elements={games:{children:[]},message:{textContent:''}};
 const api=path=>new Promise((resolve,reject)=>pending.push({path,resolve,reject}));
 const client=factory(api,{createObjectURL:b=>b,revokeObjectURL(){}},id=>elements[id]);
 const check=(ok,msg)=>{if(!ok)throw Error(msg);};
 const flush=async()=>{for(let i=0;i<12;i++)await Promise.resolve();};
 const data=(revision,games)=>({json:async()=>({revision,games})});
 const ps2={id:'ff00000000000001',name:'PS2 CHD',platform:'ps2'},sw={id:'0100000000000000',name:'Switch',platform:'switch'};
 const first=client.loadLibrary(),second=client.loadLibrary();
 pending[1].resolve(data(2,[sw,ps2]));await second;
 pending[0].resolve(data(1,[sw]));await first;
 check(client.get().revision===2&&client.get().games.length===2,'late response erased PS2');
 const art={dataset:{},style:{},textContent:''};elements.games.children=[{children:[art]}];
 client.showCover(art,ps2.id);pending[2].reject(Error('cover'));await flush();
 check(!client.get().covers.has(ps2.id),'failed cover permanently cached');
 const same=client.loadLibrary();pending[3].resolve(data(2,[sw,ps2]));await same;
 check(pending[4].path.endsWith('/'+ps2.id+'/cover'),'missing cover not retried');
 pending[4].resolve({blob:async()=>'blob:retry'});await flush();
 check(art.style.backgroundImage==='url("blob:retry")','retried cover not visible');
 check(client.get().renders===1,'same revision replaced tiles');
 const before=pending.length;client.setState({library:true,transfer:{id:'upload',phase:'complete'}});client.followLibrary();client.followLibrary();
 check(pending.length===before+1&&pending[before].path==='/api/v1/library','completion did not refresh exactly once');
 pending[before].resolve(data(3,[sw,ps2]));await flush();
 const disconnected=client.loadLibrary();client.setSession('');pending[pending.length-1].resolve(data(4,[]));await disconnected;
 check(client.get().revision===3,'old session overwrote catalog');
 return 4;
}

function testPs2CardEditor(editor){
 let count=0;const ok=(v,msg)=>{if(!v)throw Error(msg);count++;};const reject=(fn,code)=>{let error;try{fn();}catch(e){error=e.message;}ok(error===code,'expected '+code+', got '+error);};
 function card(stride=512,full=false){
  const b=new Uint8Array(8192*stride*2),v=new DataView(b.buffer),put16=(o,n)=>v.setUint16(o,n,true),put32=(o,n)=>v.setUint32(o,n,true);
  b.set(Array.from('Sony PS2 Memory Card Format ',c=>c.charCodeAt(0)));put16(40,512);put16(42,2);put16(44,16);put32(48,8192);put32(52,41);put32(56,8135);put32(60,0);put32(64,1023);put32(68,1022);put32(80,8);
  for(let i=0;i<32;i++)put32(208+i*4,0xffffffff);
  b.fill(255,1022*16*stride,1023*16*stride);
  const pos=(c,o)=>c*stride*2+Math.floor(o/512)*stride+o%512;
  for(let i=0;i<32;i++){put32(pos(8,i*4),9+i);for(let j=0;j<256;j++)put32(pos(9+i,j*4),full||i===0&&j===0?0xffffffff:0x7fffffff);}
  for(let i=0;i<2;i++){const at=pos(41,i*512);put16(at,0x8427);put32(at+4,i===0?2:0);b.set(i===0?[46]:[46,46],at+64);}
  if(stride===528){
   const masks=[85,51,15,0,170,204,240],par=x=>{let p=0;while(x){p^=1;x&=x-1;}return p;};
   for(const c of [0,8,...Array.from({length:32},(_,i)=>i+9),41])for(let page=0;page<2;page++){
    const at=(c*2+page)*528;
    for(let k=0;k<4;k++){let a=119,d=127,e=127;for(let i=0;i<128;i++){const n=b[at+k*128+i];for(let j=0;j<7;j++)a^=par(n&masks[j])<<j;if(par(n)){d^=~i;e^=i;}}b.set([a,d&127,e],at+512+k*3);}
   }
  }
  return b;
 }
 function psu(name,data){
  const b=new Uint8Array(2048+Math.ceil(data.length/1024)*1024),v=new DataView(b.buffer);
  for(const [i,n,mode,len] of [[0,name,0x8427,3],[1,'.',0x8427,0],[2,'..',0x8427,0],[3,'data.bin',0x8497,data.length]]){v.setUint16(i*512,mode,true);v.setUint32(i*512+4,len,true);b.set(Array.from(n,c=>c.charCodeAt(0)),i*512+64);}
  b.set(data,2048);return b;
 }
 function sps(name,data){
  const b=new Uint8Array(17+4+12+4+98*2+data.length+4),v=new DataView(b.buffer);
  b.set([13,0,0,0,...Array.from('SharkPortSave',c=>c.charCodeAt(0))]);
  for(const [at,n,mode,len] of [[37,name,0x8427,3],[135,'data.bin',0x8497,data.length]]){
   v.setUint16(at,98,true);b.set(Array.from(n,c=>c.charCodeAt(0)),at+2);v.setUint32(at+66,len,true);v.setUint16(at+78,mode,false);
  }b.set(data,233);return b;
 }
 const first=psu('BASLUS-12345',[1,2,3,4]),second=sps('BASLUS-12346',[7,8,9]);
 for(const stride of [512,528]){
  const base=card(stride),original=base.slice(),ed=editor(base.buffer),one=ed.importPsu(first);
  ok(base.every((n,i)=>n===original[i]),'original mutated');
  const reopen=editor(one.bytes),out=reopen.exportPsu('BASLUS-12345');
  ok(reopen.list().join()==='BASLUS-12345','first save missing');ok(out.slice(2048,2052).join()==='1,2,3,4','PSU data');
  reject(()=>reopen.importPsu(first),'ps2_save_exists');
  const two=reopen.importPsu(second),again=editor(two.bytes);
  ok(again.list().join()==='BASLUS-12345,BASLUS-12346','root extension and SPS');
  ok(again.exportPsu('BASLUS-12346').slice(2048,2051).join()==='7,8,9','SPS payload');
  ok(again.exportPsu('BASLUS-12345').slice(2048,2052).join()==='1,2,3,4','existing save preserved');
  ok(editor(one.bytes).list().length===1,'old snapshot mutated');
 }
 reject(()=>editor(card()).importPsu(first.slice(0,-1)),'ps2_save_format');
 reject(()=>editor(card()).importPsu(psu('../bad',[1])),'ps2_save_format');
 reject(()=>editor(card(512,true)).importPsu(first),'ps2_card_full');
 const ecc=card(528);ecc[41*1056+512]^=1;reject(()=>editor(ecc),'ps2_card_ecc');
 const cycle=card();new DataView(cycle.buffer).setUint32(9*1024,0x80000000,true);reject(()=>editor(cycle),'ps2_card_fat');
 reject(()=>editor(card()).importPsu(second.slice(0,-1)),'ps2_save_format');
 return count;
}
const routing=vm.runInNewContext(script.match(/const isoUnassigned=[^\n]+/)[0]+'\n'+script.slice(script.indexOf('function isoDestination('),script.indexOf("$('files').addEventListener('change'"))+'\n({isoDestination,gameDestination})');
assert.equal(routing.gameDestination('game.iso','game.iso','ps2',true),'game.ps2.iso');
assert.equal(routing.gameDestination('game.ps2.iso','renamed.iso','',false),'renamed.ps2.iso');
assert.equal(routing.gameDestination('game.iso','game.iso','x360',false),'game.x360.iso');
assert.equal(routing.gameDestination('game.chd','game.chd','ps2',true),'game.chd');
assert.throws(()=>routing.gameDestination('game.x360.iso','game.iso','ps2',true),/ps2_game_format/);
assert.throws(()=>routing.gameDestination('game.iso','game.x360.iso','ps2',true),/iso_platform/);
assert.throws(()=>routing.gameDestination('game.iso','game.iso','',false),/iso_platform/);
// PSP, GameCube and Wii discs, and PlayStation and Dreamcast CD images, carry their console in the name.
assert.equal(routing.gameDestination('game.iso','game.iso','psp',false),'game.psp.iso');
assert.equal(routing.gameDestination('game.iso','game.iso','gc',false),'game.gc.iso');
assert.equal(routing.gameDestination('game.iso','game.iso','wii',false),'game.wii.iso');
assert.equal(routing.gameDestination('game.wii.iso','renamed.iso','',false),'renamed.wii.iso');
assert.equal(routing.gameDestination('game.chd','game.chd','',false),'game.chd');
assert.equal(routing.gameDestination('game.chd','game.chd','ps2',false),'game.chd');
assert.equal(routing.gameDestination('game.chd','game.chd','ps1',false),'game.ps1.chd');
assert.equal(routing.gameDestination('game.chd','game.chd','dc',false),'game.dc.chd');
assert.equal(routing.gameDestination('game.psx.chd','renamed.chd','',false),'renamed.ps1.chd');
// A PlayStation disc as one raw image goes as "<game>.ps1.bin", whatever the platform field says.
assert.equal(routing.gameDestination('Crash (USA).bin','Crash (USA).bin','',false),'Crash (USA).ps1.bin');
assert.equal(routing.gameDestination('game.bin','game.bin','ps2',false),'game.ps1.bin');
assert.equal(routing.gameDestination('game.ps1.bin','renamed.bin','',false),'renamed.ps1.bin');
assert.equal(routing.gameDestination('game.PSX.BIN','game.PSX.BIN','',false),'game.ps1.bin');
assert.throws(()=>routing.gameDestination('game.bin','game.chd','',false),/iso_platform/);
assert.throws(()=>routing.gameDestination('game.bin','game.bin','ps2',true),/ps2_game_format/);
assert.equal(routing.gameDestination('game.dc.chd','game.dc.chd','dc',false),'game.dc.chd');
assert.throws(()=>routing.gameDestination('game.chd','game.chd','psp',false),/iso_platform/);
assert.throws(()=>routing.gameDestination('game.dc.chd','game.chd','ps1',false),/iso_platform/);
assert.throws(()=>routing.gameDestination('game.iso','game.iso','dc',false),/iso_platform/);
assert.throws(()=>routing.gameDestination('game.ps1.chd','game.chd','ps2',true),/ps2_game_format/);
assert.throws(()=>routing.gameDestination('game.gc.iso','game.iso','ps2',true),/ps2_game_format/);
const ps2EditorSource=script.slice(script.indexOf('function ps2ParseSaveEntries('),script.indexOf('let ps2ExportBusy=false;'));
const ps2Editor=vm.runInNewContext(ps2EditorSource+'\nps2CardEditor');
{
 const {ps2RenderSaveIcon,ps2IconFilename,ps2IconLoopSeconds}=vm.runInNewContext(ps2EditorSource+'\n({ps2RenderSaveIcon,ps2IconFilename,ps2IconLoopSeconds})');
 const pos=20+3*24+20,model=new Uint8Array(pos+32768),v=new DataView(model.buffer);
 v.setUint32(0,0x10000,true);v.setUint32(4,1,true);v.setUint32(8,7,true);v.setUint32(16,3,true);
 for(const [i,x,y] of [[0,-4096,-4096],[1,4096,-4096],[2,0,4096]]){v.setInt16(20+i*24,x,true);v.setInt16(22+i*24,y,true);v.setInt16(32+i*24,4096,true);}
 for(let i=pos;i<model.length;i+=2)v.setUint16(i,31,true);
 const rgba=ps2RenderSaveIcon(model);assert.equal(rgba.length,96*96*4);assert.ok(rgba.some((x,i)=>i%4===3&&x===255));assert.ok(rgba.some((x,i)=>i%4===0&&x>0));
 const rle=model.slice(0,pos+8),rv=new DataView(rle.buffer);rv.setUint32(8,15,true);rv.setUint32(pos,4,true);rv.setUint16(pos+4,16384,true);rv.setUint16(pos+6,31,true);
 assert.deepEqual(ps2RenderSaveIcon(rle),rgba);assert.equal(ps2RenderSaveIcon(rle.slice(0,-1)),null);
 const sys=new Uint8Array(324);sys.set([80,83,50,68]);sys.set(Array.from('view.ico',c=>c.charCodeAt(0)),260);
 assert.equal(ps2IconFilename(sys),'view.ico');
 const api=vm.runInNewContext(ps2EditorSource+'\n({ps2CardEditor,ps2FolderEditor,ps2BuildStoredZip,ps2PartsToPsu})',{TextEncoder,TextDecoder});
 const ascii=s=>Uint8Array.from(s,c=>c.charCodeAt(0));
 const psu=api.ps2PartsToPsu({name:ascii('BASLUS-ICON'),mode:0x8427,files:[{name:ascii('icon.sys'),mode:0x8497,data:sys},{name:ascii('view.ico'),mode:0x8497,data:model}]});
 for(const stride of [1024,1056]){
  const blank=new Uint8Array(8192*stride).fill(255),card=api.ps2CardEditor(api.ps2CardEditor(blank).importPsu(psu).bytes);
  assert.deepEqual(Array.from(card.details(true)[0].preview),Array.from(rgba),'real icon from raw card');
  assert.equal(card.details()[0].preview,undefined,'metadata only avoids rasterization');
 }
 const zip=api.ps2BuildStoredZip(new Map([['_pcsx2_superblock',{data:new Uint8Array()}]]));
 const folder=api.ps2FolderEditor(api.ps2FolderEditor(zip).importPsu(psu).bytes);
 assert.deepEqual(Array.from(folder.details(true)[0].preview),Array.from(rgba),'real icon from folder card');
 const anim=20+32*3,tex=anim+68,morph=new Uint8Array(tex+32768),mv=new DataView(morph.buffer);
 mv.setUint32(0,0x10000,true);mv.setUint32(4,2,true);mv.setUint32(8,7,true);mv.setUint32(16,3,true);
 for(const [i,x,y] of [[0,-4096,-4096],[1,4096,-4096],[2,0,4096]]){
  const at=20+i*32;mv.setInt16(at,x,true);mv.setInt16(at+2,y,true);mv.setInt16(at+8,x+2048,true);mv.setInt16(at+10,y,true);mv.setInt16(at+20,4096,true);
 }
 mv.setUint32(anim,1,true);mv.setUint32(anim+4,60,true);mv.setFloat32(anim+8,1,true);mv.setUint32(anim+16,2,true);
 for(let shape=0;shape<2;shape++){const at=anim+20+shape*24;mv.setUint32(at,shape,true);mv.setUint32(at+4,2,true);mv.setFloat32(at+8,0,true);mv.setFloat32(at+12,shape?0:1,true);mv.setFloat32(at+16,60,true);mv.setFloat32(at+20,shape?1:0,true);}
 for(let i=tex;i<morph.length;i+=2)mv.setUint16(i,31,true);
 assert.equal(ps2IconLoopSeconds(morph),1);assert.equal(ps2IconLoopSeconds(model),0);
 const first=ps2RenderSaveIcon(morph,0),middle=ps2RenderSaveIcon(morph,.5),last=ps2RenderSaveIcon(morph,1);
 assert.ok(first&&middle&&last);assert.notDeepEqual(first,middle);assert.notDeepEqual(middle,last);
 const malformed=morph.slice();new DataView(malformed.buffer).setFloat32(anim+32,NaN,true);assert.equal(ps2RenderSaveIcon(malformed,.5),null);
 const animPsu=api.ps2PartsToPsu({name:ascii('BASLUS-ANIM'),mode:0x8427,files:[{name:ascii('icon.sys'),mode:0x8497,data:sys},{name:ascii('view.ico'),mode:0x8497,data:morph}]});
 const animCard=api.ps2CardEditor(api.ps2CardEditor(new Uint8Array(8192*1024).fill(255)).importPsu(animPsu).bytes);
 assert.equal(ps2IconLoopSeconds(animCard.details(true)[0].animationModel),1);
 sys.set([46,46,47],260);assert.equal(ps2IconFilename(sys),'');
}
assert.equal(testPs2CardEditor(ps2Editor),22);

/* MAX and CodeBreaker fixture checks: independent arithmetic encoder and Node zlib. */
function encodeLzariTokens(tokens){
 const N=314,Q1=32768,Q2=65536,Q3=98304,Q4=131072;
 const chars=Array.from({length:N+1},(_,i)=>i-1),freq=Array(N+1).fill(1),cum=Array.from({length:N+1},(_,i)=>N-i),pos=Array(4097).fill(0);freq[0]=0;
 for(let i=4096;i>0;i--)pos[i-1]=pos[i]+Math.floor(10000/(200+i));
 let low=0,high=Q4,shifts=0,bits=[];
 const emit=b=>{bits.push(b);while(shifts>0){bits.push(b^1);shifts--;}};
 function encode(s,t){const range=high-low;high=low+Math.floor(range*t[s-1]/t[0]);low+=Math.floor(range*t[s]/t[0]);
 for(;;){if(high<=Q2)emit(0);else if(low>=Q2){emit(1);low-=Q2;high-=Q2;}else if(low>=Q1&&high<=Q3){shifts++;low-=Q1;high-=Q1;}else break;low*=2;high*=2;}}
 for(const token of tokens){const ch=Array.isArray(token)?253+token[0]:token,s=chars.indexOf(ch);encode(s,cum);
  if(cum[0]>=Q1-1){cum[N]=0;for(let i=N;i>0;i--){freq[i]=Math.floor((freq[i]+1)/2);cum[i-1]=cum[i]+freq[i];}}
  let n=s;while(n>1&&freq[n-1]===freq[s])n--;[chars[n],chars[s]]=[chars[s],chars[n]];freq[n]++;for(let i=0;i<n;i++)cum[i]++;
  if(Array.isArray(token))encode(token[1]+1,pos);
 }
 shifts++;emit(low<Q1?0:1);const out=new Uint8Array(Math.ceil(bits.length/8));bits.forEach((b,i)=>out[i>>3]|=b<<(7-i%8));return out;
}
const ps2Codecs=vm.runInNewContext(ps2EditorSource+'\n({ps2LzariDecode,ps2MaxToPsuParts,ps2PartsToPsu,ps2SaveCrc32,ps2NormalizeSave,ps2CbsToPsuParts})',{Blob,DecompressionStream});
assert.equal(Buffer.from(ps2Codecs.ps2LzariDecode(encodeLzariTokens([65,66,67,[6,2]]),9)).toString(),'ABCABCABC');
assert.equal(Buffer.from(ps2Codecs.ps2LzariDecode(encodeLzariTokens([[60,0]]),60)).toString(),' '.repeat(60));
assert.equal(ps2Codecs.ps2SaveCrc32(Buffer.from('123456789')),0xcbf43926);
const maxBody=new Uint8Array(40);new DataView(maxBody.buffer).setUint32(0,4,true);maxBody.set(Buffer.from('data'),4);maxBody.set([1,2,3,4],36);
const maxCompressed=encodeLzariTokens([...maxBody]),maxSave=new Uint8Array(92+maxCompressed.length),maxView=new DataView(maxSave.buffer);
maxSave.set(Buffer.from('Ps2PowerSave'));maxSave.set(Buffer.from('BASLUS-12345'),16);maxView.setUint32(80,maxCompressed.length+4,true);maxView.setUint32(84,1,true);maxView.setUint32(88,40,true);maxSave.set(maxCompressed,92);maxView.setUint32(12,ps2Codecs.ps2SaveCrc32(maxSave,12,16),true);
assert.equal(ps2Codecs.ps2PartsToPsu(ps2Codecs.ps2MaxToPsuParts(maxSave)).slice(2048,2052).join(),'1,2,3,4');
maxSave[maxSave.length-1]^=1;assert.throws(()=>ps2Codecs.ps2MaxToPsuParts(maxSave),/ps2_save_format/);
(async()=>{
 const body=Buffer.alloc(68);body.writeUInt32LE(4,16);body.writeUInt16LE(0x8417,20);body.write('data',32);body.set([5,6,7,8],64);
 const compressed=require('node:zlib').deflateSync(body);
 // Same published CodeBreaker permutation as mymc; independent Node fixture producer.
 const key=Uint8Array.from(script.match(/const state=new Uint8Array\(\[([0-9,]+)\]\),encrypted/)[1].split(',').map(Number));
 let j=0;for(let k=0;k<compressed.length;k++){const i=(k+1)&255;j=(j+key[i])&255;[key[i],key[j]]=[key[j],key[i]];compressed[k]^=key[(key[i]+key[j])&255];}
 const save=Buffer.alloc(124+compressed.length);save.write('CFU\0');save.writeUInt32LE(124,8);save.writeUInt32LE(68,12);save.writeUInt32LE(compressed.length,16);save.write('BASLUS-12345',20);save.writeUInt32LE(0x8427,76);compressed.copy(save,124);
 assert.equal((await ps2Codecs.ps2NormalizeSave(save)).slice(2048,2052).join(),'5,6,7,8');
 save.writeUInt32LE(67,12);await assert.rejects(()=>ps2Codecs.ps2NormalizeSave(save),/ps2_save_format/);
})().catch(error=>{console.error(error);process.exitCode=1;});
assert.ok(header.includes('class="ps2-card-manager"'));
assert.ok(script.includes("actions.className='row-actions'")&&script.includes("drop.className='drop'")&&script.includes("add.className='primary'"));

function testBlankCards(editor){
 let count=0;const assert=(v,m)=>{if(!v)throw Error(m);count++};
 const save=new Uint8Array(3072),v=new DataView(save.buffer);
 for(const [i,n,mode,len] of [[0,"BASLUS-99999",0x8427,3],[1,".",0x8427,0],[2,"..",0x8427,0],[3,"DATA",0x8497,4]]){
  v.setUint16(i*512,mode,true);v.setUint32(i*512+4,len,true);save.set(Array.from(n,c=>c.charCodeAt(0)),i*512+64);
 }save.set([9,8,7,6],2048);
 for(const clusters of [8192,16384,32768,65536])for(const stride of [1024,1056]){
  const blank=new Uint8Array(clusters*stride);blank.fill(255);
  const ed=editor(blank);assert(ed.list().length===0,"blank card");
  const next=ed.importPsu(save);assert(next.bytes.length===blank.length,"size preserved");
  assert(editor(next.bytes).exportPsu("BASLUS-99999").slice(2048,2052).join()==="9,8,7,6","roundtrip");
  assert(blank.every(x=>x===255),"original unchanged");
  const rawStride=stride/2,header=new DataView(next.bytes.buffer);
  const journal=header.getUint32(68,true)*header.getUint16(44,true)*rawStride;
  // Independent MCMAN marker check: FF, not the zeroes of the old formatter.
  assert(next.bytes.subarray(journal,journal+16*rawStride).every(x=>x===255),"erased recovery block");
 }
 for(const stride of [1024,1056]){
  const blank=new Uint8Array(8192*stride);blank.fill(255);
  const raw=editor(blank).importPsu(save).bytes,header=new DataView(raw.buffer);
  const start=header.getUint32(68,true)*header.getUint16(44,true)*(stride/2);
  raw.fill(0,start,start+16*(stride/2));
  let error;try{editor(raw).importPsu(save)}catch(e){error=e.message;}
  assert(error==="ps2_card_journal","old dirty journal must block import");
 }
 const damaged=new Uint8Array(8192*1024);damaged.fill(255);damaged[4096]=0;
 let rejected=false;try{editor(damaged)}catch(e){rejected=e.message==="ps2_card_format"}assert(rejected,"partially erased card rejected");
 return count;
}
assert.equal(testBlankCards(ps2Editor),43);

function testCardDetails(editor){
 let count=0;const ok=(value,what)=>{if(!value)throw Error(what);count++;};
 const blank=new Uint8Array(8192*1056).fill(255),ed=editor(blank),initial=ed.space();
 const icon=new Uint8Array(964);icon.set([80,83,50,68]);icon.set([71,114,97,110,32,84,117,114,105,115,109,111,32,52],192);
 const save=new Uint8Array(1536+512+1024+512+1024),v=new DataView(save.buffer);
 for(const [at,n,mode,len] of [[0,"BASCUS-97328",0x8427,4],[512,".",0x8427,0],[1024,"..",0x8427,0],[1536,"icon.sys",0x8497,icon.length],[3072,"DATA",0x8497,4]]){
  v.setUint16(at,mode,true);v.setUint32(at+4,len,true);save.set(Array.from(n,c=>c.charCodeAt(0)),at+64);
 }save.set([0,1,2,3,12,11,0xea,7],24);save.set(icon,2048);save.set([1,2,3,4],3584);
 const next=editor(ed.importPsu(save).bytes),record=next.details()[0];
 ok(record.id==="BASCUS-97328","id");ok(record.title==="Gran Turismo 4","native title");ok(record.modified==="2026-11-12","date");ok(record.bytes===4096,"allocated bytes");ok(record.files===2,"file count");ok(initial.free-next.space().free===5120,"capacity includes root expansion");ok(initial.total===next.space().total,"capacity stable");
 const changed=save.slice();changed[2048]=0;changed[29]=13;const fallback=editor(editor(blank).importPsu(changed).bytes).details()[0];
 ok(fallback.title===record.id,"title fallback");ok(fallback.modified==="","date fallback");
 // Japanese icon.sys title ("テスト") encoded as Shift-JIS.
 const japanese=save.slice();japanese.fill(0,2048+192,2048+260);japanese.set([0x83,0x65,0x83,0x58,0x83,0x67],2048+192);
 ok(editor(editor(blank).importPsu(japanese).bytes).details()[0].title==="\u30c6\u30b9\u30c8","Shift-JIS title");
 return count;
}
const ps2DetailsEditor=vm.runInNewContext(ps2EditorSource+'\nps2CardEditor',{TextDecoder});
assert.equal(testCardDetails(ps2DetailsEditor),10);

async function testPs2Batch(editor,batch){
 let count=0;const ok=(v,m)=>{if(!v)throw Error(m);count++;};
 const blank=new Uint8Array(8192*1056).fill(255);
 function psu(n,byte){const b=new Uint8Array(3072),v=new DataView(b.buffer);for(const [i,name,mode,len] of [[0,n,0x8427,3],[1,'.',0x8427,0],[2,'..',0x8427,0],[3,'DATA',0x8497,1]]){v.setUint16(i*512,mode,true);v.setUint32(i*512+4,len,true);b.set(Array.from(name,c=>c.charCodeAt(0)),i*512+64);}b[2048]=byte;return {size:b.length,arrayBuffer:async()=>b.buffer};}
 const a=psu("BASLUS-11111",19),b=psu("BASLUS-22222",37),progress=[];
 const r=await batch(editor(blank),[a,b],(i,n)=>progress.push([i,n].join('/'))),check=editor(r.bytes);
 ok(r.names.join()==="BASLUS-11111,BASLUS-22222","batch names");
 ok(check.list().length===2,"single card");
 ok(check.exportPsu(r.names[0])[2048]===19&&check.exportPsu(r.names[1])[2048]===37,"both payloads");
 ok(progress.join()==="0/2,1/2","progress");
 ok(blank.every(n=>n===255),"original unchanged");
 let err;try{await batch(editor(blank),[a,a]);}catch(e){err=e.message;}ok(err==="ps2_save_exists","duplicate batch rejected");
 err='';try{await batch(editor(blank),Array(17).fill(a));}catch(e){err=e.message;}ok(err==="ps2_save_format","limit");
 err='';try{await batch(editor(blank),[a,{size:2,arrayBuffer:async()=>new Uint8Array([1,2]).buffer}]);}catch(e){err=e.message;}ok(err==="ps2_save_format","bad second save rejected");
 ok(blank.every(n=>n===255),"failed batch preserved original");
 return count;
}
const ps2Batch=vm.runInNewContext(ps2EditorSource+'\nps2ImportBatch');
const verifyPublished=vm.runInNewContext(ps2EditorSource+'\nps2VerifyPublishedCard');
{
 const make=(bytes)=>({list:()=>['A'],exportSave:()=>({bytes:Uint8Array.from(bytes)})});
 assert.equal(verifyPublished(make([1,2]),make([1,2])),true);
 assert.equal(verifyPublished(make([1,2]),make([1,3])),false);
 const entry=name=>{const e=new Uint8Array(512);e.set(Array.from(name,c=>c.charCodeAt(0)),64);return e;};
 const a={e:entry('A'),data:Uint8Array.from([1])},b={e:entry('B'),data:Uint8Array.from([2])};
 const folder=children=>({list:()=>['SAVE'],readTree:()=>({e:entry('SAVE'),children})});
 assert.equal(verifyPublished(folder([a,b]),folder([b,a]),true),true);
 assert.equal(verifyPublished(folder([a,b]),folder([b,{...a,data:Uint8Array.from([9])}]),true),false);
}
testPs2Batch(ps2Editor,ps2Batch).then(n=>assert.equal(n,9)).catch(error=>{console.error(error);process.exitCode=1;});

assert.ok(script.includes("if(mode!=='import')actions.append(button)"));
assert.ok(script.includes('if(card.folder||card.bytes!==131072)actions.append(manage)'));
assert.ok(script.includes("blob.type.includes('zip')"));

async function testFolderCards(api){
 const {ps2FolderEditor,ps2PartsToPsu,ps2ImportBatch,ps2SaveCrc32,ps2ParseSaveEntries}=api;let count=0;const ok=(v,m)=>{if(!v)throw Error(m);count++;};
 // Independent minimal ZIP fixture with one zero-byte marker.
 const name="_pcsx2_superblock",n=name.length,zip=new Uint8Array(30+n+46+n+22),v=new DataView(zip.buffer),w16=(o,x)=>v.setUint16(o,x,true),w32=(o,x)=>v.setUint32(o,x,true),str=(o,s)=>zip.set(Array.from(s,c=>c.charCodeAt(0)),o);
 w32(0,0x04034b50);w16(4,20);w16(6,0x800);w16(26,n);str(30,name);
 const c=30+n;w32(c,0x02014b50);w16(c+4,20);w16(c+6,20);w16(c+8,0x800);w16(c+28,n);str(c+46,name);
 const e=c+46+n;w32(e,0x06054b50);w16(e+8,1);w16(e+10,1);w32(e+12,46+n);w32(e+16,c);
 const original=zip.slice(),ed=ps2FolderEditor(zip);ok(ed.list().length===0&&ed.space()===null,"empty folder");
 function save(id,value){
  const data=ps2PartsToPsu({name:Uint8Array.from(id,c=>c.charCodeAt(0)),mode:0x8427,files:[{name:Uint8Array.from([68,65,84,65]),mode:0x8497,data:new Uint8Array([value])}]});
  new DataView(data.buffer).setUint32(1536+32,0x12345678,true);
  return {size:data.length,arrayBuffer:async()=>data.buffer};
 }
 const a=save("BASLUS-12345",9),b=save("BASLUS-12346",8);
 const r=await ps2ImportBatch(ed,[a,b],()=>{},true),reopen=ps2FolderEditor(r.bytes);
 ok(reopen.list().length===2,"two saves");
 ok(reopen.exportPsu("BASLUS-12345")[2048]===9,"first data");
 ok(reopen.exportPsu("BASLUS-12346")[2048]===8,"second data");
 ok(new DataView(reopen.exportPsu("BASLUS-12345").buffer).getUint32(1536+32,true)===0x12345678,"raw attributes");
 ok(reopen.details().every(x=>x.files===1),"metadata hidden");
 ok(zip.every((x,i)=>x===original[i]),"original preserved");
 let error;try{reopen.importPsu(await a.arrayBuffer())}catch(e){error=e.message}ok(error==="ps2_save_exists","duplicate");
 const corrupt=r.bytes.slice();corrupt[50]^=1;error='';try{ps2FolderEditor(corrupt)}catch(e){error=e.message}ok(error==="ps2_save_format","CRC rejects");
 const unsafe=save("CON",7);error='';try{reopen.importPsu(await unsafe.arrayBuffer())}catch(e){error=e.message}ok(error==="ps2_save_format","reserved name rejects");
 const utf8save=ps2PartsToPsu({name:new Uint8Array([66,65,83,76,85,83,45,85,84,70,56]),mode:0x8427,files:[{name:new Uint8Array([0xe3,0x83,0x86,0xe3,0x82,0xb9,0xe3,0x83,0x88]),mode:0x8497,data:new Uint8Array([42])}]});
 const unicode=ps2FolderEditor(ps2FolderEditor(zip).importPsu(utf8save).bytes).exportPsu('BASLUS-UTF8');
 ok(unicode.slice(1600,1609).join()==='227,131,134,227,130,185,227,131,136','UTF-8 preserved');
 const legacy=utf8save.slice();legacy.fill(0,1600,1632);legacy.set([0x83,0x65,0x83,0x58,0x83,0x67],1600);
 error='';try{ps2FolderEditor(zip).importPsu(legacy)}catch(e){error=e.message}ok(error==='ps2_filename_encoding','legacy non-UTF-8 rejected explicitly');
 const long=utf8save.slice();long.fill(65,1600,1632);
 error='';try{ps2FolderEditor(zip).importPsu(long)}catch(e){error=e.message}ok(error==='ps2_save_format','native unterminated filename rejected');
 return count;
}
const ps2FolderApi=vm.runInNewContext(ps2EditorSource+'\n({ps2FolderEditor,ps2PartsToPsu,ps2ImportBatch,ps2SaveCrc32,ps2ParseSaveEntries})',{TextEncoder,TextDecoder});
testFolderCards(ps2FolderApi).then(n=>assert.equal(n,13)).catch(error=>{console.error(error);process.exitCode=1;});

function testNestedExport(api){
 const {ps2FolderEditor,ps2BuildStoredZip,ps2CardEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2DeleteOne}=api;
 let count=0;const ok=(x,m)=>{if(!x)throw Error(m);count++;};
 const b=new Uint8Array(8192*1024).fill(255),marker=ps2PrepareBlankCard(b).slice(0,8192),id='BASLUS-NESTED';
 const tree=new Map([['_pcsx2_superblock',{data:marker}], [id+'/SUB/',{data:new Uint8Array(0),directory:true}], [id+'/SUB/DATA',{data:new Uint8Array([9,7])}], ['BASLUS-OTHER/DATA',{data:new Uint8Array([1])}]]);
 const folder=ps2FolderEditor(ps2BuildStoredZip(tree)),result=folder.exportSave(id),copy=ps2FolderEditor(result.bytes);
 ok(result.extension==='.ps2.zip','nested ZIP');ok(copy.list().join()===id,'single save only');ok(copy.details()[0].bytes===2,'nested contents retained');ok(folder.list().length===2,'original preserved');
 const simple=folder.exportSave('BASLUS-OTHER');ok(simple.extension==='.psu'&&simple.bytes[2048]===1,'flat PSU unchanged');
 const ascii=s=>Uint8Array.from(s,c=>c.charCodeAt(0)),psu=ps2PartsToPsu({name:ascii(id),mode:0x8427,files:[{name:ascii('SUB'),mode:0x8497,data:new Uint8Array(1536)},{name:ascii('DATA'),mode:0x8497,data:new Uint8Array([42])}]});
 const raw=ps2CardEditor(b).importPsu(psu).bytes,v=new DataView(raw.buffer),u32=o=>v.getUint32(o,true),p32=(o,x)=>v.setUint32(o,x,true),p16=(o,x)=>v.setUint16(o,x,true);
 const offset=u32(52),fat=u32(u32(80)*1024)*1024,rootNext=u32(fat)&0x7fffffff,rootEntry=(offset+rootNext)*1024;
 const saveCluster=u32(rootEntry+16),saveNext=u32(fat+saveCluster*4)&0x7fffffff,first=(offset+saveNext)*1024,second=first+512;
 const subCluster=u32(first+16),subNext=u32(fat+subCluster*4)&0x7fffffff,sub=(offset+subCluster)*1024,sub2=(offset+subNext)*1024;
 const child=raw.slice(second,second+512);p16(first,0x8427);p32(first+4,3);p16(second,0);
 for(const [at,name] of [[sub,'.'],[sub+512,'..']]){p16(at,0x8427);raw.set(ascii(name),at+64);}
 raw.set(child,sub2);
 const rawEditor=ps2CardEditor(raw),rawResult=rawEditor.exportSave(id),rawFolder=ps2FolderEditor(rawResult.bytes);
 ok(rawResult.extension==='.ps2.zip','raw nested ZIP');ok(rawFolder.list().join()===id,'raw single save');ok(rawFolder.details()[0].bytes===1,'raw nested data');ok(rawFolder.exportSave(id).bytes.length===rawResult.bytes.length,'roundtrip ZIP size');
 const nestedSpace=rawEditor.space().free,deleted=ps2CardEditor(ps2DeleteOne(rawEditor,id).bytes);
 ok(deleted.list().length===0,'nested raw save removed');
 ok(deleted.space().free===nestedSpace+5120,'all nested directory and file clusters freed');
 ok(ps2CardEditor(raw).list().join()===id,'nested raw source preserved');
 return count;
}
const ps2NestedApi=vm.runInNewContext(ps2EditorSource+'\n({ps2FolderEditor,ps2BuildStoredZip,ps2CardEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2DeleteOne})',{TextEncoder,TextDecoder});
assert.equal(testNestedExport(ps2NestedApi),12);

async function testNestedImport(api){
 const {ps2FolderEditor,ps2BuildStoredZip,ps2CardEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2ImportBatch}=api;
 let count=0;const ok=(x,m)=>{if(!x)throw Error(m);count++;};
 const blank=new Uint8Array(8192*1024).fill(255),marker=ps2PrepareBlankCard(blank).slice(0,8192),id='BASLUS-NESTED';
 const empty=new Uint8Array(0),payload=new Uint8Array([23,45,67]);
 const zip=ps2BuildStoredZip(new Map([['_pcsx2_superblock',{data:marker}],[id+'/SUB/EMPTY/',{data:empty,directory:true}],[id+'/SUB/DATA',{data:payload}]]));
 const file={size:zip.length,arrayBuffer:async()=>zip.buffer};
 const base=ps2PartsToPsu({name:new Uint8Array([66,65,83,69]),mode:0x8427,files:[{name:new Uint8Array([68,65,84,65]),mode:0x8497,data:new Uint8Array([88])}]});
 const original=ps2CardEditor(blank).importPsu(base).bytes;
 for(const folder of [false,true]){
  const initial=folder?ps2FolderEditor(ps2BuildStoredZip(new Map([['_pcsx2_superblock',{data:marker}],['BASE/DATA',{data:new Uint8Array([88])}]]))):ps2CardEditor(original);
  const result=await ps2ImportBatch(initial,[file],()=>{},folder);
  const reopened=folder?ps2FolderEditor(result.bytes):ps2CardEditor(result.bytes);
  ok(reopened.list().includes('BASE')&&reopened.list().includes(id),'existing save preserved');
  const exported=ps2FolderEditor(reopened.exportSave(id).bytes).readTree(id);
  const sub=exported.children[0],child=sub.children.find(x=>x.data),emptyDir=sub.children.find(x=>x.children);
  ok(child.data.join()===payload.join(),'nested payload');
  ok(emptyDir.children.length===0,'empty directory');
  ok(reopened.exportPsu('BASE')[2048]===88,'prior save intact');
  let err;try{await ps2ImportBatch(reopened,[file],()=>{},folder)}catch(e){err=e.message}
  ok(err==='ps2_save_exists','duplicate rejected');
 }
 return count;
}
const ps2NestedImportApi=vm.runInNewContext(ps2EditorSource+'\n({ps2FolderEditor,ps2BuildStoredZip,ps2CardEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2ImportBatch})',{TextEncoder,TextDecoder});
testNestedImport(ps2NestedImportApi).then(n=>assert.equal(n,10)).catch(error=>{console.error(error);process.exitCode=1;});


function testPs2Delete(api){
 const {ps2CardEditor,ps2FolderEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2BuildStoredZip,ps2DeleteOne}=api;
 let count=0;const ok=(v,m)=>{if(!v)throw Error(m);count++;};
 const ascii=s=>Uint8Array.from(s,c=>c.charCodeAt(0));
 const save=(id,byte)=>ps2PartsToPsu({name:ascii(id),mode:0x8427,files:[{name:ascii('DATA'),mode:0x8497,data:new Uint8Array([byte])}]});
 const id='BASLUS-A',other='BASLUS-AB';
 for(const stride of [512,528]){
  const blank=new Uint8Array(8192*2*stride).fill(255);
  const source=ps2CardEditor(ps2CardEditor(blank).importPsu(save(id,42)).bytes).importPsu(save(other,99)).bytes;
  const before=source.slice(),ed=ps2CardEditor(source),space=ed.space().free;
  const result=ps2DeleteOne(ed,id),reopen=ps2CardEditor(result.bytes);
  ok(reopen.list().join()===other,'exact save only');
  ok(reopen.exportPsu(other)[2048]===99,'other payload intact');
  ok(reopen.space().free===space+3072,'reclaimed clusters');
  ok(source.every((n,i)=>n===before[i]),'original untouched');
  let error;try{ps2DeleteOne(reopen,id);}catch(e){error=e.message;}
  ok(error==='ps2_save_format','missing save rejected');
  const empty=ps2CardEditor(ps2DeleteOne(reopen,other).bytes);
  ok(empty.list().length===0,'last save removal');
  const restored=ps2CardEditor(empty.importPsu(save(id,7)).bytes);
  ok(restored.exportPsu(id)[2048]===7,'reused entry and clusters');
 }
 const marker=ps2PrepareBlankCard(new Uint8Array(8192*1024).fill(255)).slice(0,8192);
 const zip=ps2BuildStoredZip(new Map([['_pcsx2_superblock',{data:marker}],[id+'/SUB/DATA',{data:new Uint8Array([42])}],[other+'/DATA',{data:new Uint8Array([99])}]]));
 const original=zip.slice(),folder=ps2FolderEditor(zip),result=ps2DeleteOne(folder,id,true),reopen=ps2FolderEditor(result.bytes);
 ok(reopen.list().join()===other,'folder exact prefix');
 ok(reopen.exportPsu(other)[2048]===99,'folder other payload intact');
 ok(zip.every((v,i)=>v===original[i]),'folder original intact');
 ok(ps2FolderEditor(ps2DeleteOne(reopen,other,true).bytes).list().length===0,'folder last save');
 return count;
}
const ps2DeleteApi=vm.runInNewContext(ps2EditorSource+'\n({ps2CardEditor,ps2FolderEditor,ps2PrepareBlankCard,ps2PartsToPsu,ps2BuildStoredZip,ps2DeleteOne})',{TextEncoder,TextDecoder});
assert.equal(testPs2Delete(ps2DeleteApi),18);

async function xbox360Scenario(language){
 const elements=new Map(),requests=[];
 const make=()=>{const n={...dom(),value:'',textContent:'',files:[],hidden:false,disabled:false,style:{},dataset:{},children:[],listeners:{},attributes:{},
  setAttribute:(k,v)=>{n.attributes[k]=v;},addEventListener:(event,callback)=>{n.listeners[event]=callback;},
  append:(...c)=>n.children.push(...c),replaceChildren:(...c)=>{n.children=c;},click:()=>n.listeners.click?.()};return n;};
 const element=id=>{if(!elements.has(id))elements.set(id,make());return elements.get(id);};
 const text=n=>n.textContent+n.children.map(text).join('|');
 const game='ff00000000000003',job='d'.repeat(32);
 const header=(type,name,dataFiles=0)=>{const b=Buffer.alloc(0x2000);b.write('LIVE',0,'latin1');b.writeUInt32BE(type,0x344);b.writeUInt32BE(dataFiles,0x39D);
  for(let i=0;i<name.length;i++)b.writeUInt16BE(name.charCodeAt(i),0x411+2*i);return b;};
 const file=(name,bytes,path)=>({name,size:bytes.length,lastModified:1,webkitRelativePath:path||'',slice:(a,b=bytes.length)=>{const part=bytes.subarray(a,b);return {size:part.length,arrayBuffer:async()=>Uint8Array.from(part).buffer};}});
 let removal={serial:0,game:'',content:'',phase:'',error:''},uploads={transfer:{},content:{}},refuse='',discarded=0,drafts=[],created=[];
 let contents=[{id:'tu1',kind:'update',name:'Title Update',version:'3',bytes:1048576,internal:true,enabled:true},{id:'map',kind:'dlc',name:'Maps',version:'',bytes:2097152,internal:true,enabled:true}];
 const response=(status,data={},headers={})=>({status,ok:status<300,json:async()=>JSON.parse(JSON.stringify(data)),blob:async()=>({}),headers:{get:k=>headers[k]??null}});
 const fetch=async(url,request={})=>{
  if(url==='/api/v1/pair')return response(200,{session:'s'});
  requests.push((request.method||'GET')+' '+url);
  if(url==='/api/v1/status'){
   if(removal.phase==='pending'){contents=contents.filter(c=>c.id!==removal.content);removal={...removal,phase:'complete'};}
   return response(200,{uploads:true,transfer:{free_bytes:9e9,...uploads.transfer},library:true,content:{available:true,developer_available:true,free_bytes:9e9,developer_free_bytes:9e9,...uploads.content},dump:{supported:true,phase:'idle',available:true},install:{done:0,total:0},removal});
  }
  if(url==='/api/v1/library')return response(200,{revision:1,games:[{id:game,name:'Halo 3',developer:'Xbox 360',version:'',removable:true,platform:'xbox360'}]});
  if(url.endsWith('/cover'))return response(404,{error:'cover'});
  if(url==='/api/v1/library/'+game+'/content')return response(200,{contents});
  if(url==='/api/v1/library/'+game+'/save')return response(200);
  if(url==='/api/v1/dumps'){drafts.push(JSON.parse(request.body).files);return response(409,{error:'dump_exists'});}
  for(const [key,base]of [['transfer','/api/v1/uploads'],['content','/api/v1/content/uploads']]){
   if(url===base){
    const m=Object.fromEntries(request.headers['Upload-Metadata'].split(',').map(p=>{const [k,v]=p.split(' ');return[k,Buffer.from(v,'base64').toString('utf8')];}));
    created.push(m);uploads[key]={id:job,name:m.filename,fingerprint:m.fingerprint,tag:m.kind?m.kind+':'+m.application:'',length:Number(request.headers['Upload-Length']),offset:0,received:0,phase:'receiving'};
    return response(201,{},{Location:base+'/'+job});
   }
   if(!url.startsWith(base+'/'+job))continue;
   const u=uploads[key];
   if(request.method==='HEAD')return response(200,{},{'Upload-Offset':String(u.offset)});
   if(request.method==='DELETE'){discarded++;uploads[key]={};return response(204);}
   if(url.endsWith('/finish')){if(refuse){u.phase='paused';u.error=refuse;}else u.phase='complete';return response(204);}
  }
  if(request.method==='DELETE'){removal={serial:removal.serial+1,game,content:url.split('/').pop(),phase:'pending',error:''};return response(202,{removal});}
  throw Error('unexpected request '+url);
 };
 class XHR{
  open(method,url){this.key=url.includes('/content/')?'content':'transfer';}
  setRequestHeader(){}
  getResponseHeader(){return String(uploads[this.key].offset);}
  send(blob){uploads[this.key].offset+=blob.size;queueMicrotask(()=>{this.status=204;this.onload();});}
 }
 const context=vm.createContext({document:{getElementById:element,createElement:make,documentElement:{},body:{classList:{toggle(){},add(){},remove(){}},append(){}}},navigator:{language},
  location:{hash:'',search:'?chunk=16'},URLSearchParams,URL:{createObjectURL:()=>'blob:x',revokeObjectURL(){}},TextEncoder,Uint8Array,Uint32Array,DataView,performance,XMLHttpRequest:XHR,fetch,
  btoa:value=>Buffer.from(value,'binary').toString('base64'),setTimeout:(callback,ms)=>{if(ms<6000)queueMicrotask(callback);return 1;},clearTimeout(){},setInterval:()=>1,clearInterval(){}});
 vm.runInContext(script,context);
 const settle=async()=>{for(let i=0;i<60;i++)await null;};
 element('code').value='1234';await element('pair').listeners.submit({preventDefault(){}});await settle();
 element('games').children.filter(c=>c.id!=='games-add')[0].click();await settle();
 assert.equal(element('switch-game-tools').hidden,false);assert.equal(element('kind-dlc').hidden,true);assert.equal(element('content-where').hidden,true);assert.equal(element('content-files').accept,'');
 assert.equal(element('items').children.length,2);
 assert.match(text(element('items').children[0]),language==='en'?/Update 3/:language==='es'?/Actualización 3/:/Atualização 3/);assert.match(text(element('items').children[1]),/Maps.*DLC/);
 assert.equal(element('items').children[1].children[1].children.length,1); // Only a removal: nothing moves to D:.
 const remove=()=>element('items').children[1].children[1].children[0].click();
 remove();await settle();assert.ok(!requests.some(r=>r.startsWith('DELETE')));
 remove();await settle();await vm.runInContext('refresh()',context);await settle();
 assert.ok(requests.includes('DELETE /api/v1/library/'+game+'/content/map'));assert.equal(element('items').children.length,1);
 // A package of another game: the player is told whose it is and the next one can go at once.
 element('content-files').files=[file('TU_ABC',header(0xB0000,'Update'))];refuse='x360_other:Fable II';
 await element('content-send').listeners.click();await settle();
 assert.match(element('message').textContent,/Fable II$/);assert.equal(discarded,1);refuse='';
 await element('content-send').listeners.click();await settle();
 assert.deepEqual({...created.at(-1),fingerprint:''},{filename:'TU_ABC',fingerprint:'',kind:'x360',application:game});
 // Its saves go and come as one file.
 element('kind-save').click();assert.equal(element('save-folder-zone').hidden,true);assert.match(element('save-tree').textContent,/Headers/);
 await element('save-download').listeners.click();assert.ok(requests.includes('GET /api/v1/library/'+game+'/save'));
 element('save-file').files=[file('save.zip',Buffer.from('PK\x03\x04rest'))];refuse='x360_save_other';
 await element('save-send').listeners.click();await settle();assert.equal(element('save-error').hidden,false);assert.equal(discarded,2);refuse='';
 await element('save-send').listeners.click();await settle();assert.equal(created.at(-1).kind,'x360save');assert.equal(created.at(-1).application,game);
 // Games in packages take the name they carry; an update sent there is refused before it leaves.
 const send=async(f)=>{element('files').files=[f];element('files').listeners.change();await element('send').listeners.click();await settle();};
 let count=created.length;await send(file('5841085A',header(0xD0000,'Braid: Deluxe')));assert.equal(created.at(-1).filename,'Braid Deluxe.x360');assert.equal(created.length,count+1);
 count=created.length;await send(file('TU_ABC',header(0xB0000,'Update')));assert.equal(created.length,count);assert.ok(element('message').textContent.length>20);
 await send(file('ABCD',header(0x7000,'Halo 3',2)));assert.equal(created.length,count);assert.match(element('message').textContent,/\.data/);
 // The folder of a game on demand, wherever it is in what was chosen.
 element('dump-folder').files=[file('ABCD',header(0x7000,'Halo 3',2),'GOD/4D5307E6/00007000/ABCD'),file('Data0000',Buffer.alloc(5),'GOD/4D5307E6/00007000/ABCD.data/Data0000'),file('Data0001',Buffer.alloc(6),'GOD/4D5307E6/00007000/ABCD.data/Data0001'),file('readme.txt',Buffer.alloc(3),'GOD/readme.txt')];
 element('dump-folder').listeners.change();assert.match(element('dump-picked').textContent,/^3 /);
 await element('dump-send').listeners.click();await settle();
 assert.deepEqual(drafts[0],[['ABCD',0x2000],['ABCD.data/Data0000',5],['ABCD.data/Data0001',6]]);assert.ok(element('dump-note').textContent.length>20);
}
// A classic disc in several files: the folder with its list and tracks, sent under "<console>/<game>/".
{
 const start=script.indexOf('function planPackage('),end=script.indexOf('\nfunction patchDump(');
 const plan=vm.runInNewContext(script.slice(start,end)+';planDump');
 const pick=(...paths)=>paths.map(p=>({name:p.split('/').pop(),webkitRelativePath:p,size:p.length}));
 const ps1=plan(pick('Final Fantasy VII/FF7 (Disc 1).cue','Final Fantasy VII/FF7 (Disc 1).bin','Final Fantasy VII/cover.jpg','Final Fantasy VII/FF7.m3u'),'');
 assert.ok(ps1.disc&&!ps1.fixed);
 assert.deepEqual([...ps1.files.keys()].sort(),['ps1/Final Fantasy VII/FF7 (Disc 1).bin','ps1/Final Fantasy VII/FF7 (Disc 1).cue','ps1/Final Fantasy VII/FF7.m3u']);
 assert.equal([...plan(pick('Nights/Nights.cue','Nights/Nights.bin'),'saturn').files.keys()][0],'saturn/Nights/Nights.cue');
 const sat=plan(pick('saturn/Nights/Nights.cue','saturn/Nights/Nights.bin'),'');
 assert.ok(sat.fixed&&[...sat.files.keys()].every(k=>k.startsWith('saturn/Nights/')));
 const dc=plan(pick('Shenmue/disc.gdi','Shenmue/track01.bin','Shenmue/track02.raw'),'ps1');
 assert.ok(dc.fixed&&[...dc.files.keys()].every(k=>k.startsWith('dreamcast/Shenmue/')));
 assert.throws(()=>plan(pick('a/A.cue','a/A.bin','b/B.cue','b/B.bin'),''),/dump_multiple/);
 assert.equal(plan(pick('Epic/Epic.m3u','Epic/Epic (Disc 1).chd','Epic/Epic (Disc 2).chd','Epic/Epic (Disc 1).sbi'),'').files.size,4);
 assert.equal([...plan(pick('Bad:Name?/x.cue','Bad:Name?/x.bin'),'').files.keys()][0].split('/')[1],'Bad_Name_');
 // A God of War III dump is still a dump, whatever discs sit beside it.
 assert.ok(!plan(pick('g/sce_sys/param.sfo','g/eboot.bin','g/sce_module/libc.prx'),'').disc);
 for(const lang of ['pt','es','en'])assert.ok(script.includes('dump_disc:'),lang);
 console.log('PASS: portal: classic discs in several files planned by console and folder');
}
