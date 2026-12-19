// Both runtimes use this file: CommonJS in PebbleKit JS, plain JS in the plugin.
var Spoor = (function () {
  function belgian(seconds) {
    var year = new Date(seconds*1000).getUTCFullYear();
    function lastSunday(month) {
      var end = new Date(Date.UTC(year,month,0,1));
      return end.getTime()/1000-end.getUTCDay()*86400;
    }
    return new Date((seconds + (seconds>=lastSunday(3) && seconds<lastSunday(10)?7200:3600))*1000);
  }
  function clock(t) { return belgian(t).toISOString().slice(11,16); }
  function valid(r) {
    function station(s) {
      return s && /^0088\d{5}$/.test(s.id) && typeof s.name==='string' && s.name.length<=48 && s.name.length>0;
    }
    return r && station(r.home) && station(r.work) && r.home.id!==r.work.id;
  }
  function load() {
    try { var r=JSON.parse(localStorage.getItem('commute')); return valid(r)?r:null; }
    catch(e) { return null; }
  }
  function route(r,reverse,now) {
    var back=(belgian(now).getUTCHours()>=12)!==!!reverse;
    var from=back?r.work:r.home, to=back?r.home:r.work;
    return {from:from.name,to:to.name,key:from.id+'-'+to.id,
      url:'https://api.irail.be/connections/?from=BE.NMBS.'+from.id+'&to=BE.NMBS.'+to.id+
          '&format=json&lang=nl&results=8'};
  }
  function trains(data,now) {
    if (!data || !Array.isArray(data.connection)) throw new Error('No connections');
    function flagged(v) { return v===true || +v===1; }
    function name(d) { return (d.vehicleinfo && d.vehicleinfo.shortname) || (d.vehicle||'Train').split('.').pop(); }
    return data.connection.map(function(c) {
      var d=c.departure,a=c.arrival;
      if (!d || !a || !+d.time || !+a.time || flagged(d.left) || flagged(d.walking)) return null;
      var delay=+d.delay||0, dep=+d.time+delay, arr=+a.time+(+a.delay||0);
      if (dep<=now) return null;
      var via=(c.vias && c.vias.via)||[];
      function cancelled(x) { return x && flagged(x.canceled); }
      var stop=via[0],change=stop && stop.departure;
      return {dep:dep,scheduled:clock(+d.time),time:clock(dep),arrival:clock(arr),
        duration:Math.max(0,Math.round((arr-dep)/60)),
        delay:Math.round(delay/60),train:name(d),platform:d.platform||'?',
        changed:!!(d.platforminfo && String(d.platforminfo.normal)==='0'),
        cancelled:!!(cancelled(d)||cancelled(a)||via.some(function(v){return cancelled(v.arrival)||cancelled(v.departure);})),
        headsign:d.direction && d.direction.name || a.station,
        changes:via.length,via:stop && (stop.station || change && change.station) || '',
        next:change ? name(change)+'  '+clock(+change.time+(+change.delay||0))+'  P'+(change.platform||'?') : ''};
    }).filter(Boolean).sort(function(a,b){return a.dep-b.dep;});
  }
  function cached(r,now,ttl) {
    try {
      var c=JSON.parse(localStorage.getItem('board'));
      if (!c || c.key!==r.key || now<c.stamp || now-c.stamp>=ttl) return null;
      c.rows=c.rows.filter(function(j){return j.dep>now;});
      return c.rows.length?c:null;
    } catch(e){return null;}
  }
  function save(r,data,now) {
    var c={key:r.key,stamp:now,rows:trains(data,now)};
    localStorage.setItem('board',JSON.stringify(c));return c;
  }
  function config(msg) {
    if (msg.type==='save') {
      if (!valid(msg.route)) return {error:'Choose two different stations.'};
      localStorage.setItem('commute',JSON.stringify(msg.route));
      localStorage.removeItem('board');
    }
    return {route:load()};
  }
  return {route:route,load:load,trains:trains,save:save,cached:cached,config:config};
})();

if (typeof module!=='undefined' && module.exports) module.exports=Spoor;
else {
  Pebble.registerConfigHandler(function(msg,respond){respond(Spoor.config(msg));});
  Pebble.registerSourceHandler(function(req,respond){
    if (req.category!=='transit'||req.item!=='commute') return respond.error('INVALID_REQUEST');
    var prefs=Spoor.load();
    if (!prefs) return respond.data({instances:[],validUntilMs:Date.now()+60000});
    var now=Math.floor(Date.now()/1000),r=Spoor.route(prefs,false,now);
    function output(c) {
      var j=c.rows.filter(function(t){return !t.cancelled && t.dep>Date.now()/1000;})[0];
      function text(t){return {shortText:{text:String(t)}};}
      function minutes(v){return {numericValue:{value:v,unit:'min'},shortText:{text:v+'m'}};}
      var props=j && {name:text(r.to),departure:text(j.time),arrival:text(j.arrival),
        platform:text(j.platform),train:text(j.train),delay:minutes(j.delay),
        minutes:minutes(Math.ceil((j.dep-Date.now()/1000)/60)),summary:text(j.time+' P'+j.platform)};
      respond.data({validUntilMs:Math.min(Date.now()+60000,j?j.dep*1000:Infinity),
        instances:j?[{instanceId:'next',properties:props}]:[]});
    }
    var c=Spoor.cached(r,now,30);
    if (c) return output(c);
    return fetch(r.url,{headers:{'User-Agent':'Spoor/0.1 Pebble'}}).then(function(res){
      if(!res.ok) throw new Error('iRail '+res.status);
      return res.json();
    }).then(function(data){output(Spoor.save(r,data,now));})
      .catch(function(){respond.error('UNKNOWN','iRail unavailable');});
  });
}
