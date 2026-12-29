// ESP32 sensor + live dashboard + ThingSpeak. Independent single-file sketch.
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <DHT.h>

// Change these three values before uploading to physical hardware.
const char* ssid = "OnePlus Nord CE 2 Lite 5G";
const char* password = "AKTM@2231";
// Wokwi settings: ssid = "Wokwi-GUEST"; password = "";
const char* apiKey = "2IG4M6OD7AB2JTKL";

#define DHT_PIN 4
#define DHT_TYPE DHT11  // Use DHT22 here only for the Wokwi DHT22 part
DHT dht(DHT_PIN, DHT_TYPE);
const float COOL_LIMIT = 20.0;
const float HOT_LIMIT = 30.0;
const unsigned long SENSOR_PERIOD = 2500;
const unsigned long CLOUD_PERIOD = 20000;
// WebServer server(80);
ESP8266WebServer server(80);
float value1 = 0, value2 = 0;
bool valid = false, wasConnected = false, pending = false, workerReady = false;
unsigned long lastRead = 0, lastCloud = 0, lastReconnect = 0;
long entryId = 0;
String cloudStatus = "Waiting for WiFi";
struct UploadJob {
  float first;
  float second;
};
struct UploadResult {
  long entry;
  int httpCode;
  bool accepted;
};
QueueHandle_t jobs = NULL, results = NULL;

