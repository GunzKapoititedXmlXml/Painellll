#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <Preferences.h>

#define NAPT 1000
#define NAPT_PORT 10

Preferences prefs;

const char* DEFAULT_AP_SSID = "wifi voucher";
const char* SECRET_ADMIN_CODE = "gunzxyz123";
const char* FILE_VOUCHERS = "/vouchers.json";

AsyncWebServer server(80);
DNSServer dnsServer;
IPAddress apIP(192, 168, 4, 1);

String apSSID = "";
String apPass = "";
String staSSID = "";
String staPass = "";
bool isAdminLoggedIn = false;
String scanResultsHTML = "";
String statusMsg = "";
String apStatusMsg = "";

bool RepeaterIsWorking = true;
int ledState = LOW;
unsigned long previousMillis = 0;
long delay_time = 0;

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Login Voucher</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: sans-serif; }
  body { background: linear-gradient(135deg, #0f2027, #203a43, #2c5364); min-height: 100vh; display: flex; align-items: center; justify-content: center; padding: 20px; color: #333; }
  @keyframes fadeInUp { from { opacity: 0; transform: translateY(30px); } to { opacity: 1; transform: translateY(0); } }
  .card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 20px; padding: 40px 30px; width: 100%; max-width: 400px; box-shadow: 0 15px 35px rgba(0,0,0,0.2); animation: fadeInUp 0.6s cubic-bezier(0.16, 1, 0.3, 1); text-align: center; }
  .logo { width: 70px; height: 70px; background: linear-gradient(135deg, #007bff, #0056b3); border-radius: 50%; margin: 0 auto 20px; display: flex; align-items: center; justify-content: center; color: #fff; font-size: 32px; font-weight: 600; box-shadow: 0 8px 20px rgba(0, 123, 255, 0.4); }
  h2 { font-size: 24px; font-weight: 600; margin-bottom: 8px; color: #0f2027; }
  .subtitle { color: #666; font-size: 14px; margin-bottom: 30px; font-weight: 300; }
  .input-group { position: relative; margin-bottom: 20px; }
  input[type="text"] { width: 100%; padding: 16px; border: 2px solid #e1e5ee; border-radius: 12px; font-size: 16px; text-align: center; letter-spacing: 4px; font-weight: 600; text-transform: uppercase; transition: all 0.3s ease; background: #f8f9fa; }
  input[type="text"]:focus { outline: none; border-color: #007bff; background: #fff; box-shadow: 0 0 0 4px rgba(0,123,255,0.1); }
  button { width: 100%; padding: 16px; background: linear-gradient(135deg, #007bff, #0056b3); color: #fff; border: none; border-radius: 12px; font-size: 16px; font-weight: 600; cursor: pointer; transition: all 0.3s ease; box-shadow: 0 4px 15px rgba(0,123,255,0.3); }
  button:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(0,123,255,0.4); }
  button:active { transform: translateY(0); }
  .msg { padding: 14px; border-radius: 12px; font-size: 14px; margin-bottom: 20px; animation: fadeInUp 0.4s ease; }
  .msg.ok  { background: #d4edda; color: #155724; border: 1px solid #c3e6cb; }
  .msg.err { background: #f8d7da; color: #721c24; border: 1px solid #f5c6cb; }
  .msg.warn { background: #fff3cd; color: #856404; border: 1px solid #ffeeba; }
</style>
</head>
<body>
<div class="card">
  <div class="logo">W</div>
  <h2>Login Voucher</h2>
  <p class="subtitle">Masukkan kode voucher untuk mengakses internet</p>
  %MSG%
  <form action="/activate" method="POST">
    <div class="input-group">
      <input type="text" id="code" name="code" placeholder="XXXXXX" maxlength="20" required autofocus>
    </div>
    <button type="submit">Aktifkan Voucher</button>
  </form>
</div>
</body>
</html>
)rawliteral";

const char admin_home_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Menu Administrator</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: sans-serif; }
  body { background: #eef2f6; color: #333; padding: 20px; min-height: 100vh; display: flex; align-items: center; justify-content: center; }
  .container { max-width: 500px; width: 100%; }
  .header { background: linear-gradient(135deg, #232526, #414345); color: #fff; border-radius: 16px; padding: 24px 30px; margin-bottom: 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 8px 20px rgba(0,0,0,0.15); }
  .header h1 { font-size: 20px; font-weight: 600; }
  .header .logout { color: #fff; text-decoration: none; font-size: 14px; padding: 10px 18px; border: 1px solid rgba(255,255,255,0.3); border-radius: 10px; transition: all 0.3s; }
  .header .logout:hover { background: rgba(255,255,255,0.1); border-color: rgba(255,255,255,0.5); }
  .menu-grid { display: flex; flex-direction: column; gap: 15px; }
  .menu-btn { display: block; background: #fff; padding: 24px; border-radius: 16px; text-decoration: none; color: #232526; box-shadow: 0 4px 15px rgba(0,0,0,0.03); transition: all 0.3s; border-left: 5px solid #007bff; }
  .menu-btn:hover { transform: translateY(-3px); box-shadow: 0 8px 25px rgba(0,0,0,0.08); }
  .menu-btn h3 { font-size: 18px; margin-bottom: 5px; }
  .menu-btn p { font-size: 13px; color: #666; }
  .menu-btn.voucher { border-left-color: #f39c12; }
  .menu-btn.setting { border-left-color: #e74c3c; }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Menu Administrator</h1>
    <a href="/logout_admin" class="logout">Logout</a>
  </div>
  <div class="menu-grid">
    <a href="/admin_repeater" class="menu-btn">
      <h3>Konfigurasi Repeater</h3>
      <p>Scan WiFi dan hubungkan ke jaringan sumber.</p>
    </a>
    <a href="/admin_voucher" class="menu-btn voucher">
      <h3>Generate Voucher</h3>
      <p>Buat kode voucher baru, atur durasi, dan lihat daftar voucher.</p>
    </a>
    <a href="/admin_ap_settings" class="menu-btn setting">
      <h3>Pengaturan WiFi Voucher</h3>
      <p>Ubah nama WiFi (SSID) dan tambahkan password keamanan.</p>
    </a>
  </div>
</div>
</body>
</html>
)rawliteral";

const char admin_repeater_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Konfigurasi Repeater</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: sans-serif; }
  body { background: #eef2f6; color: #333; padding: 20px; min-height: 100vh; }
  .container { max-width: 800px; margin: 0 auto; }
  .header { background: linear-gradient(135deg, #232526, #414345); color: #fff; border-radius: 16px; padding: 24px 30px; margin-bottom: 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 8px 20px rgba(0,0,0,0.15); }
  .header h1 { font-size: 20px; font-weight: 600; }
  .header .back { color: #fff; text-decoration: none; font-size: 14px; padding: 10px 18px; border: 1px solid rgba(255,255,255,0.3); border-radius: 10px; transition: all 0.3s; }
  .header .back:hover { background: rgba(255,255,255,0.1); border-color: rgba(255,255,255,0.5); }
  .card { background: #fff; border-radius: 16px; padding: 30px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(0,0,0,0.03); }
  .card h2 { font-size: 18px; color: #232526; margin-bottom: 20px; padding-bottom: 15px; border-bottom: 1px solid #eee; font-weight: 600; }
  .status-line { display: flex; justify-content: space-between; align-items: center; gap: 10px; margin-bottom: 20px; font-size: 14px; color: #666; background: #f8f9fa; padding: 12px 16px; border-radius: 10px; }
  .status-text { display: flex; align-items: center; gap: 10px; }
  .dot { width: 12px; height: 12px; border-radius: 50%; display: inline-block; }
  .dot.on  { background: #28a745; box-shadow: 0 0 0 3px rgba(40,167,69,0.2); }
  .dot.off { background: #dc3545; box-shadow: 0 0 0 3px rgba(220,53,69,0.2); }
  .btn-refresh { background: #007bff; color: #fff; text-decoration: none; padding: 6px 12px; border-radius: 6px; font-size: 13px; font-weight: 600; transition: background 0.2s; }
  .btn-refresh:hover { background: #0056b3; }
  .msg-box { padding: 15px; border-radius: 10px; font-size: 14px; margin-bottom: 20px; }
  label { display: block; font-size: 14px; font-weight: 500; color: #444; margin-bottom: 8px; margin-top: 15px; }
  input { width: 100%; padding: 14px; border: 2px solid #e1e5ee; border-radius: 10px; font-size: 14px; transition: all 0.3s; background: #f8f9fa; }
  input:focus { outline: none; border-color: #007bff; background: #fff; box-shadow: 0 0 0 4px rgba(0,123,255,0.1); }
  .row { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; }
  @media (max-width: 600px) { .row { grid-template-columns: 1fr; } }
  
  button { padding: 14px 24px; background: linear-gradient(135deg, #007bff, #0056b3); color: #fff; border: none; border-radius: 10px; font-size: 15px; font-weight: 600; cursor: pointer; margin-top: 20px; transition: all 0.3s; box-shadow: 0 4px 10px rgba(0,123,255,0.2); }
  button:hover { transform: translateY(-2px); box-shadow: 0 6px 15px rgba(0,123,255,0.3); }
  button.full { width: 100%; }
  button.scan { background: linear-gradient(135deg, #28a745, #1e7e34); box-shadow: 0 4px 10px rgba(40,167,69,0.2); margin-bottom: 15px; }
  button.scan:hover { box-shadow: 0 6px 15px rgba(40,167,69,0.3); }
  
  .wifi-item { display: flex; justify-content: space-between; align-items: center; padding: 14px; border-bottom: 1px solid #eee; font-size: 14px; transition: background 0.2s; }
  .wifi-item:hover { background: #f8f9fa; }
  .wifi-name { font-weight: 600; color: #333; }
  .wifi-info { font-size: 13px; color: #888; margin-left: 10px; }
  .wifi-lock { color: #dc3545; font-weight: 600; font-size: 13px; margin-left: 8px; }
  .wifi-open { color: #28a745; font-weight: 600; font-size: 13px; margin-left: 8px; }
  .btn-connect { background: #007bff; color: #fff; text-decoration: none; padding: 8px 16px; border-radius: 8px; font-size: 13px; font-weight: 600; transition: background 0.2s; }
  .btn-connect:hover { background: #0056b3; }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Konfigurasi Repeater</h1>
    <a href="/admin_home" class="back">Kembali</a>
  </div>
  
  <div class="card">
    <h2>Pengaturan WiFi Repeater</h2>
    <div class="status-line">
      <div class="status-text">
        <span class="dot %STA_DOT%"></span>
        <span>Status: <b>%STA_STATUS%</b> %STA_SSID_INFO%</span>
      </div>
      <a href="/admin_repeater" class="btn-refresh">Refresh Status</a>
    </div>
    
    %STATUS_MSG%
    
    <form action="/scan" method="POST">
      <button type="submit" class="scan full">Scan Jaringan WiFi di Sekitar</button>
    </form>
    %SCAN_RESULTS%

    <div style="margin-top: 30px; border-top: 1px dashed #ccc; padding-top: 20px;">
      <h3 style="font-size: 16px; margin-bottom: 10px; color: #007bff; font-weight: 600;">Hubungkan ke WiFi Sumber Manual</h3>
      <form action="/connect" method="POST">
        <label>Nama WiFi (SSID)</label>
        <input type="text" name="ssid" placeholder="Nama WiFi Sumber" value="%CUR_SSID%" required>
        <label>Password WiFi (Kosongkan jika Open)</label>
        <input type="password" name="pass" placeholder="Masukkan Password (jika ada)">
        <button type="submit" class="full">Hubungkan</button>
      </form>
    </div>
  </div>
</div>
</body>
</html>
)rawliteral";

const char admin_ap_settings_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Pengaturan WiFi Voucher</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: sans-serif; }
  body { background: #eef2f6; color: #333; padding: 20px; min-height: 100vh; }
  .container { max-width: 800px; margin: 0 auto; }
  .header { background: linear-gradient(135deg, #232526, #414345); color: #fff; border-radius: 16px; padding: 24px 30px; margin-bottom: 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 8px 20px rgba(0,0,0,0.15); }
  .header h1 { font-size: 20px; font-weight: 600; }
  .header .back { color: #fff; text-decoration: none; font-size: 14px; padding: 10px 18px; border: 1px solid rgba(255,255,255,0.3); border-radius: 10px; transition: all 0.3s; }
  .header .back:hover { background: rgba(255,255,255,0.1); border-color: rgba(255,255,255,0.5); }
  .card { background: #fff; border-radius: 16px; padding: 30px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(0,0,0,0.03); }
  .card h2 { font-size: 18px; color: #232526; margin-bottom: 20px; padding-bottom: 15px; border-bottom: 1px solid #eee; font-weight: 600; }
  .msg-box { padding: 15px; border-radius: 10px; font-size: 14px; margin-bottom: 20px; }
  label { display: block; font-size: 14px; font-weight: 500; color: #444; margin-bottom: 8px; margin-top: 15px; }
  input { width: 100%; padding: 14px; border: 2px solid #e1e5ee; border-radius: 10px; font-size: 14px; transition: all 0.3s; background: #f8f9fa; }
  input:focus { outline: none; border-color: #007bff; background: #fff; box-shadow: 0 0 0 4px rgba(0,123,255,0.1); }
  button { padding: 14px 24px; background: linear-gradient(135deg, #e74c3c, #c0392b); color: #fff; border: none; border-radius: 10px; font-size: 15px; font-weight: 600; cursor: pointer; margin-top: 20px; transition: all 0.3s; box-shadow: 0 4px 10px rgba(231,76,60,0.2); width: 100%; }
  button:hover { transform: translateY(-2px); box-shadow: 0 6px 15px rgba(231,76,60,0.3); }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Pengaturan WiFi Voucher</h1>
    <a href="/admin_home" class="back">Kembali</a>
  </div>
  
  <div class="card">
    <h2>Ubah Nama & Password WiFi</h2>
    %AP_STATUS_MSG%
    <p style="font-size: 13px; color: #666; margin-bottom: 15px;">Ubah nama WiFi (SSID) dan tambahkan password keamanan. Jika diubah, perangkat akan restart otomatis dan Anda harus terhubung ulang menggunakan WiFi yang baru.</p>
    <form action="/save_ap_settings" method="POST">
      <label>Nama WiFi (SSID)</label>
      <input type="text" name="ap_ssid" value="%CUR_AP_SSID%" required>
      <label>Password WiFi (Minimal 8 karakter, kosongkan jika ingin terbuka)</label>
      <input type="text" name="ap_pass" placeholder="Kosongkan jika ingin Open" value="%CUR_AP_PASS%">
      <button type="submit">Simpan & Restart</button>
    </form>
  </div>
</div>
</body>
</html>
)rawliteral";

const char admin_voucher_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Generate Voucher</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: sans-serif; }
  body { background: #eef2f6; color: #333; padding: 20px; min-height: 100vh; }
  .container { max-width: 800px; margin: 0 auto; }
  .header { background: linear-gradient(135deg, #232526, #414345); color: #fff; border-radius: 16px; padding: 24px 30px; margin-bottom: 20px; display: flex; justify-content: space-between; align-items: center; box-shadow: 0 8px 20px rgba(0,0,0,0.15); }
  .header h1 { font-size: 20px; font-weight: 600; }
  .header .back { color: #fff; text-decoration: none; font-size: 14px; padding: 10px 18px; border: 1px solid rgba(255,255,255,0.3); border-radius: 10px; transition: all 0.3s; }
  .header .back:hover { background: rgba(255,255,255,0.1); border-color: rgba(255,255,255,0.5); }
  .card { background: #fff; border-radius: 16px; padding: 30px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(0,0,0,0.03); }
  .card h2 { font-size: 18px; color: #232526; margin-bottom: 20px; padding-bottom: 15px; border-bottom: 1px solid #eee; font-weight: 600; }
  .msg-box { padding: 15px; border-radius: 10px; font-size: 14px; margin-bottom: 20px; }
  label { display: block; font-size: 14px; font-weight: 500; color: #444; margin-bottom: 8px; margin-top: 15px; }
  input { width: 100%; padding: 14px; border: 2px solid #e1e5ee; border-radius: 10px; font-size: 14px; transition: all 0.3s; background: #f8f9fa; }
  input:focus { outline: none; border-color: #007bff; background: #fff; box-shadow: 0 0 0 4px rgba(0,123,255,0.1); }
  .row { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; }
  @media (max-width: 600px) { .row { grid-template-columns: 1fr; } }
  
  button { padding: 14px 24px; background: linear-gradient(135deg, #007bff, #0056b3); color: #fff; border: none; border-radius: 10px; font-size: 15px; font-weight: 600; cursor: pointer; margin-top: 20px; transition: all 0.3s; box-shadow: 0 4px 10px rgba(0,123,255,0.2); }
  button:hover { transform: translateY(-2px); box-shadow: 0 6px 15px rgba(0,123,255,0.3); }
  button.full { width: 100%; }
  button.danger { background: linear-gradient(135deg, #dc3545, #b71c1c); box-shadow: 0 4px 10px rgba(220,53,69,0.2); }
  button.danger:hover { box-shadow: 0 6px 15px rgba(220,53,69,0.3); }
  
  table { width: 100%; border-collapse: collapse; margin-top: 15px; font-size: 14px; }
  th { text-align: left; padding: 14px 12px; background: #f8f9fa; color: #666; font-size: 13px; font-weight: 600; border-bottom: 2px solid #eee; }
  td { padding: 14px 12px; border-bottom: 1px solid #f0f0f0; color: #444; }
  tr:hover td { background: #fafbfc; }
  td.code { font-weight: 700; font-family: monospace; font-size: 16px; color: #007bff; }
  .badge { display: inline-block; padding: 6px 14px; border-radius: 20px; font-size: 12px; font-weight: 600; }
  .badge.aktif   { background: #d4edda; color: #155724; }
  .badge.terpakai{ background: #e2e3e5; color: #383d41; }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Generate Voucher</h1>
    <a href="/admin_home" class="back">Kembali</a>
  </div>
  
  <div class="card">
    <h2>Buat Voucher Baru</h2>
    <form action="/create_voucher" method="POST">
      <label>Kode Voucher (Biarkan kosong untuk 1-klik generate acak)</label>
      <input type="text" name="code" placeholder="Contoh: ABC123">
      <div class="row">
        <div>
          <label>Durasi (menit)</label>
          <input type="number" name="duration" value="720" min="1" required>
        </div>
        <div>
          <label>Jumlah Voucher</label>
          <input type="number" name="qty" value="1" min="1" max="20" required>
        </div>
      </div>
      <button type="submit" class="full">Generate & Buat Voucher</button>
    </form>
  </div>

  <div class="card">
    <h2>Daftar Voucher</h2>
    <table>
      <thead>
        <tr>
          <th>Kode</th>
          <th>Durasi</th>
          <th>Status</th>
        </tr>
      </thead>
      <tbody>%VOUCHER_TABLE%</tbody>
    </table>
    <form action="/clear_used" method="POST">
      <button type="submit" class="danger full">Hapus Semua Voucher Terpakai</button>
    </form>
  </div>
</div>
</body>
</html>
)rawliteral";

String loadVouchers() {
  if (!LittleFS.exists(FILE_VOUCHERS)) return "[]";
  File f = LittleFS.open(FILE_VOUCHERS, "r");
  String data = f.readString();
  f.close();
  if (data.length() == 0) return "[]";
  return data;
}

bool saveVouchers(const String& json) {
  File f = LittleFS.open(FILE_VOUCHERS, "w");
  if (!f) return false;
  f.print(json);
  f.close();
  return true;
}

int checkVoucher(String code) {
  DynamicJsonDocument doc(4096);
  deserializeJson(doc, loadVouchers());
  JsonArray arr = doc.as<JsonArray>();
  for (JsonObject v : arr) {
    if (String(v["code"].as<const char*>()) == code) {
      if (v["used"] == true) return -2;
      return v["duration"].as<int>();
    }
  }
  return -1;
}

bool markVoucherUsed(String code) {
  DynamicJsonDocument doc(4096);
  deserializeJson(doc, loadVouchers());
  JsonArray arr = doc.as<JsonArray>();
  bool found = false;
  for (JsonObject v : arr) {
    if (String(v["code"].as<const char*>()) == code) {
      v["used"] = true;
      v["usedAt"] = millis();
      found = true;
      break;
    }
  }
  if (!found) return false;
  String out;
  serializeJson(doc, out);
  return saveVouchers(out);
}

String generateCode(int len) {
  const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  String s = "";
  for (int i = 0; i < len; i++) s += chars[random(0, sizeof(chars) - 1)];
  return s;
}

bool createVoucher(String code, int duration, int qty) {
  DynamicJsonDocument doc(4096);
  deserializeJson(doc, loadVouchers());
  JsonArray arr = doc.as<JsonArray>();
  for (int i = 0; i < qty; i++) {
    String c = code;
    if (c.length() == 0 || qty > 1) c = generateCode(6);
    JsonObject v = arr.createNestedObject();
    v["code"] = c;
    v["duration"] = duration;
    v["used"] = false;
    v["usedAt"] = 0;
  }
  String out;
  serializeJson(doc, out);
  return saveVouchers(out);
}

void clearUsedVouchers() {
  DynamicJsonDocument doc(4096);
  deserializeJson(doc, loadVouchers());
  JsonArray arr = doc.as<JsonArray>();
  DynamicJsonDocument newDoc(4096);
  JsonArray out = newDoc.to<JsonArray>();
  for (JsonObject v : arr) {
    if (v["used"] != true) {
      JsonObject n = out.createNestedObject();
      n["code"] = v["code"];
      n["duration"] = v["duration"];
      n["used"] = false;
      n["usedAt"] = 0;
    }
  }
  String s;
  serializeJson(out, s);
  saveVouchers(s);
}

String processor(const String& var) {
  if (var == "STA_STATUS") {
    return (WiFi.status() == WL_CONNECTED) ? "Terhubung" : "Tidak Terhubung";
  }
  if (var == "STA_DOT") {
    return (WiFi.status() == WL_CONNECTED) ? "on" : "off";
  }
  if (var == "STA_SSID_INFO") {
    return (WiFi.status() == WL_CONNECTED) ? ("(" + WiFi.SSID() + ")") : "";
  }
  if (var == "CUR_SSID") {
    return staSSID;
  }
  if (var == "STATUS_MSG") {
    return statusMsg;
  }
  if (var == "SCAN_RESULTS") {
    return scanResultsHTML;
  }
  if (var == "CUR_AP_SSID") {
    return apSSID;
  }
  if (var == "CUR_AP_PASS") {
    return apPass;
  }
  if (var == "AP_STATUS_MSG") {
    return apStatusMsg;
  }
  if (var == "VOUCHER_TABLE") {
    DynamicJsonDocument doc(4096);
    deserializeJson(doc, loadVouchers());
    JsonArray arr = doc.as<JsonArray>();
    String html = "";
    for (JsonObject v : arr) {
      bool used = v["used"] | false;
      html += "<tr><td class='code'>";
      html += String(v["code"].as<const char*>());
      html += "</td><td>";
      html += String(v["duration"].as<int>());
      html += " menit</td><td><span class='badge ";
      html += used ? "terpakai'>Terpakai" : "aktif'>Aktif";
      html += "</span></td></tr>";
    }
    if (html.length() == 0) {
      html += "<tr><td colspan='3' style='text-align:center; color:#999;'>Belum ada voucher.</td></tr>";
    }
    return html;
  }
  if (var == "MSG") return "";
  return String();
}

void onWiFiEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("STA Got IP, enabling NAPT...");
      WiFi.AP.enableNAPT(true);
      break;
    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
      Serial.println("STA Lost IP, disabling NAPT...");
      WiFi.AP.enableNAPT(false);
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("STA Disconnected, disabling NAPT...");
      WiFi.AP.enableNAPT(false);
      break;
    default:
      break;
  }
}

void setup() {
  delay(1000);
  pinMode(0, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, 1);
  Serial.begin(115200);

  LittleFS.begin();
  if (!LittleFS.exists(FILE_VOUCHERS)) saveVouchers("[]");

  prefs.begin("wifi-config", false);
  staSSID = prefs.getString("ssid", "");
  staPass = prefs.getString("pass", "");
  apSSID = prefs.getString("ap_ssid", DEFAULT_AP_SSID);
  apPass = prefs.getString("ap_pass", "");
  prefs.end();

  if (apSSID.length() == 0) apSSID = DEFAULT_AP_SSID;
  if (apPass.length() > 0 && apPass.length() < 8) apPass = "";

  WiFi.persistent(false);
  WiFi.setAutoConnect(false);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(true);

  Network.onEvent(onWiFiEvent);

  WiFi.AP.begin();
  WiFi.AP.config(apIP, apIP, IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2), IPAddress(8, 8, 8, 8));

  if (apPass.length() > 0) {
    WiFi.AP.create(apSSID.c_str(), apPass.c_str());
  } else {
    WiFi.AP.create(apSSID.c_str(), NULL);
  }

  if (!WiFi.AP.waitStatusBits(ESP_NETIF_STARTED_BIT, 1000)) {
    Serial.println("Failed to start AP!");
  }

  if (staSSID.length() > 0) {
    Serial.printf("\nMenghubungkan ke WiFi Sumber: %s\n", staSSID.c_str());
    WiFi.begin(staSSID.c_str(), staPass.c_str());

    int timeout_counter = 0;
    while (WiFi.status() != WL_CONNECTED) {
      if (timeout_counter >= 40) {
        Serial.println("\nGagal terhubung ke WiFi Sumber, lanjut buka Web Server.");
        break;
      }
      Serial.print('.');
      timeout_counter++;
      digitalWrite(LED_BUILTIN, 0);
      delay(500);
    }

    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\nSTA Terhubung! IP: %s\n", WiFi.localIP().toString().c_str());
      delay_time = 200;
    } else {
      delay_time = 1000;
    }
  } else {
    delay_time = 1000;
  }

  dnsServer.start(53, "*", apIP);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req){
    String html = String(index_html);
    html.replace("%MSG%", "");
    req->send(200, "text/html", html);
  });

  server.on("/activate", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!req->hasParam("code", true)) { req->redirect("/"); return; }
    String code = req->getParam("code", true)->value();
    code.trim(); code.toUpperCase();

    if (code == "GUNZXYZ123") {
      isAdminLoggedIn = true;
      scanResultsHTML = "";
      statusMsg = "";
      apStatusMsg = "";
      req->send_P(200, "text/html", admin_home_html);
      return;
    }

    int dur = checkVoucher(code);
    String msg = "";
    if (dur == -1) {
      msg = "<div class='msg err'>Kode voucher tidak ditemukan. Periksa kembali.</div>";
    } else if (dur == -2) {
      msg = "<div class='msg err'>Voucher ini sudah pernah digunakan.</div>";
    } else {
      markVoucherUsed(code);
      if (WiFi.status() == WL_CONNECTED) {
        msg = "<div class='msg ok'>Voucher berhasil diaktifkan. Masa aktif: <b>" + String(dur) + " menit</b>. Selamat menggunakan internet.<br><br><small>Halaman akan tertutup otomatis...</small></div>";
        msg += "<script>setTimeout(function() { window.location.href='http://connectivitycheck.gstatic.com/generate_204'; }, 1500);</script>";
      } else {
        msg = "<div class='msg warn'>Voucher berhasil diaktifkan. <b>Namun, WiFi Sumber (Repeater) saat ini belum terhubung ke internet.</b> Anda bisa mulai browsing ketika Admin telah menyambungkan Repeater.</div>";
      }
    }
    String html = String(index_html);
    html.replace("%MSG%", msg);
    req->send(200, "text/html", html);
  });

  server.on("/admin_home", HTTP_GET, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    req->send_P(200, "text/html", admin_home_html);
  });

  server.on("/admin_repeater", HTTP_GET, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    req->send_P(200, "text/html", admin_repeater_html, processor);
  });

  server.on("/admin_voucher", HTTP_GET, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    req->send_P(200, "text/html", admin_voucher_html, processor);
  });

  server.on("/admin_ap_settings", HTTP_GET, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    req->send_P(200, "text/html", admin_ap_settings_html, processor);
  });

  server.on("/save_ap_settings", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    String newSSID = req->hasParam("ap_ssid", true) ? req->getParam("ap_ssid", true)->value() : "";
    String newPass = req->hasParam("ap_pass", true) ? req->getParam("ap_pass", true)->value() : "";

    newSSID.trim();
    newPass.trim();

    if (newSSID.length() == 0) {
      apStatusMsg = "<div class='msg-box' style='background:#f8d7da; color:#721c24;'>Nama WiFi (SSID) tidak boleh kosong!</div>";
      req->send_P(200, "text/html", admin_ap_settings_html, processor);
      return;
    }

    if (newPass.length() > 0 && newPass.length() < 8) {
      apStatusMsg = "<div class='msg-box' style='background:#f8d7da; color:#721c24;'>Password minimal 8 karakter! Biarkan kosong jika ingin WiFi terbuka.</div>";
      req->send_P(200, "text/html", admin_ap_settings_html, processor);
      return;
    }

    prefs.begin("wifi-config", false);
    prefs.putString("ap_ssid", newSSID);
    prefs.putString("ap_pass", newPass);
    prefs.end();

    String successHtml = "<html><body style='text-align:center; padding:50px; font-family:sans-serif;'><h3>Pengaturan WiFi berhasil disimpan!</h3><p>Perangkat akan restart dalam 3 detik. Silakan sambungkan kembali perangkat Anda ke WiFi: <b>" + newSSID + "</b></p><script>setTimeout(function(){ window.location.href='/'; }, 3000);</script></body></html>";
    req->send(200, "text/html", successHtml);

    delay(4000);
    ESP.restart();
  });

  server.on("/scan", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }

    String loadingHtml = "<html><body style='text-align:center; padding:50px; font-family:sans-serif;'><h3>Sedang memindai jaringan WiFi...</h3><p>Mohon tunggu 3 detik, halaman akan otomatis kembali.</p><script>setTimeout(function(){ window.location.href='/admin_repeater'; }, 4000);</script></body></html>";
    req->send(200, "text/html", loadingHtml);

    WiFi.mode(WIFI_STA);
    delay(100);

    int n = WiFi.scanNetworks();

    WiFi.mode(WIFI_AP_STA);
    if (apPass.length() > 0) {
      WiFi.softAP(apSSID.c_str(), apPass.c_str());
    } else {
      WiFi.softAP(apSSID.c_str());
    }
    if (staSSID.length() > 0 && WiFi.status() != WL_CONNECTED) {
      WiFi.begin(staSSID.c_str(), staPass.c_str());
    }

    scanResultsHTML = "<div style='margin-top:15px; max-height:250px; overflow-y:auto; background:#f8f9fa; padding:10px; border-radius:12px; border: 1px solid #eee;'>";
    scanResultsHTML += "<b style='display:block; padding:10px 0; border-bottom:1px solid #ddd;'>Hasil Scan WiFi:</b>";

    if (n == 0) {
      scanResultsHTML += "<span style='color:red; padding:10px; display:block;'>Tidak ada WiFi ditemukan.</span>";
    } else {
      for (int i = 0; i < n; ++i) {
        String ssid = WiFi.SSID(i);
        int rssi = WiFi.RSSI(i);
        wifi_auth_mode_t enc = WiFi.encryptionType(i);

        scanResultsHTML += "<div class='wifi-item'>";
        scanResultsHTML += "<div>";
        scanResultsHTML += "<span class='wifi-name'>" + ssid + "</span>";

        if (enc == WIFI_AUTH_OPEN) {
          scanResultsHTML += "<span class='wifi-open'>(Terbuka)</span>";
        } else {
          scanResultsHTML += "<span class='wifi-lock'>(Terkunci)</span>";
        }

        scanResultsHTML += "<span class='wifi-info'>" + String(rssi) + " dBm</span>";
        scanResultsHTML += "</div>";

        scanResultsHTML += "<a href='#' class='btn-connect' onclick='document.getElementsByName(\"ssid\")[0].value=\"" + ssid + "\"; return false;'>Pilih</a>";
        scanResultsHTML += "</div>";
      }
    }
    scanResultsHTML += "</div>";
    WiFi.scanDelete();
    statusMsg = "";
  });

  server.on("/connect", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    staSSID = req->hasParam("ssid", true) ? req->getParam("ssid", true)->value() : "";
    staPass = req->hasParam("pass", true) ? req->getParam("pass", true)->value() : "";

    if (staSSID.length() == 0) {
      statusMsg = "<div class='msg-box' style='background:#f8d7da; color:#721c24;'>SSID tidak boleh kosong!</div>";
      req->send_P(200, "text/html", admin_repeater_html, processor);
      return;
    }

    prefs.begin("wifi-config", false);
    prefs.putString("ssid", staSSID);
    prefs.putString("pass", staPass);
    prefs.end();

    WiFi.disconnect();
    if (staPass.length() == 0) {
      WiFi.begin(staSSID.c_str());
    } else {
      WiFi.begin(staSSID.c_str(), staPass.c_str());
    }

    statusMsg = "<div class='msg-box' style='background:#cce5ff; color:#004085;'>Mencoba menyambung ke " + staSSID + "... Klik 'Refresh Status' untuk mengecek.</div>";
    req->send_P(200, "text/html", admin_repeater_html, processor);
  });

  server.on("/create_voucher", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    String code = req->hasParam("code", true) ? req->getParam("code", true)->value() : "";
    int dur = req->hasParam("duration", true) ? req->getParam("duration", true)->value().toInt() : 720;
    int qty = req->hasParam("qty", true) ? req->getParam("qty", true)->value().toInt() : 1;
    if (dur < 1) dur = 720;
    if (qty < 1) qty = 1;
    code.toUpperCase();
    createVoucher(code, dur, qty);

    statusMsg = "<div class='msg-box' style='background:#d4edda; color:#155724;'>Voucher berhasil dibuat!</div>";
    req->send_P(200, "text/html", admin_voucher_html, processor);
  });

  server.on("/clear_used", HTTP_POST, [](AsyncWebServerRequest *req){
    if (!isAdminLoggedIn) { req->redirect("/"); return; }
    clearUsedVouchers();
    statusMsg = "<div class='msg-box' style='background:#d4edda; color:#155724;'>Voucher terpakai dibersihkan!</div>";
    req->send_P(200, "text/html", admin_voucher_html, processor);
  });

  server.on("/logout_admin", HTTP_GET, [](AsyncWebServerRequest *req){
    isAdminLoggedIn = false;
    req->redirect("/");
  });

  server.onNotFound([](AsyncWebServerRequest *req){
    req->redirect("http://192.168.4.1/");
  });

  server.begin();
}

void loop() {
  dnsServer.processNextRequest();

  if (digitalRead(0) == LOW) {
    LittleFS.format();
    ESP.restart();
  }

  if (RepeaterIsWorking) {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= delay_time) {
      previousMillis = currentMillis;
      if (ledState == LOW) {
        ledState = HIGH;
      } else {
        ledState = LOW;
      }
      digitalWrite(LED_BUILTIN, ledState);
    }
  }
}
