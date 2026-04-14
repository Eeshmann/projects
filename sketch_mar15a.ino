#include <WiFi.h>
#include "DHT.h"

// WIFI
const char* ssid = "JEET-2.4G";
const char* password = "87006965";

// PINS
#define SOIL_PIN 34
#define DHTPIN 4
#define VIB_PIN 35
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
WiFiServer server(80);

// HISTORY
float tempHistory[10];
float humHistory[10];
int soilHistory[10];
int vibHistory[10];
int indexVal = 0;

// ---------------- AI FUSION MODEL ----------------
String getAIHazardLevel(int vib, int soil, float temp, float trend) {
  float score = 0;

  if (vib > 2000) score += 0.4;
  else if (vib > 1400) score += 0.25;
  else if (vib > 800) score += 0.1;

  if (soil < 1100) score += 0.35;
  else if (soil < 1300) score += 0.2;

  if (temp > 35) score += 0.15;
  else if (temp > 30) score += 0.1;

  if (abs(trend) > 80) score += 0.25;
  else if (abs(trend) > 50) score += 0.15;

  if (score >= 0.7) return "CRITICAL EARTHQUAKE + LANDSLIDE RISK";
  else if (score >= 0.45) return "HIGH GEO-ACTIVITY DETECTED";
  else if (score >= 0.25) return "MODERATE GEO MOVEMENT";
  else return "STABLE GEO CONDITION";
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println(WiFi.localIP());
  server.begin();
  dht.begin();
}

