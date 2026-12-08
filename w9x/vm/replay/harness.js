(function(){
 var NAME = "%NAME%";
 var t = window.performance && performance.timing;
 var T0 = (t && t.navigationStart) || new Date().getTime();
 var sent = false;
 function log(m){ var i = new Image(); i.src = '/__ds/log?m=' + encodeURIComponent(NAME + ' ' + m) + '&r=' + Math.random(); }
 function next(){ if (sent) return; sent = true; setTimeout(function(){ location.href = '/__ds/next?from=' + NAME; }, 500); }
 document.addEventListener('DOMContentLoaded', function(){ log('dcl ' + (new Date().getTime() - T0)); });
 setTimeout(function(){ log('timeout'); next(); }, 300000);
 window.addEventListener('load', function(){
   var start = new Date().getTime();
   log('onload ' + (start - T0));
   var lag = 0, worst = 0, ticks = 0, last = start, steps = 0;
   var iv = setInterval(function(){
     var now = new Date().getTime(), d = now - last - 100;
     if (d > 0) { lag += d; if (d > worst) worst = d; }
     last = now; ticks++;
     if (now - start > 2000 * (steps + 1) && steps < 12) { window.scrollBy(0, 500); steps++; }
     if (now - start >= 30000) {
       clearInterval(iv);
       log('after ' + (now - start) + ' ticks ' + ticks + ' lag ' + lag + ' worst ' + worst);
       next();
     }
   }, 100);
 });
})();