const char PAGE[] PROGMEM = R"WEBPAGE(
<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Temperature & Humidity</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3f8;color:#14283a;font-family:system-ui,Arial,sans-serif}main{max-width:980px;margin:auto;padding:26px 18px}header{display:flex;justify-content:space-between;align-items:center;gap:12px;flex-wrap:wrap;margin-bottom:22px}h1{margin:3px 0;font-size:clamp(24px,4vw,36px);letter-spacing:-1px}p{margin:5px 0;color:#51677a}small{color:#64798a}.tag{padding:7px 12px;border-radius:100px;font-size:13px;font-weight:700;background:#e5eaf0;color:#526373}.tag.ok{background:#d8f4e6;color:#087749}.tag.bad{background:#fee4e2;color:#b42318}.grid{display:grid;grid-template-columns:1fr 1fr;gap:16px}.card{background:white;border:1px solid #dce5ee;border-radius:18px;padding:20px;box-shadow:0 6px 20px #14283a08}h2{font-size:15px;margin:0 0 10px;color:#4d6377}.value{font-size:clamp(30px,6vw,46px);font-weight:800;letter-spacing:-2px;font-variant-numeric:tabular-nums}.unit{font-size:17px;font-weight:600;letter-spacing:0;color:#607789}.meter{height:10px;border-radius:20px;background:#e8edf4;overflow:hidden;margin:16px 0 5px}.fill{height:100%;width:0;background:#159b83;transition:width .5s}.demo{margin-top:16px;padding:20px;display:grid;grid-template-columns:1.25fr 1fr;gap:20px;align-items:center}.scene{background:linear-gradient(145deg,#e4f5ff,#f1f8f5);height:240px;border-radius:15px;position:relative;overflow:hidden;display:grid;place-items:center}.status{font-size:30px;font-weight:800;color:#36566e}.status.good{color:#087749}.status.warn{color:#b45309}.status.bad{color:#b42318}.foot{display:flex;justify-content:space-between;align-items:center;margin-top:16px;gap:10px;flex-wrap:wrap;font-size:14px}.emoji{font-size:100px;filter:drop-shadow(0 8px 8px #0001);animation:bob 2.5s ease-in-out infinite}.sunburst{background:radial-gradient(circle,#ffdc8955,transparent 68%)}.pump{width:100%;height:100%;position:relative}.soil{position:absolute;bottom:0;left:0;right:0;height:34%;background:radial-gradient(ellipse at 10% 40%,#c79762 2px,transparent 3px) 0 0/20px 16px,#956341;transition:background .5s}.pump.on .soil{background-color:#68482f}.plant{position:absolute;font-size:64px;bottom:28%;right:23%}.motor{position:absolute;bottom:36%;left:13%;background:#2874ad;color:white;border-radius:12px;padding:16px;border:3px solid #19517a;font-weight:800;z-index:2}.pipe{position:absolute;left:31%;right:22%;height:55px;bottom:49%;border:11px solid #71879a;border-bottom:0;border-left:0;border-radius:0 18px 0 0}.drops{position:absolute;right:20%;bottom:34%;font-size:29px;opacity:0}.pump.on .drops{opacity:1;animation:water .8s linear infinite}.road{height:86px;background:#526272;position:absolute;bottom:36px;left:0;right:0;border-block:5px solid #95a5b3}.stripe{position:absolute;left:0;right:0;bottom:35px;border-top:4px dashed #f8d971}.moving .stripe{animation:road .7s linear infinite}.car{position:absolute;bottom:58px;left:10%;font-size:78px;z-index:2;transform:scaleX(-1)}.moving .car{animation:drive 1s ease-in-out infinite}.obstacle{position:absolute;right:12%;bottom:47px;font-size:65px;transition:right .5s}.stopped .obstacle{right:40%}.signal{position:absolute;top:16px;right:16px;width:27px;height:27px;border-radius:50%;background:#94a3b8;box-shadow:0 0 0 5px #ffffffa0}.moving .signal{background:#16a34a}.stopped .signal{background:#dc2626}.demo-note{font-size:13px;margin-top:12px;color:#64798a}@keyframes bob{50%{transform:translateY(-7px)}}@keyframes water{from{transform:translateY(-12px);opacity:.4}to{transform:translateY(13px);opacity:1}}@keyframes road{to{transform:translateX(-30px)}}@keyframes drive{50%{transform:scaleX(-1) translateY(-3px)}}@media(max-width:640px){.demo{grid-template-columns:1fr}.card{padding:16px}.scene{height:220px}.grid{gap:10px}}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style></head>
<body><main><header><div><small>ESP32 &middot; IoT sensor dashboard</small><h1>Temperature & Humidity</h1><p>Live hardware readings &amp; ThingSpeak</p></div><span class="tag" id="connection">Connecting...</span></header>
<section class="grid"><div class="card"><h2>Temperature</h2><div class="value"><span id="v1">--</span> <span class="unit">°C</span></div></div><div class="card"><h2>Humidity</h2><div class="value"><span id="v2">--</span> <span class="unit">%</span></div><div class="meter"><div class="fill" id="meter"></div></div></div></section>
<section class="card demo"><div class="scene sunburst"><div id="emoji" class="emoji">🌡️</div></div><div><h2>Virtual demonstration</h2><div class="status" id="condition">Waiting for sensor</div><p id="explanation">Live readings will appear here.</p><p class="demo-note">Demo: below 20°C cool · 20–29.9°C normal · 30°C and above hot.</p></div></section>
<div class="card foot"><div><small>ThingSpeak cloud</small><br><strong id="cloud">Waiting...</strong></div><div><small>Last live update</small><br><strong id="updated">--</strong></div><div><small>Device IP</small><br><strong id="ip">--</strong></div></div>
</main><script>
const el=id=>document.getElementById(id);
function label(id,value){el(id).textContent=value;}
function status(msg,tone,detail){label('condition',msg);el('condition').className='status '+tone;label('explanation',detail);}
function meter(id,v){el(id).style.width=Math.max(0,Math.min(100,v))+'%';}
function reset(){label('v1','--');label('v2','--');meter('meter',0);label('emoji','🌡️');}
function render(d){
if(!d.valid){reset();status('Sensor unavailable','bad','Check sensor wiring or measurement range.');return;}
label('v1',d.value1.toFixed(1));label('v2',d.value2.toFixed(1));meter('meter',d.value2);
if(d.value1<d.low){label('emoji','🥶');status('COOL','good','The measured temperature is below the cool threshold.');}
else if(d.value1>=d.high){label('emoji','🥵');status('HOT','bad','The measured temperature has reached the hot threshold.');}
else{label('emoji','😊');status('NORMAL','good','The measured temperature is in the normal demo range.');}
}
let polling=false;
async function refresh(){
 if(polling)return;polling=true;
 const ctl=new AbortController();const timeout=setTimeout(()=>ctl.abort(),4500);
 try{
 const r=await fetch('/api/live',{cache:'no-store',signal:ctl.signal});
 if(!r.ok)throw Error('HTTP '+r.status);
 const d=await r.json();
 el('connection').className='tag ok';label('connection','Device online');
 label('ip',d.ip);label('cloud',d.cloud+(d.entry>0?' • Entry '+d.entry:''));
 label('updated',new Date().toLocaleTimeString());
 render(d);
 }catch(e){el('connection').className='tag bad';label('connection','Device offline');label('cloud','Status unavailable');label('updated','No live update');reset();status('Connection lost','bad','Waiting for ESP32 to reconnect.');}
 finally{clearTimeout(timeout);polling=false;}
}
refresh();setInterval(refresh,1500);
</script></body></html>
)WEBPAGE";

