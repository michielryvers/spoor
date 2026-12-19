const test=require('node:test');
const assert=require('node:assert/strict');
const rail=require('./src/pkjs/rail.js');
const stations=require('./stations.json');
test('weather messages stay separate from rail data and do not forward location',()=>{
  const vm=require('node:vm');
  const handlers={},sent=[];
  let subscription;
  const Pebble={
    addEventListener:(name,fn)=>handlers[name]=fn,
    subscribeToSource:opts=>subscription=opts,
    sendAppMessage:msg=>sent.push(JSON.parse(JSON.stringify(msg)))
  };
  vm.runInNewContext(require('node:fs').readFileSync('src/pkjs/index.js','utf8'),
    {Pebble,require:()=>({load:()=>null})});
  handlers.ready();
  assert.deepEqual(sent.shift(),{Status:1});
  subscription.onData({instances:[{properties:{
    name:{shortText:{text:'Home'}},condition_code:{longText:{text:'heavy_snow'}},
    sunrise:{timestamp:{value:1800000000}},sunset:{timestamp:{value:1800030000}}
  }}]});
  subscription.onData({instances:[{properties:{condition_code:{shortText:{text:'light_rain'}}}}]});
  subscription.onError({code:'PERMISSION_DENIED'});
  assert.deepEqual(sent,[
    {Weather:7,Sunrise:1800000000,Sunset:1800030000},
    {Weather:4,Sunrise:0,Sunset:0},
    {Weather:0,Sunrise:0,Sunset:0}
  ]);
});
const route={home:{name:'Gent-Sint-Pieters',id:'008892007'},work:{name:'Brussel-Centraal',id:'008813003'}};
test('switches at Belgian noon, including both DST changes',()=>{
  for(const [stamp,reverse] of [['2026-03-29T09:59Z',false],['2026-03-29T10:00Z',true],
      ['2026-10-25T10:59Z',false],['2026-10-25T11:00Z',true]]){
    for(const override of [true,false]){
      const r=rail.route(route,override,Date.parse(stamp)/1000);
      assert.equal(r.from,reverse!==override?route.work.name:route.home.name);
    }
  }
});
test('real delays reorder departures; arrival delay is independent; cancelled connections remain visible',()=>{
  const now=Date.parse('2026-07-14T06:00Z')/1000;
  const trip=(minutes,delay)=>({
    departure:{time:String(now+minutes*60),delay:String(delay*60),platform:'4',platforminfo:{normal:'0'}},
    arrival:{time:String(now+2700),delay:'120'}
  });
  const changed=trip(-3,10);
  changed.vias={via:[{station:'Mechelen',departure:{time:now+1200,canceled:'1',platform:'9'}}]};
  const gone=trip(1,0);gone.departure.left='1';
  const rows=rail.trains({connection:[trip(-10,0),gone,changed,trip(6,0)]},now);
  assert.deepEqual(rows.map(t=>t.time),['08:06','08:07']);
  assert.equal(rows[1].scheduled,'07:57');
  assert.equal(rows[1].arrival,'08:47');
  assert.equal(rows[1].duration,40);
  assert.equal(rows[1].via,'Mechelen');
  assert.ok(rows[1].cancelled && rows[1].changed);
});
test('station picker rejects invalid and duplicate endpoints',()=>{
  assert.ok(stations.every(s=>/^0088\d{5}$/.test(s[0])));
  assert.ok(rail.config({type:'save',route:{home:route.home,work:route.home}}).error);
  assert.ok(rail.config({type:'save',route:{home:route.home,work:{name:'Fake',id:'bad'}}}).error);
});