// ---------------- LOOP ----------------
void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  int soil = analogRead(SOIL_PIN);
  int vib  = analogRead(VIB_PIN);
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  tempHistory[indexVal] = temp;
  humHistory[indexVal]  = hum;
  soilHistory[indexVal] = soil;
  vibHistory[indexVal]  = vib;
  indexVal = (indexVal + 1) % 10;

  float trend   = soilHistory[9] - soilHistory[8];
  String aiFusion = getAIHazardLevel(vib, soil, temp, trend);

  // --- Alert Logic (unchanged) ---
  String alert = "Normal Conditions";
  if (soil < 1200 && vib > 2000 && abs(trend) > 50)
    alert = "Landslide Risk Detected";
  else if (soil < 1200 && temp > 32)
    alert = "Desertification Risk";

  String insight = "Stable environment";
  if (trend < 0) insight = "Soil drying trend detected";

  // --- Badge colour class for alert ---
  String badgeClass = "ok";
  if (alert == "Landslide Risk Detected") badgeClass = "crit";
  else if (alert == "Desertification Risk") badgeClass = "warn";

  // --- AI status colour ---
  String aiColor = "#00ffcc";
  if (aiFusion.indexOf("CRITICAL") >= 0) aiColor = "#ff4d4d";
  else if (aiFusion.indexOf("HIGH") >= 0) aiColor = "#ffd166";
  else if (aiFusion.indexOf("MODERATE") >= 0) aiColor = "#00c6ff";

  // --- Bar percentages (soil: 0-4095, vib: 0-4095, temp: 0-50, hum: 0-100) ---
  int soilPct = map(constrain(soil, 0, 4095), 0, 4095, 0, 100);
  int vibPct  = map(constrain(vib,  0, 4095), 0, 4095, 0, 100);
  int tempPct = map(constrain((int)temp, 0, 50), 0, 50, 0, 100);
  int humPct  = constrain((int)hum, 0, 100);

  // ================================================================
  //  HTTP RESPONSE
  // ================================================================
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();

  // ---- HEAD ----
  client.println("<!DOCTYPE html><html><head>");
  client.println("<meta charset='UTF-8'>");
  client.println("<meta name='viewport' content='width=device-width,initial-scale=1'>");
  client.println("<title>GeoSense AI Monitor</title>");
  client.println("<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>");

  // ---- STYLES ----
  client.println("<style>");
  client.println("*{box-sizing:border-box;margin:0;padding:0}");
  client.println("body{font-family:Arial,sans-serif;min-height:100vh;transition:background 0.4s,color 0.4s}");
  client.println("body.dark{background:linear-gradient(135deg,#050814 0%,#0f3460 50%,#16213e 100%);color:#e0e8ff}");
  client.println("body.light{background:linear-gradient(135deg,#dff6f0 0%,#c8d6f5 100%);color:#1a1a2e}");

  // top bar
  client.println(".top-bar{display:flex;align-items:center;justify-content:space-between;padding:16px 24px;border-bottom:1px solid rgba(255,255,255,0.07)}");
  client.println(".logo{display:flex;align-items:center;gap:10px}");
  client.println(".logo-icon{width:36px;height:36px;border-radius:50%;background:linear-gradient(135deg,#00c6ff,#00ffcc);display:flex;align-items:center;justify-content:center}");
  client.println(".logo-icon svg{width:20px;height:20px}");
  client.println(".logo-text{font-size:11px;font-weight:700;letter-spacing:2px;text-transform:uppercase;opacity:0.6}");
  client.println(".toggle-btn{padding:8px 18px;border-radius:20px;border:1px solid rgba(255,255,255,0.25);background:rgba(255,255,255,0.07);color:inherit;cursor:pointer;font-size:12px;font-weight:600;letter-spacing:1px;transition:all 0.3s}");
  client.println(".toggle-btn:hover{background:rgba(0,198,255,0.18);border-color:#00c6ff}");

  // header
  client.println(".header{text-align:center;padding:22px 16px 4px;font-size:22px;font-weight:800;letter-spacing:2px;background:linear-gradient(90deg,#00c6ff,#0072ff,#00ffcc);-webkit-background-clip:text;-webkit-text-fill-color:transparent}");
  client.println(".sub{text-align:center;font-size:10px;letter-spacing:3px;opacity:0.4;margin-bottom:18px;text-transform:uppercase}");
  client.println(".section-label{font-size:10px;letter-spacing:2.5px;text-transform:uppercase;opacity:0.35;padding:0 20px;margin-bottom:10px;font-weight:600}");
  client.println(".divider{height:1px;background:linear-gradient(90deg,transparent,rgba(255,255,255,0.09),transparent);margin:4px 20px 16px}");

  // grid & cards
  client.println(".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:14px;padding:0 18px 18px}");
  client.println(".card{border-radius:16px;padding:18px;transition:transform 0.25s,box-shadow 0.25s;position:relative;overflow:hidden}");
  client.println(".dark .card{background:rgba(255,255,255,0.055);border:1px solid rgba(255,255,255,0.1)}");
  client.println(".light .card{background:rgba(255,255,255,0.55);border:1px solid rgba(0,0,0,0.08)}");
  client.println(".card:hover{transform:translateY(-3px) scale(1.01);box-shadow:0 12px 30px rgba(0,0,0,0.25)}");
  client.println(".card-label{font-size:10px;letter-spacing:2px;text-transform:uppercase;opacity:0.45;margin-bottom:8px;font-weight:600}");
  client.println(".card-value{font-size:28px;font-weight:800;line-height:1}");
  client.println(".card-unit{font-size:13px;font-weight:400;opacity:0.5;margin-left:3px}");

  // accent colours
  client.println(".accent-teal{color:#00ffcc}");
  client.println(".accent-blue{color:#00c6ff}");
  client.println(".accent-red{color:#ff4d4d}");
  client.println(".accent-gold{color:#ffd166}");
  client.println(".accent-pink{color:#ff6b9d}");

  // bar
  client.println(".bar-row{display:flex;align-items:center;gap:10px;margin-top:10px}");
  client.println(".bar-track{flex:1;height:4px;border-radius:2px;background:rgba(255,255,255,0.1)}");
  client.println(".bar-fill{height:4px;border-radius:2px}");
  client.println(".bar-pct{font-size:11px;opacity:0.5;min-width:32px;text-align:right}");

  // status badge
  client.println(".status-badge{display:inline-flex;align-items:center;gap:7px;padding:6px 14px;border-radius:20px;font-size:12px;font-weight:700;letter-spacing:0.5px;margin-top:6px}");
  client.println(".status-dot{width:8px;height:8px;border-radius:50%;animation:pulse 1.5s infinite}");
  client.println("@keyframes pulse{0%,100%{opacity:1;transform:scale(1)}50%{opacity:0.5;transform:scale(1.4)}}");
  client.println(".ok{background:rgba(0,255,204,0.12);color:#00ffcc;border:1px solid rgba(0,255,204,0.25)}.ok .status-dot{background:#00ffcc}");
  client.println(".warn{background:rgba(255,209,102,0.15);color:#ffd166;border:1px solid rgba(255,209,102,0.3)}.warn .status-dot{background:#ffd166}");
  client.println(".crit{background:rgba(255,0,64,0.15);color:#ff4d4d;border:1px solid rgba(255,0,64,0.25)}.crit .status-dot{background:#ff4d4d}");

  // chart cards
  client.println(".charts-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:14px;padding:0 18px 28px}");
  client.println(".chart-card{border-radius:16px;padding:18px;transition:transform 0.25s}");
  client.println(".dark .chart-card{background:rgba(255,255,255,0.045);border:1px solid rgba(255,255,255,0.08)}");
  client.println(".light .chart-card{background:rgba(255,255,255,0.5);border:1px solid rgba(0,0,0,0.08)}");
  client.println(".chart-card:hover{transform:translateY(-2px)}");
  client.println(".chart-label{font-size:10px;letter-spacing:2px;text-transform:uppercase;opacity:0.4;margin-bottom:12px;font-weight:600}");
  client.println("canvas{width:100%!important;max-height:180px!important}");

  // ai / insight text cards
  client.println(".ai-value{font-size:14px;font-weight:700;line-height:1.5}");
  client.println(".insight-value{font-size:14px;font-weight:400;opacity:0.75;line-height:1.6}");
  client.println("</style></head>");

  // ---- BODY ----
  client.println("<body class='dark'>");

  // TOP BAR
  client.println("<div class='top-bar'>");
  client.println("<div class='logo'>");
  client.println("<div class='logo-icon'><svg viewBox='0 0 24 24' fill='none' stroke='white' stroke-width='2'><circle cx='12' cy='12' r='9'/><path d='M2 12h20M12 2a15 15 0 010 20M12 2a15 15 0 000 20'/></svg></div>");
  client.println("<span class='logo-text'>GeoSense AI</span></div>");
  client.println("<button class='toggle-btn' onclick='toggleTheme()'>&#9680; Theme</button>");
  client.println("</div>");

  // HEADER
  client.println("<div class='header'>EARTH OBSERVATION</div>");
  client.println("<div class='sub'>AI Geospatial Monitor &mdash; Live Sensor Fusion</div>");

  // ---- SENSOR READINGS ----
  client.println("<div class='section-label'>SENSOR READINGS</div>");
  client.println("<div class='grid'>");

  // Soil card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>Soil Moisture</div>");
  client.println("<div class='card-value accent-gold'>" + String(soil) + "<span class='card-unit'>raw</span></div>");
  client.println("<div class='bar-row'><div class='bar-track'><div class='bar-fill' style='width:" + String(soilPct) + "%;background:linear-gradient(90deg,#ffd166,#ff9f43)'></div></div><div class='bar-pct'>" + String(soilPct) + "%</div></div>");
  client.println("</div>");

  // Temperature card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>Temperature</div>");
  client.println("<div class='card-value accent-red'>" + String(temp, 1) + "<span class='card-unit'>&deg;C</span></div>");
  client.println("<div class='bar-row'><div class='bar-track'><div class='bar-fill' style='width:" + String(tempPct) + "%;background:linear-gradient(90deg,#ff4d4d,#ff6b6b)'></div></div><div class='bar-pct'>" + String(tempPct) + "%</div></div>");
  client.println("</div>");

  // Humidity card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>Humidity</div>");
  client.println("<div class='card-value accent-blue'>" + String(hum, 0) + "<span class='card-unit'>%</span></div>");
  client.println("<div class='bar-row'><div class='bar-track'><div class='bar-fill' style='width:" + String(humPct) + "%;background:linear-gradient(90deg,#00c6ff,#0072ff)'></div></div><div class='bar-pct'>" + String(humPct) + "%</div></div>");
  client.println("</div>");

  // Vibration card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>Vibration</div>");
  client.println("<div class='card-value accent-pink'>" + String(vib) + "<span class='card-unit'>raw</span></div>");
  client.println("<div class='bar-row'><div class='bar-track'><div class='bar-fill' style='width:" + String(vibPct) + "%;background:linear-gradient(90deg,#ff6b9d,#ff4d9d)'></div></div><div class='bar-pct'>" + String(vibPct) + "%</div></div>");
  client.println("</div>");

  client.println("</div>"); // end .grid

  // ---- STATUS & INTELLIGENCE ----
  client.println("<div class='divider'></div>");
  client.println("<div class='section-label'>STATUS &amp; INTELLIGENCE</div>");
  client.println("<div class='grid'>");

  // Alert card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>System Alert</div>");
  client.println("<div class='status-badge " + badgeClass + "'><span class='status-dot'></span>" + alert + "</div>");
  client.println("</div>");

  // AI Fusion card (spans 2 cols)
  client.println("<div class='card' style='grid-column:span 2'>");
  client.println("<div class='card-label'>AI Fusion Status</div>");
  client.println("<div class='ai-value' style='color:" + aiColor + "'>" + aiFusion + "</div>");
  client.println("</div>");

  // Insight card
  client.println("<div class='card'>");
  client.println("<div class='card-label'>Trend Insight</div>");
  client.println("<div class='insight-value'>" + insight + "</div>");
  client.println("</div>");

  client.println("</div>"); // end .grid

  // ---- HISTORICAL GRAPHS ----
  client.println("<div class='divider'></div>");
  client.println("<div class='section-label'>HISTORICAL GRAPHS</div>");
  client.println("<div class='charts-grid'>");

  client.println("<div class='chart-card'><div class='chart-label'>Soil Moisture &mdash; Last 10 Readings</div><canvas id='soilChart'></canvas></div>");
  client.println("<div class='chart-card'><div class='chart-label'>Temperature &mdash; Last 10 Readings</div><canvas id='tempChart'></canvas></div>");

  client.println("</div>"); // end .charts-grid

  // ---- JAVASCRIPT ----
  client.println("<script>");

  // Data arrays
  client.print("var soil=[");
  for (int i = 0; i < 10; i++) { client.print(soilHistory[i]); if (i < 9) client.print(","); }
  client.println("];");

  client.print("var temp=[");
  for (int i = 0; i < 10; i++) { client.print(tempHistory[i]); if (i < 9) client.print(","); }
  client.println("];");

  // Shared chart config
  client.println("var isDark=true;");
  client.println("function gridColor(){return isDark?'rgba(255,255,255,0.05)':'rgba(0,0,0,0.06)';}");
  client.println("function tickColor(){return isDark?'rgba(255,255,255,0.3)':'rgba(0,0,0,0.4)';}");

  client.println("function makeOpts(){return{responsive:true,plugins:{legend:{display:false},tooltip:{mode:'index',intersect:false,backgroundColor:'rgba(10,20,40,0.88)',titleColor:'#00ffcc',bodyColor:'#aac8ff',borderColor:'rgba(0,198,255,0.2)',borderWidth:1}},scales:{x:{grid:{color:gridColor()},ticks:{color:tickColor(),font:{size:10}}},y:{grid:{color:gridColor()},ticks:{color:tickColor(),font:{size:10}}}}}}");

  // Build charts
  client.println("var soilChart=new Chart(document.getElementById('soilChart'),{type:'line',data:{labels:['1','2','3','4','5','6','7','8','9','10'],datasets:[{label:'Soil',data:soil,borderColor:'#ffd166',borderWidth:2,pointBackgroundColor:'#ffd166',pointRadius:3,tension:0.4,fill:true,backgroundColor:'rgba(255,209,102,0.07)'}]},options:makeOpts()});");
  client.println("var tempChart=new Chart(document.getElementById('tempChart'),{type:'line',data:{labels:['1','2','3','4','5','6','7','8','9','10'],datasets:[{label:'Temp',data:temp,borderColor:'#ff4d4d',borderWidth:2,pointBackgroundColor:'#ff4d4d',pointRadius:3,tension:0.4,fill:true,backgroundColor:'rgba(255,77,77,0.07)'}]},options:makeOpts()});");

  // Theme toggle
  client.println("function toggleTheme(){");
  client.println("  isDark=!isDark;");
  client.println("  document.body.classList.toggle('light');");
  client.println("  document.body.classList.toggle('dark');");
  client.println("  [soilChart,tempChart].forEach(function(c){");
  client.println("    c.options.scales.x.grid.color=gridColor();");
  client.println("    c.options.scales.y.grid.color=gridColor();");
  client.println("    c.options.scales.x.ticks.color=tickColor();");
  client.println("    c.options.scales.y.ticks.color=tickColor();");
  client.println("    c.update();");
  client.println("  });");
  client.println("}");

  client.println("</script></body></html>");

  client.stop();
}