void readSensor() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  valid = isfinite(t) && isfinite(h) && h >= 0 && h <= 100;
  if (valid) {
    value1 = t;
    value2 = h;
  }
  if (valid) Serial.printf("Temperature: %.1f C | Humidity: %.1f %%\n", value1, value2);
  if (!valid) Serial.println("Invalid or unavailable sensor reading.");
}

// Runs independently of the web server, so an internet timeout cannot freeze the dashboard.
void uploadWorker(void* param) {
  UploadJob job;
  for (;;) {
    if (xQueueReceive(jobs, &job, portMAX_DELAY) != pdTRUE) continue;
    UploadResult result = { 0, -1, false };
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      String url = "http://api.thingspeak.com/update?api_key=";
      url += apiKey;
      url += "&field1=" + String(job.first, 2);
      url += "&field2=" + String(job.second, 2);
      http.setConnectTimeout(4000);
      http.setTimeout(4000);
      if (http.begin(url)) {
        result.httpCode = http.GET();
        if (result.httpCode == 200) {
          String body = http.getString();
          body.trim();
          result.entry = body.toInt();
          result.accepted = result.entry > 0;
        }
        http.end();
      }
    }
    xQueueSend(results, &result, portMAX_DELAY);
  }
}
void serveLive() {
  String json = "{\"valid\":";
  json += valid ? "true" : "false";
  json += ",\"value1\":";
  json += valid ? String(value1, 2) : String("null");
  json += ",\"value2\":";
  json += valid ? String(value2, 2) : String("null");
  json += ",\"low\":" + String(COOL_LIMIT, 1);
  json += ",\"high\":" + String(HOT_LIMIT, 1);
  json += ",\"cloud\":\"" + cloudStatus + "\",\"entry\":" + String(entryId);
  json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}
void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  lastReconnect = millis();
  Serial.println("Connecting to WiFi...");
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  server.on("/api/live", HTTP_GET, serveLive);
  server.begin();
  jobs = xQueueCreate(1, sizeof(UploadJob));
  results = xQueueCreate(1, sizeof(UploadResult));
  if (jobs && results) {
    workerReady = xTaskCreate(uploadWorker, "ThingSpeak", 8192, NULL, 1, NULL) == pdPASS;
  }
  if (!workerReady) Serial.println("Cloud worker could not start; local dashboard still available.");
  // First measurement after sensor startup interval.
  lastRead = millis();
}
void loop() {
  server.handleClient();
  const unsigned long now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    Serial.print("Dashboard: http://");
    Serial.println(WiFi.localIP());
    cloudStatus = "Waiting for first upload";
  } else if (!connected && wasConnected) {
    Serial.println("WiFi disconnected");
    cloudStatus = "WiFi disconnected";
  }
  wasConnected = connected;
  if (!connected && now - lastReconnect >= 15000) {
    lastReconnect = now;
    WiFi.reconnect();
  }
  if (now - lastRead >= SENSOR_PERIOD) {
    lastRead = now;
    readSensor();
  }
  UploadResult result;
  if (workerReady && xQueueReceive(results, &result, 0) == pdTRUE) {
    pending = false;
    if (result.accepted) {
      entryId = result.entry;
      cloudStatus = "Data saved";
      Serial.printf("ThingSpeak saved! Entry ID: %ld\n", entryId);
    } else {
      cloudStatus = "Upload failed";
      Serial.printf("ThingSpeak failed: HTTP %d, entry %ld\n", result.httpCode, result.entry);
    }
  }
  if (connected && !workerReady) cloudStatus = "Cloud worker unavailable";
  if (connected && workerReady && !pending && now - lastCloud >= CLOUD_PERIOD) {
    if (valid) {
      if (strcmp(apiKey, "YOUR_WRITE_API_KEY") == 0 || strlen(apiKey) == 0) {
        cloudStatus = "Configure Write API key";
        lastCloud = now;
      } else {
        UploadJob job = { value1, value2 };
        if (xQueueSend(jobs, &job, 0) == pdTRUE) {
          pending = true;
          lastCloud = now;
          cloudStatus = "Uploading...";
        }
      }
    } else {
      cloudStatus = "Waiting for valid sensor";
    }
  }
  delay(2);
}
