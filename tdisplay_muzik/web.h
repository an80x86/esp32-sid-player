// Telefon için web sayfası. Kart kendi Wi-Fi ağını kurar:
//   Ağ adı: ESP32-Muzik   Şifre: muzik1234   Adres: http://192.168.4.1
#pragma once
#include <WiFi.h>
#include <WebServer.h>

static const char* AG_ADI  = "ESP32-Muzik";
static const char* AG_SIFRE = "muzik1234";

WebServer sunucu(80);
volatile int webIstek = -1;      // telefondan gelen seçim (-1 = yok)
const int ISTEK_DUR = 99;
String durumYazisi = "Menü";

static const char SAYFA[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="tr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 Müzik Kutusu</title>
<style>
 body{font-family:system-ui,sans-serif;background:#0a0a23;color:#eee;margin:0;padding:20px;max-width:480px;margin:auto}
 h1{font-size:1.4em;color:#ffd84a}
 button{display:block;width:100%;padding:16px;margin:10px 0;font-size:1.1em;border:0;border-radius:12px;background:#2d3b8f;color:#fff}
 button:active{background:#4a5ccf}
 .dur{background:#8f2d3b}
 #durum{padding:12px;background:#1a1a40;border-radius:10px;margin-bottom:10px}
</style></head><body>
<h1>🎵 ESP32 Müzik Kutusu</h1>
<div id="durum">...</div>
<div id="liste"></div>
<button onclick="git('/piyano')">🎹 Dokunmatik piyano</button>
<button class="dur" onclick="git('/dur')">⏹ Durdur</button>
<script>
function git(u){fetch(u).then(yenile)}
function yenile(){fetch('/durum').then(r=>r.json()).then(d=>{
  document.getElementById('durum').textContent='Şu an: '+d.durum;
  const l=document.getElementById('liste');
  if(!l.children.length) d.sarkilar.forEach((s,i)=>{
    const b=document.createElement('button');b.textContent='▶ '+s;b.onclick=()=>git('/cal?s='+i);l.appendChild(b);});
})}
yenile();setInterval(yenile,1500);
</script></body></html>)HTML";

void webKur(const char* const* sarkiIsimleri, int adet, int piyanoNo) {
  WiFi.softAP(AG_ADI, AG_SIFRE);
  sunucu.on("/", []() { sunucu.send_P(200, "text/html; charset=utf-8", SAYFA); });
  sunucu.on("/cal", [adet]() {
    int s = sunucu.arg("s").toInt();
    if (s >= 0 && s < adet) webIstek = s;
    sunucu.send(200, "text/plain", "ok");
  });
  sunucu.on("/piyano", [piyanoNo]() { webIstek = piyanoNo; sunucu.send(200, "text/plain", "ok"); });
  sunucu.on("/dur", []() { webIstek = ISTEK_DUR; sunucu.send(200, "text/plain", "ok"); });
  sunucu.on("/durum", [sarkiIsimleri, adet]() {
    String j = "{\"durum\":\"" + durumYazisi + "\",\"sarkilar\":[";
    for (int i = 0; i < adet; i++) { if (i) j += ","; j += "\""; j += sarkiIsimleri[i]; j += "\""; }
    j += "]}";
    sunucu.send(200, "application/json; charset=utf-8", j);
  });
  sunucu.begin();
}
