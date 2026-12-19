var rail=require('./rail');
var reverse=false, serial=0;
function send(payload,id,retry) {
  if (id!==serial) return;
  Pebble.sendAppMessage(payload,function(){},function(){
    if (!retry) setTimeout(function(){send(payload,id,true);},750);
  });
}
function pack(rows) {
  return rows.slice(0,5).map(function(t){
    return [t.dep,t.time,t.scheduled,t.arrival,t.delay,t.train,t.platform,+t.changed,
      +t.cancelled,t.headsign,t.changes,t.via,t.next,t.duration].map(function(v){
        return String(v||'-').replace(/[|~]/g,' ').slice(0,38);
      }).join('|');
  }).join('~');
}
function update() {
  var id=++serial,prefs=rail.load(),now=Math.floor(Date.now()/1000);
  if (!prefs) return send({Status:1},id);
  var r=rail.route(prefs,reverse,now);
  function board(c,stale) {
    send({Status:!c?2:!c.rows.length?3:stale?4:0,From:r.from,To:r.to,
      Rows:c?pack(c.rows):'',Stamp:c?c.stamp:now,Alerts:prefs.alerts?1:0},id);
  }
  var cached=rail.cached(r,now,25);
  if(cached) return board(cached,false);
  var req=new XMLHttpRequest(),done=false;
  function finish(data) {
    if(done || id!==serial)return;
    done=true;clearTimeout(timer);
    try { if(data) return board(rail.save(r,data,now),false); } catch(e){}
    board(rail.cached(r,now,300),true);
  }
  var timer=setTimeout(function(){finish(null);req.abort();},12000);
  req.onload=function(){
    try {finish(req.status===200?JSON.parse(req.responseText):null);}catch(e){finish(null);}
  };
  req.onerror=function(){finish(null);};
  req.open('GET',r.url,true);
  try { req.setRequestHeader('User-Agent','Spoor/0.1 Pebble'); }catch(e){}
  req.send();
}
// Weather messages are independent of rail requests. Only send the sky and sun times.
function sky(){
  if(!Pebble.subscribeToSource)return;
  Pebble.subscribeToSource({
    category:'weather',item:'location',limit:1,
    properties:['condition_code','sunrise','sunset'],
    onData:function(data){
      var first=data.instances && data.instances[0];
      var p=first && first.properties || {};
      var c=p.condition_code || {};
      var code=(c.longText||c.shortText||{}).text;
      var weather={sun:1,partly_cloudy:2,cloudy:3,light_rain:4,heavy_rain:5,
        light_snow:6,heavy_snow:7,rain_and_snow:8}[code]||0;
      function seconds(prop){return prop && prop.timestamp && +prop.timestamp.value || 0;}
      send({Weather:weather,Sunrise:seconds(p.sunrise),Sunset:seconds(p.sunset)},serial);
    },
    onError:function(err){
      if(err.code==='PERMISSION_DENIED')send({Weather:0,Sunrise:0,Sunset:0},serial);
    }
  });
}
Pebble.addEventListener('ready',function(){update();sky();});
Pebble.addEventListener('appmessage',function(e){reverse=!!e.payload.Reverse;update();});
Pebble.addEventListener('configmessage',function(e){
  var msg=e.data || e.payload || e.message || {};
  e.respond(rail.config(msg));
  if(msg.type==='save'){reverse=false;update();}
});
