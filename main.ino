#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Preferences.h>
#include <vector>
#include <esp_system.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <pgmspace.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <lwip/etharp.h>

#define DEVICE_NAME          "HOTSPOT VOUCHER"
#define PORTAL_HOSTNAME      "hotspot.login.vcr"
#define AP_DEFAULT_SSID      "wifi voucher"
#define AP_DEFAULT_PASSWORD  ""
#define ADMIN_CODE           "gunzxyz123"
#define AP_IP                IPAddress(11,11,10,1)
#define AP_GATEWAY           IPAddress(11,11,10,1)
#define AP_SUBNET            IPAddress(255,255,255,0)

#define LED1_PIN             4
#define LED2_PIN             3
#define BOOT_PIN             9
#define LED_ACTIVE_LOW       0

#define MAX_VOUCHER_SECONDS  43200UL
#define DEFAULT_VOUCHER_SECONDS 43200UL
#define EXPIRY_CHECK_MS      3000UL
#define NTP_SERVER_1         "pool.ntp.org"
#define NTP_SERVER_2         "time.google.com"
#define TZ_INFO              "WIB-7"
#define VOUCHER_FILE         "/vouchers.json"
#define VOUCHER_TMP_FILE     "/vouchers.tmp"
#define VOUCHER_BAK_FILE     "/vouchers.bak"
#define MAX_VOUCHERS         300
#define MAX_GENERATE_QTY     50
#define PORTAL_SESSION_MS    43200000UL
#define UPSTREAM_DNS_1       "8.8.8.8"
#define UPSTREAM_DNS_2       "1.1.1.1"
#define AUTO_STA_SSID        "gunz"
#define AUTO_STA_PASS        "gunzxyz123"
#define MAX_AP_CLIENTS       10

static const char STYLE_JS[] PROGMEM = R"HSP(
<style>
:root{--bg:#090b0e;--panel:#15191e;--line:#343b43;--muted:#aab2bb;--cyan:#38bdf8;--blue:#2563eb;--green:#22c55e;--red:#fb7185}*{box-sizing:border-box}body{margin:0;min-height:100vh;font-family:Inter,system-ui,Arial,sans-serif;color:#f3f4f6;background-color:#090b0e;background-image:linear-gradient(45deg,rgba(255,255,255,.035) 25%,transparent 25%,transparent 75%,rgba(255,255,255,.035) 75%),linear-gradient(45deg,rgba(255,255,255,.035) 25%,transparent 25%,transparent 75%,rgba(255,255,255,.035) 75%),linear-gradient(135deg,#171b20,#080a0d 55%,#1b2026);background-position:0 0,6px 6px,0 0;background-size:12px 12px,12px 12px,100% 100%;background-attachment:fixed}a{color:inherit;text-decoration:none}.wrap{width:min(1100px,94%);margin:auto;padding:28px 0}.brand{font-weight:900;letter-spacing:1.5px;font-size:22px}.sub{color:var(--muted);font-size:13px;margin-top:5px}.card{background:rgba(18,22,27,.96);border:1px solid var(--line);border-radius:20px;padding:22px;box-shadow:0 18px 45px #0005;margin:16px 0}.login{width:min(440px,94vw);margin:8vh auto}.center{text-align:center}.logo{font-size:42px;margin:8px}.input,select{width:100%;padding:15px 16px;border-radius:12px;border:1px solid #385071;background:#101419;color:#fff;font-size:16px;margin:8px 0 14px;outline:none}.btn{border:0;border-radius:12px;padding:13px 17px;color:white;font-weight:800;background:linear-gradient(110deg,var(--cyan),var(--blue));cursor:pointer;transition:.2s;display:inline-flex;justify-content:center;align-items:center;gap:8px}.btn:hover{transform:translateY(-2px);filter:brightness(1.12)}.btn.secondary{background:#263c5d}.btn.danger{background:linear-gradient(110deg,#fb7185,#e11d48)}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:14px}.tile{padding:20px;border-radius:16px;background:linear-gradient(145deg,rgba(42,48,55,.96),rgba(17,20,24,.98));border:1px solid #3a424b;min-height:118px}.tile b{display:block;margin:8px 0}.muted{color:var(--muted)}.row{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--red);margin-right:7px}.dot.on{background:var(--green);box-shadow:0 0 12px var(--green)}.badge{padding:5px 9px;border-radius:99px;font-size:12px;font-weight:800;background:#334155}.badge.active{background:#14532d;color:#bbf7d0}.badge.used{background:#713f12;color:#fde68a}.badge.expired{background:#7f1d1d;color:#fecaca}.tablewrap{overflow:auto}table{width:100%;border-collapse:collapse;min-width:650px}th,td{text-align:left;padding:12px;border-bottom:1px solid #293d5b;font-size:13px}th{color:#9fb1cc}small{color:var(--muted)}.notice{padding:12px;border-radius:12px;margin:12px 0;background:#122d49}.error{background:#4c1d2b;color:#fecdd3}.success{background:#123b30;color:#bbf7d0}.spin{display:none;width:16px;height:16px;border:2px solid #ffffff66;border-top-color:white;border-radius:50%;animation:rot .7s linear infinite}@keyframes rot{to{transform:rotate(360deg)}}.wifi{padding:14px;border:1px solid var(--line);border-radius:12px;margin:8px 0}.wifi button{float:right}.footer{text-align:center;color:#7287a7;font-size:12px;padding:22px}.login-scene{position:relative;isolation:isolate;overflow:hidden;background:radial-gradient(circle at 50% 0%,#12365a 0,transparent 48%),rgba(18,22,27,.94)}.login-scene:before,.login-scene:after{content:"";position:absolute;z-index:-1;width:280px;height:280px;border:1px solid #38bdf833;border-radius:50%;left:50%;top:38%;transform:translate(-50%,-50%);animation:wave 4s ease-out infinite}.login-scene:after{animation-delay:2s}.wifi-mark{width:76px;height:76px;margin:8px auto 14px;filter:drop-shadow(0 0 12px #38bdf899);animation:float 3s ease-in-out infinite}.login-glow{position:fixed;inset:-40%;z-index:-1;pointer-events:none;background:conic-gradient(from 0deg,transparent,#0e749055,transparent,#2563eb44,transparent);filter:blur(70px);animation:orbit 18s linear infinite}@keyframes wave{0%{width:70px;height:70px;opacity:.75}100%{width:360px;height:360px;opacity:0}}@keyframes float{50%{transform:translateY(-8px)}}@keyframes orbit{to{transform:rotate(360deg)}}.wifi-choice{display:block;width:100%;text-align:left;background:#111a25;border:1px solid #334155;border-radius:12px;padding:14px;margin:8px 0;color:#fff;cursor:pointer}.wifi-choice.selected{border-color:#38bdf8;background:#12304a}.wifi-meta{display:block;color:#aab2bb;font-size:12px;margin-top:5px}.hidden{display:none!important}
</style>
<script>
const $=s=>document.querySelector(s);async function post(url,data){let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)});return r.json()}
function msg(id,text,ok=false){let e=$(id);if(!e)return;e.textContent=text;e.className='notice '+(ok?'success':'error');e.hidden=false}
function busy(b,on){if(!b)return;b.disabled=on;b.querySelector('.spin')?.style.setProperty('display',on?'inline-block':'none')}
</script>
)HSP";

static const char LOGIN_HTML[] PROGMEM = R"HSP(<!doctype html><html lang="id"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HOTSPOT VOUCHER</title>)HSP";
static const char LOGIN_BODY[] PROGMEM = R"HSP(</head><body><div class="login-glow"></div><main class="card login login-scene center"><svg class="wifi-mark" viewBox="0 0 100 100" fill="none" aria-label="Logo WiFi"><path d="M10 35C33 15 67 15 90 35" stroke="#38bdf8" stroke-width="8" stroke-linecap="round"/><path d="M24 51C39 38 61 38 76 51" stroke="#38bdf8" stroke-width="8" stroke-linecap="round"/><path d="M38 67C45 61 55 61 62 67" stroke="#38bdf8" stroke-width="8" stroke-linecap="round"/><circle cx="50" cy="82" r="6" fill="#38bdf8"/></svg><div class="brand">HOTSPOT VOUCHER</div><p class="sub">Akses jaringan • hotspot.login.vcr</p><form id="vf"><input class="input" name="code" placeholder="Masukkan kode voucher" maxlength="16" required autocomplete="off"><button class="btn" id="go" style="width:100%"><i class="spin"></i> MASUK JARINGAN</button></form><div id="result" class="notice" hidden></div><p class="sub">Butuh akses? Hubungi administrator jaringan.</p></main><div class="footer">Powered by HOTSPOT • ESP32-C3</div><script>
$('#vf').onsubmit=async e=>{e.preventDefault();let b=$('#go');busy(b,true);try{let d=await post('/api/login',Object.fromEntries(new FormData(e.target)));msg('#result',d.message,d.ok);if(d.ok)setTimeout(()=>location.href=d.admin?'/admin':'/welcome',d.admin?250:900)}catch(x){msg('#result','Koneksi gagal. Coba lagi.')}finally{busy(b,false)}};
</script></body></html>)HSP";

static const char ADMIN_HTML[] PROGMEM = R"HSP(<!doctype html><html lang="id"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Admin • HOTSPOT</title>)HSP";
static const char ADMIN_BODY[] PROGMEM = R"HSP(</head><body><div class="wrap"><header class="row"><div><div class="brand">HOTSPOT VOUCHER / ADMIN</div><div class="sub">Panel kontrol jaringan</div></div><button class="btn danger" onclick="location.href='/admin/logout'">Keluar</button></header><section class="grid"><a class="tile" href="#vouchers"><b>Voucher</b><small>Generate & kelola masa aktif</small></a><a class="tile" href="/repeater"><b>Repeater WiFi</b><small>Scan dan sambungkan STA</small></a><a class="tile" href="/settings"><b>Pengaturan Admin & WiFi</b><small>Ubah kode admin, SSID, dan password hotspot</small></a></section><section class="card"><div class="row"><h3>Status koneksi</h3><span id="sta"><i class="dot"></i>Memuat...</span></div><div id="net" class="muted">Memuat status jaringan...</div></section><section class="card" id="vouchers"><div class="row"><h3>Daftar voucher</h3><span class="muted">Aktif 12 jam sejak pertama digunakan</span></div><form id="inlineGen" class="row" style="margin:12px 0"><button class="btn" id="inlineMake" type="submit"><i class="spin"></i>＋ Generate voucher</button><span class="muted">Kode otomatis 8 karakter</span></form><div id="genResult" class="notice" hidden></div><div class="tablewrap"><table><thead><tr><th>Code</th><th>Durasi</th><th>Status</th><th>Sisa masa aktif</th><th>Aksi</th></tr></thead><tbody id="rows"></tbody></table></div></section></div><script>
function fmt(s){if(!s)return '—';let h=Math.floor(s/3600),m=Math.floor(s%3600/60),z=s%60;return `${h}j ${m}m ${z}d`}
async function refresh(){try{let r=await fetch('/api/admin/status',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);let d=await r.json();$('#sta').innerHTML=`<i class="dot ${d.connected?'on':''}"></i>${d.connected?'Terhubung':'Belum terhubung'}`;$('#net').textContent=`AP: ${d.ap} • STA: ${d.ssid||'—'} • IP: ${d.ip||'—'} • NAPT: ${d.napt?'Aktif':'Nonaktif'} • Sesi aktif: ${d.sessions||0}`;$('#rows').innerHTML=(d.vouchers||[]).map(v=>`<tr><td><b>${v.code}</b></td><td>${fmt(v.duration)}</td><td><span class="badge ${v.status}">${v.status==='used'?'Terpakai':v.status==='expired'?'Kadaluarsa':'Belum dipakai'}</span></td><td>${v.status==='used'?fmt(v.remaining):'—'}</td><td>${v.status==='used'||v.status==='expired'?`<button class="btn danger" onclick="del('${v.code}')">Hapus</button>`:'—'}</td></tr>`).join('')||'<tr><td colspan="5">Belum ada voucher</td></tr>'}catch(e){$('#net').textContent='Gagal memuat status. Muat ulang halaman atau login kembali.'}}
async function del(code){if(!confirm('Hapus voucher '+code+'?'))return;try{let d=await post('/api/admin/delete',{code});msg('#genResult',d.message||'Permintaan selesai',d.ok);refresh()}catch(e){msg('#genResult','Gagal menghapus voucher. Periksa koneksi.')}}
$('#inlineGen').onsubmit=async e=>{e.preventDefault();let b=$('#inlineMake');busy(b,true);try{let d=await post('/api/admin/generate',{});msg('#genResult',d.message+(d.codes?'\nKode: '+d.codes:''),d.ok);if(d.ok)refresh()}catch(e){msg('#genResult','Gagal menghubungi ESP32. Periksa koneksi.') }finally{busy(b,false)}};
refresh();setInterval(refresh,10000);
</script></body></html>)HSP";

static const char REPEATER_HTML[] PROGMEM = R"HSP(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Repeater</title>)HSP";
static const char REPEATER_BODY[] PROGMEM = R"HSP(</head><body><main class="wrap"><a class="btn secondary" href="/admin">← Admin</a><section class="card"><div class="row"><h2>Repeater WiFi</h2><button class="btn" id="scanBtn" onclick="scan()"><i class="spin"></i> Scan WiFi sekitar</button></div><p class="muted">Pilih jaringan dari hasil pemindaian. Kolom password akan muncul setelah jaringan dipilih.</p><div id="list" class="muted">Tekan Scan WiFi untuk mendeteksi jaringan sekitar.</div><form id="connect" class="hidden"><h3 id="chosen">Sambungkan jaringan</h3><input class="input" id="ssid" name="ssid" readonly required><div id="passWrap"><label>Password WiFi</label><input class="input" id="pass" name="pass" type="password" placeholder="Masukkan password jaringan"></div><button class="btn" id="connectBtn"><i class="spin"></i> Sambungkan WiFi</button></form><div id="result" class="notice" hidden></div></section></main><script>let selectedSecure=true;function esc(v){return String(v).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}async function scan(){let b=$('#scanBtn');busy(b,true);$('#list').textContent='Memindai jaringan WiFi...';try{let d=await(await fetch('/api/admin/scan',{cache:'no-store'})).json();$('#list').innerHTML=d.map((x,i)=>`<button type="button" class="wifi-choice" data-i="${i}"><b>${esc(x.ssid||'(Hidden SSID)')}</b><span class="wifi-meta">${x.rssi} dBm • ${x.secure?'Terkunci':'Terbuka'} • Channel ${x.channel}</span></button>`).join('')||'Tidak ada jaringan ditemukan';window.scannedNetworks=d;document.querySelectorAll('.wifi-choice').forEach(el=>el.addEventListener('click',()=>chooseNetwork(Number(el.dataset.i))))}catch(e){$('#list').textContent='Gagal memindai WiFi'}finally{busy(b,false)}}function chooseNetwork(i){let n=window.scannedNetworks[i];if(!n)return;selectedSecure=!!n.secure;$('#ssid').value=n.ssid;$('#chosen').textContent='Sambungkan ke '+(n.ssid||'Hidden SSID');$('#connect').classList.remove('hidden');$('#passWrap').classList.toggle('hidden',!selectedSecure);$('#pass').required=selectedSecure;$('#pass').value='';document.querySelectorAll('.wifi-choice').forEach((el,j)=>el.classList.toggle('selected',i===j));$('#connect').scrollIntoView({behavior:'smooth',block:'nearest'})}$('#connect').onsubmit=async e=>{e.preventDefault();let b=$('#connectBtn');busy(b,true);try{let data={ssid:$('#ssid').value,pass:selectedSecure?$('#pass').value:''};let d=await post('/api/admin/connect',data);msg('#result',d.message,d.ok)}catch(x){msg('#result','Gagal menghubungi perangkat')}finally{busy(b,false)}}</script></body></html>)HSP";

static const char SETTINGS_HTML[] PROGMEM = R"HSP(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Pengaturan AP</title>)HSP";
static const char SETTINGS_BODY[] PROGMEM = R"HSP(</head><body><main class="wrap"><a class="btn secondary" href="/admin">← Admin</a><section class="card"><h2>Pengaturan Access Point</h2><form id="ap"><label>Nama WiFi AP</label><input class="input" name="ssid" maxlength="32" placeholder="Nama hotspot baru" required><label>Password WiFi (kosong = open, minimal 8 karakter)</label><input class="input" name="pass" type="password" maxlength="63" placeholder="Password hotspot"><button class="btn">Simpan pengaturan WiFi</button></form><div id="apResult" class="notice" hidden></div></section><section class="card"><h2>Ubah kode admin</h2><p class="muted">Kode baru digunakan untuk login admin berikutnya. Minimal 6 dan maksimal 32 karakter. Huruf kecil semua.</p><form id="adminSettings"><label>Kode admin baru</label><input class="input" name="adminCode" type="text" minlength="6" maxlength="32" placeholder="Masukkan kode admin baru (huruf kecil)" required><button class="btn">Simpan kode admin</button></form><div id="adminResult" class="notice" hidden></div></section></main><script>$('#ap').onsubmit=async e=>{e.preventDefault();try{let d=await post('/api/admin/ap',Object.fromEntries(new FormData(e.target)));msg('#apResult',d.message,d.ok)}catch(x){msg('#apResult','Gagal menyimpan pengaturan')}};$('#adminSettings').onsubmit=async e=>{e.preventDefault();try{let d=await post('/api/admin/settings',Object.fromEntries(new FormData(e.target)));msg('#adminResult',d.message,d.ok);if(d.ok)e.target.reset()}catch(x){msg('#adminResult','Gagal menyimpan kode admin')}}</script></body></html>)HSP";

static const char WELCOME_HTML[] PROGMEM = R"HSP(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Terhubung</title>)HSP";
static const char WELCOME_BODY[] PROGMEM = R"HSP(</head><body><main class="card login center"><div class="logo">HOTSPOT</div><h1>Akses aktif</h1><p>Voucher berhasil diverifikasi. Selamat menggunakan jaringan.</p><p id="countdown" class="muted"></p><a class="btn" href="/">Kembali</a></main><script>
let pollTimer=null;
async function tick(){
  try{
    let d=await (await fetch('/api/session',{cache:'no-store'})).json();
    if(!d.active){ location.replace('/?expired=1'); return; }
    if(d.remaining!==undefined && d.remaining>0){
      let s=d.remaining, h=Math.floor(s/3600), m=Math.floor(s%3600/60), z=s%60;
      document.getElementById('countdown').textContent=`Sisa masa aktif: ${h}j ${m}m ${z}d`;
    }
    pollTimer=setTimeout(tick, 5000);
  }catch(e){ pollTimer=setTimeout(tick, 5000); }
}
tick();
document.addEventListener('visibilitychange',()=>{ if(!document.hidden && !pollTimer) tick(); });
</script></body></html>)HSP";

struct Voucher {
  String code;
  uint32_t duration;
  uint64_t createdAt;
  uint64_t activatedAt;
  uint64_t expiresAt;
  String status;
};

class VoucherManager {
public:
  bool begin();
  bool generate(uint32_t durationSeconds, uint8_t quantity, String &createdCodes);
  bool activate(const String &code, String &message);
  bool removeUsed(const String &code);
  void purgeExpired();
  void fillJson(JsonArray arr) const;
  uint64_t remaining(const Voucher &v) const;
  bool isActiveCode(const String &code, uint64_t &expiresAt) const;
  bool hasAnyUsed() const;
  const std::vector<Voucher>& all() const { return vouchers; }
  size_t count() const { return vouchers.size(); }
private:
  std::vector<Voucher> vouchers;
  bool loadFile(const char *path, std::vector<Voucher> &target);
  bool saveAtomic();
  String makeCode() const;
  uint64_t nowEpoch() const;
};

class WifiManager {
public:
  void begin(DNSServer &dns);
  void connectSaved();
  bool connectStation(const String &ssid, const String &pass);
  bool setAccessPoint(const String &ssid, const String &pass);
  String apSsid() const { return currentApSsid; }
  String apPass() const { return currentApPass; }
  String staSsid() const { return currentStaSsid; }
  bool staConnected() const { return WiFi.status() == WL_CONNECTED; }
  bool staHasInternet() const { return hasInternet; }
  bool naptEnabled() const { return natActive; }
  void onStationGotIp();
  String scanJson();
  void syncClock();
  bool enableNapt();
  bool disableNapt();
  void updateInternetStatus();
  void setDhcpDns(bool upstream);
  void ensureAutoConnect();
  uint8_t pickBestChannel();
private:
  Preferences prefs;
  String currentApSsid, currentApPass, currentStaSsid, currentStaPass;
  bool natActive = false;
  bool hasInternet = false;
  uint32_t lastInternetCheck = 0;
  uint32_t lastAutoTry = 0;
  DNSServer *dnsServer = nullptr;
  bool dhcpDnsUpstream = false;
};

class HybridDns {
public:
  void begin(IPAddress apIp, const char* upstream1, const char* upstream2) {
    captiveIp = apIp;
    up1 = ipaddr_addr(upstream1);
    up2 = ipaddr_addr(upstream2);
    downSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    upSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (downSock < 0 || upSock < 0) {
      if (downSock >= 0) close(downSock);
      if (upSock >= 0) close(upSock);
      downSock = upSock = -1;
      return;
    }
    int opt = 1;
    setsockopt(downSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(53);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(downSock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
      close(downSock); close(upSock);
      downSock = upSock = -1;
      return;
    }
    fcntl(downSock, F_SETFL, O_NONBLOCK);
    fcntl(upSock, F_SETFL, O_NONBLOCK);
  }

  void setCaptiveMode(bool on) {
    captive = on;
    forwardCount = 0;
    clientQueue.clear();
  }
  bool isCaptive() const { return captive; }

  void poll() {
    if (downSock < 0 || upSock < 0) return;

    // Proses maksimal 8 paket per panggilan
    for (int loop = 0; loop < 8; loop++) {
      uint8_t buf[512];
      struct sockaddr_in client;
      socklen_t clen = sizeof(client);
      int n = recvfrom(downSock, buf, sizeof(buf), 0, (struct sockaddr*)&client, &clen);
      if (n <= 0) break;

      if (captive) {
        if (n >= 12) {
          int respLen = buildCaptiveResponse(buf, n, respBuf);
          if (respLen > 0) {
            sendto(downSock, respBuf, respLen, 0, (struct sockaddr*)&client, clen);
          }
        }
      } else {
        // Simpan client di queue FIFO untuk balasan nanti
        if (clientQueue.size() < 16) {
          clientQueue.push_back({client, clen});
        }
        struct sockaddr_in up = {};
        up.sin_family = AF_INET;
        up.sin_port = htons(53);
        up.sin_addr.s_addr = up1;
        sendto(upSock, buf, n, 0, (struct sockaddr*)&up, sizeof(up));
        up.sin_addr.s_addr = up2;
        sendto(upSock, buf, n, 0, (struct sockaddr*)&up, sizeof(up));
        forwardCount++;
      }
    }

    if (!captive) {
      for (int loop = 0; loop < 8; loop++) {
        uint8_t ubuf[512];
        int r = recvfrom(upSock, ubuf, sizeof(ubuf), 0, NULL, NULL);
        if (r <= 0) break;
        if (!clientQueue.empty()) {
          struct sockaddr_in target = clientQueue.front().first;
          socklen_t tlen = clientQueue.front().second;
          clientQueue.erase(clientQueue.begin());
          sendto(downSock, ubuf, r, 0, (struct sockaddr*)&target, tlen);
        }
      }
    }
  }

private:
  int downSock = -1;
  int upSock = -1;
  IPAddress captiveIp;
  uint32_t up1 = 0, up2 = 0;
  bool captive = true;
  uint8_t respBuf[512];
  uint32_t forwardCount = 0;
  std::vector<std::pair<struct sockaddr_in, socklen_t>> clientQueue;

  int buildCaptiveResponse(const uint8_t* query, int qlen, uint8_t* out) {
    if (qlen < 12 + 5) return 0;
    int pos = 12;
    while (pos < qlen && query[pos] != 0) {
      if ((query[pos] & 0xC0) == 0xC0) { pos += 2; break; }
      pos += 1 + query[pos];
    }
    if (pos >= qlen) return 0;
    if (query[pos] == 0) pos++;
    if (pos + 4 > qlen) return 0;
    int qtype = (query[pos] << 8) | query[pos + 1];
    int qend = pos + 4;

    memcpy(out, query, 2);
    out[2] = 0x81; out[3] = 0x80;
    out[4] = 0x00; out[5] = 0x01;
    out[6] = 0x00; out[7] = 0x01;
    out[8] = 0x00; out[9] = 0x00;
    out[10] = 0x00; out[11] = 0x00;
    memcpy(out + 12, query + 12, qend - 12);
    int p = qend;
    out[p++] = 0xC0; out[p++] = 0x0C;
    out[p++] = 0x00; out[p++] = 0x01;
    out[p++] = 0x00; out[p++] = 0x01;
    out[p++] = 0x00; out[p++] = 0x00; out[p++] = 0x00; out[p++] = 0x3C;
    out[p++] = 0x00; out[p++] = 0x04;
    out[p++] = captiveIp[0]; out[p++] = captiveIp[1];
    out[p++] = captiveIp[2]; out[p++] = captiveIp[3];
    if (qtype == 28) {
      out[p++] = 0xC0; out[p++] = 0x0C;
      out[p++] = 0x00; out[p++] = 0x1C;
      out[p++] = 0x00; out[p++] = 0x01;
      out[p++] = 0x00; out[p++] = 0x00; out[p++] = 0x00; out[p++] = 0x3C;
      out[p++] = 0x00; out[p++] = 0x10;
      for (int i = 0; i < 10; i++) out[p++] = 0;
      out[p++] = 0xFF; out[p++] = 0xFF;
      out[p++] = captiveIp[0]; out[p++] = captiveIp[1];
      out[p++] = captiveIp[2]; out[p++] = captiveIp[3];
    }
    return p;
  }
};

static uint64_t nowEpochGlobal() {
  time_t now = time(nullptr);
  return now > 1700000000 ? static_cast<uint64_t>(now) : 0;
}

uint64_t VoucherManager::nowEpoch() const { return nowEpochGlobal(); }

bool VoucherManager::loadFile(const char *path, std::vector<Voucher> &target) {
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  DynamicJsonDocument doc(65536);
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err || !doc.is<JsonArray>()) return false;
  std::vector<Voucher> parsed;
  for (JsonObject o : doc.as<JsonArray>()) {
    Voucher v;
    v.code = String((const char*)(o["code"] | ""));
    v.duration = o["duration"] | DEFAULT_VOUCHER_SECONDS;
    v.createdAt = o["createdAt"] | 0ULL;
    v.activatedAt = o["activatedAt"] | 0ULL;
    v.expiresAt = o["expiresAt"] | 0ULL;
    v.status = String((const char*)(o["status"] | "unused"));
    if (v.code.length() && v.duration > 0 && v.duration <= MAX_VOUCHER_SECONDS) parsed.push_back(v);
  }
  target.swap(parsed);
  return true;
}

bool VoucherManager::begin() {
  if (!LittleFS.exists(VOUCHER_FILE)) {
    if (LittleFS.exists(VOUCHER_BAK_FILE)) {
      std::vector<Voucher> backup;
      if (loadFile(VOUCHER_BAK_FILE, backup)) { vouchers.swap(backup); return saveAtomic(); }
    }
    vouchers.clear();
    return saveAtomic();
  }
  if (!loadFile(VOUCHER_FILE, vouchers)) {
    if (LittleFS.exists(VOUCHER_BAK_FILE) && loadFile(VOUCHER_BAK_FILE, vouchers)) return saveAtomic();
    LittleFS.rename(VOUCHER_FILE, "/vouchers.corrupt.json");
    vouchers.clear();
    return saveAtomic();
  }
  purgeExpired();
  return true;
}

bool VoucherManager::saveAtomic() {
  DynamicJsonDocument doc(65536);
  JsonArray arr = doc.to<JsonArray>();
  for (const auto &v : vouchers) {
    JsonObject o = arr.createNestedObject();
    o["code"] = v.code;
    o["duration"] = v.duration;
    o["createdAt"] = v.createdAt;
    o["activatedAt"] = v.activatedAt;
    o["expiresAt"] = v.expiresAt;
    o["status"] = v.status;
  }
  if (doc.overflowed()) return false;
  const size_t required = measureJson(doc);
  const size_t total = LittleFS.totalBytes();
  const size_t used = LittleFS.usedBytes();
  const size_t freeBytes = total > used ? total - used : 0;
  if (freeBytes < required + 1024) return false;
  if (LittleFS.exists(VOUCHER_TMP_FILE)) LittleFS.remove(VOUCHER_TMP_FILE);
  File tmp = LittleFS.open(VOUCHER_TMP_FILE, "w");
  if (!tmp) return false;
  size_t written = serializeJson(doc, tmp);
  tmp.flush(); tmp.close();
  if (written != required) {
    LittleFS.remove(VOUCHER_TMP_FILE);
    return false;
  }
  if (LittleFS.exists(VOUCHER_BAK_FILE)) LittleFS.remove(VOUCHER_BAK_FILE);
  bool hadMain = LittleFS.exists(VOUCHER_FILE);
  if (hadMain && !LittleFS.rename(VOUCHER_FILE, VOUCHER_BAK_FILE)) {
    LittleFS.remove(VOUCHER_TMP_FILE);
    return false;
  }
  if (!LittleFS.rename(VOUCHER_TMP_FILE, VOUCHER_FILE)) {
    if (hadMain && LittleFS.exists(VOUCHER_BAK_FILE))
      LittleFS.rename(VOUCHER_BAK_FILE, VOUCHER_FILE);
    LittleFS.remove(VOUCHER_TMP_FILE);
    return false;
  }
  if (LittleFS.exists(VOUCHER_BAK_FILE)) LittleFS.remove(VOUCHER_BAK_FILE);
  return true;
}

String VoucherManager::makeCode() const {
  char out[9];
  const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  for (int i=0;i<8;i++) out[i] = alphabet[esp_random() % (sizeof(alphabet)-1)];
  out[8] = '\0';
  return String(out);
}

bool VoucherManager::generate(uint32_t durationSeconds, uint8_t quantity, String &createdCodes) {
  if (!quantity || quantity > MAX_GENERATE_QTY || !durationSeconds || durationSeconds > MAX_VOUCHER_SECONDS) return false;
  if (vouchers.size() + quantity > MAX_VOUCHERS) return false;
  createdCodes = "";
  std::vector<Voucher> backup = vouchers;
  for (uint8_t i=0;i<quantity;i++) {
    Voucher v;
    v.code = makeCode();
    bool duplicate = true;
    while (duplicate) {
      duplicate = false;
      for (const auto &old : vouchers) if (old.code == v.code) { v.code = makeCode(); duplicate = true; break; }
    }
    v.duration = durationSeconds;
    v.createdAt = nowEpoch();
    v.activatedAt = 0;
    v.expiresAt = 0;
    v.status = "unused";
    vouchers.push_back(v);
    if (createdCodes.length()) createdCodes += "\n";
    createdCodes += v.code;
  }
  if (!saveAtomic()) { vouchers.swap(backup); return false; }
  return true;
}

bool VoucherManager::activate(const String &code, String &message) {
  if (code.length() == 0) { message = "Kode voucher kosong."; return false; }
  const uint64_t now = nowEpoch();
  if (!now) { message = "Waktu belum tersinkron. Hubungkan STA ke internet lalu coba lagi."; return false; }
  for (auto &v : vouchers) {
    if (!v.code.equalsIgnoreCase(code)) continue;
    if (v.status == "expired" || (v.expiresAt && now >= v.expiresAt)) {
      message = "Voucher sudah KADALUARSA dan tidak dapat digunakan.";
      v.status = "expired";
      saveAtomic();
      return false;
    }
    if (v.status == "used") {
      message = "Voucher masih aktif. Akses berhasil dipulihkan sampai masa aktif berakhir.";
      return true;
    }
    v.status = "used";
    v.activatedAt = now;
    v.expiresAt = now + v.duration;
    if (!saveAtomic()) {
      v.status = "unused";
      v.activatedAt = 0;
      v.expiresAt = 0;
      message = "Gagal menyimpan voucher. Coba lagi.";
      return false;
    }
    message = "Voucher berhasil diaktifkan.";
    return true;
  }
  message = "Kode voucher tidak ditemukan.";
  return false;
}

bool VoucherManager::removeUsed(const String &code) {
  for (auto it=vouchers.begin(); it!=vouchers.end(); ++it) {
    if (it->code == code && (it->status == "used" || it->status == "expired")) {
      Voucher removed = *it;
      size_t index = (size_t)(it - vouchers.begin());
      vouchers.erase(it);
      if (saveAtomic()) return true;
      vouchers.insert(vouchers.begin() + index, removed);
      return false;
    }
  }
  return false;
}

void VoucherManager::purgeExpired() {
  const uint64_t now = nowEpoch();
  if (!now) return;
  bool changed = false;
  for (auto &v : vouchers) {
    if (v.status == "used" && v.expiresAt && now >= v.expiresAt) {
      v.status = "expired";
      changed = true;
    }
  }
  if (changed) saveAtomic();
}

uint64_t VoucherManager::remaining(const Voucher &v) const {
  if (v.status != "used" || !v.expiresAt) return 0;
  const uint64_t now = nowEpoch();
  if (now == 0) return v.duration;
  return now >= v.expiresAt ? 0 : v.expiresAt - now;
}

bool VoucherManager::isActiveCode(const String &code, uint64_t &expiresAt) const {
  const uint64_t now = nowEpoch();
  for (const auto &v : vouchers) {
    if (v.code.equalsIgnoreCase(code) && v.status == "used" && v.expiresAt && now < v.expiresAt) {
      expiresAt = v.expiresAt;
      return true;
    }
  }
  return false;
}

bool VoucherManager::hasAnyUsed() const {
  for (const auto &v : vouchers) {
    if (v.status == "used") return true;
  }
  return false;
}

void VoucherManager::fillJson(JsonArray arr) const {
  for (const auto &v : vouchers) {
    JsonObject o = arr.createNestedObject();
    o["code"] = v.code;
    o["duration"] = v.duration;
    o["status"] = v.status;
    o["createdAt"] = v.createdAt;
    o["activatedAt"] = v.activatedAt;
    o["expiresAt"] = v.expiresAt;
    uint64_t rem = remaining(v);
    if (rem > MAX_VOUCHER_SECONDS) rem = MAX_VOUCHER_SECONDS;
    o["remaining"] = rem;
  }
}

uint8_t WifiManager::pickBestChannel() {
  WiFi.scanDelete();
  int count = WiFi.scanNetworks(false, true, false, 300);
  int channelCount[14] = {0};
  if (count > 0) {
    for (int i = 0; i < count; i++) {
      int ch = WiFi.channel(i);
      if (ch >= 1 && ch <= 13) channelCount[ch]++;
    }
  }
  WiFi.scanDelete();
  int bestCh = 1;
  int bestScore = 999;
  for (int ch = 1; ch <= 13; ch++) {
    if (channelCount[ch] < bestScore) {
      bestScore = channelCount[ch];
      bestCh = ch;
    }
  }
  return (uint8_t)bestCh;
}

void WifiManager::begin(DNSServer &dns) {
  dnsServer = &dns;
  prefs.begin("hotspot-vcr", false);
  currentApSsid = prefs.getString("ap_ssid", AP_DEFAULT_SSID);
  currentApPass = prefs.getString("ap_pass", AP_DEFAULT_PASSWORD);
  currentStaSsid = prefs.getString("sta_ssid", AUTO_STA_SSID);
  currentStaPass = prefs.getString("sta_pass", AUTO_STA_PASS);
  if (currentStaSsid.length() == 0) {
    currentStaSsid = AUTO_STA_SSID;
    currentStaPass = AUTO_STA_PASS;
  }
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  esp_wifi_set_ps(WIFI_PS_NONE);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
  if (currentApPass.length() > 0 && currentApPass.length() < 8) currentApPass = "";
  uint8_t bestCh = pickBestChannel();
  WiFi.softAP(currentApSsid.c_str(),
              currentApPass.length() ? currentApPass.c_str() : nullptr,
              bestCh, 0, MAX_AP_CLIENTS);
  delay(150);
  setDhcpDns(false);
  WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t info) {
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) onStationGotIp();
    else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      hasInternet = false;
      if (natActive) disableNapt();
    }
  });
}

void WifiManager::setDhcpDns(bool upstream) {
  if (dhcpDnsUpstream == upstream) return;
  esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!ap) return;
  esp_netif_dhcps_stop(ap);
  esp_netif_dns_info_t dns;
  memset(&dns, 0, sizeof(dns));
  dns.ip.type = ESP_IPADDR_TYPE_V4;
  dns.ip.u_addr.ip4.addr = upstream ? ipaddr_addr(UPSTREAM_DNS_1) : (uint32_t)AP_IP;
  esp_netif_set_dns_info(ap, ESP_NETIF_DNS_MAIN, &dns);
  esp_netif_dhcps_option(ap, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER,
                         &dns, sizeof(dns));
  esp_netif_dhcps_start(ap);
  dhcpDnsUpstream = upstream;
}

void WifiManager::connectSaved() {
  if (currentStaSsid.length()) {
    WiFi.begin(currentStaSsid.c_str(), currentStaPass.c_str());
  }
}

void WifiManager::ensureAutoConnect() {
  if (WiFi.status() == WL_DISCONNECTED) {
    if (millis() - lastAutoTry >= 30000) {
      lastAutoTry = millis();
      String target = currentStaSsid.length() ? currentStaSsid : String(AUTO_STA_SSID);
      String pass = currentStaSsid.length() ? currentStaPass : String(AUTO_STA_PASS);
      WiFi.begin(target.c_str(), pass.c_str());
    }
  }
}

bool WifiManager::connectStation(const String &ssid, const String &pass) {
  if (!ssid.length()) return false;
  prefs.putString("sta_ssid", ssid);
  prefs.putString("sta_pass", pass);
  currentStaSsid = ssid;
  currentStaPass = pass;
  lastAutoTry = millis();
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.begin(currentStaSsid.c_str(), currentStaPass.c_str());
  return true;
}

bool WifiManager::setAccessPoint(const String &ssid, const String &pass) {
  if (ssid.length() < 1 || ssid.length() > 32 || (pass.length() > 0 && pass.length() < 8) || pass.length() > 63) return false;
  uint8_t bestCh = pickBestChannel();
  if (!WiFi.softAP(ssid.c_str(), pass.length() ? pass.c_str() : nullptr,
                   bestCh, 0, MAX_AP_CLIENTS)) return false;
  currentApSsid = ssid;
  currentApPass = pass;
  prefs.putString("ap_ssid", currentApSsid);
  prefs.putString("ap_pass", currentApPass);
  return true;
}

bool WifiManager::enableNapt() {
  esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!ap) return false;
  esp_err_t r = esp_netif_napt_enable(ap);
  if (r != ESP_OK) {
    natActive = false;
  } else {
    natActive = true;
  }
  return natActive;
}

bool WifiManager::disableNapt() {
  esp_netif_t *ap = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (!ap) return false;
  esp_err_t r = esp_netif_napt_disable(ap);
  if (r == ESP_OK) natActive = false;
  return r == ESP_OK;
}

void WifiManager::onStationGotIp() {
  esp_netif_t *sta = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (sta) {
    esp_netif_set_default_netif(sta);
  }
  hasInternet = true;
  syncClock();
  if (!natActive) enableNapt();
}

void WifiManager::updateInternetStatus() {
  hasInternet = (WiFi.status() == WL_CONNECTED) && (WiFi.localIP() != IPAddress(0,0,0,0));
}

void WifiManager::syncClock() {
  configTzTime(TZ_INFO, NTP_SERVER_1, NTP_SERVER_2);
}

String WifiManager::scanJson() {
  WiFi.scanDelete();
  int count = WiFi.scanNetworks(false, true, false, 300);
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.to<JsonArray>();
  if (count > 0) {
    for (int i=0; i<count && i<30; i++) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0) continue;
      JsonObject o = arr.createNestedObject();
      o["ssid"] = ssid;
      o["rssi"] = WiFi.RSSI(i);
      o["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
      o["channel"] = WiFi.channel(i);
    }
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  return out;
}

AsyncWebServer server(80);
DNSServer dnsServer;
HybridDns hybridDns;
VoucherManager vouchers;
WifiManager wifiManager;
bool adminAuthenticated = false;
bool voucherStorageReady = false;
Preferences adminPrefs;
String adminCode = ADMIN_CODE;
uint32_t adminLastActivity = 0;
uint32_t lastExpiryCheck = 0;
uint32_t lastNtpRetry = 0;

uint32_t led1Next = 0;
uint32_t led2Next = 0;
bool led1State = false;
bool led2State = false;

void setLed(int pin, bool on) {
  digitalWrite(pin, (on ^ (LED_ACTIVE_LOW != 0)) ? HIGH : LOW);
}

void updateLeds() {
  uint32_t now = millis();
  bool staOk = wifiManager.staConnected();

  if (staOk) {
    if ((int32_t)(now - led1Next) >= 0) {
      led1State = !led1State;
      setLed(LED1_PIN, led1State);
      uint32_t interval = 60 + (esp_random() % 180);
      if ((esp_random() % 4) == 0) interval += 120 + (esp_random() % 200);
      led1Next = now + interval;
    }
    if ((int32_t)(now - led2Next) >= 0) {
      led2State = !led2State;
      setLed(LED2_PIN, led2State);
      led2Next = now + 700;
    }
  } else {
    setLed(LED1_PIN, false);
    if ((int32_t)(now - led2Next) >= 0) {
      led2State = !led2State;
      setLed(LED2_PIN, led2State);
      led2Next = now + 200;
    }
  }
}

struct PortalSession {
  String mac;
  String ip;
  String voucherCode;
  uint64_t expiresAt;
  uint32_t lastSeen;
};
std::vector<PortalSession> portalSessions;

String macToString(const uint8_t *mac) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

String ipToMac(const IPAddress &ip) {
  ip4_addr_t queryIp;
  queryIp.addr = ip;
  for (int i = 0; i < 16; i++) {
    ip4_addr_t *foundIp = nullptr;
    struct eth_addr *foundMac = nullptr;
    if (etharp_get_entry(i, &foundIp, nullptr, &foundMac) && foundIp && foundMac) {
      if (foundIp->addr == queryIp.addr) {
        return macToString(foundMac->addr);
      }
    }
  }
  return ip.toString();
}

String clientMac(AsyncWebServerRequest *r) {
  IPAddress ip = r->client()->remoteIP();
  return ipToMac(ip);
}

bool portalSessionActive(AsyncWebServerRequest *r, bool touch = true) {
  const String key = clientMac(r);
  const uint32_t now = millis();

  for (auto it = portalSessions.begin(); it != portalSessions.end();) {
    uint64_t expires = 0;
    bool valid = vouchers.isActiveCode(it->voucherCode, expires);
    if (!valid || (uint32_t)(now - it->lastSeen) >= PORTAL_SESSION_MS) {
      it = portalSessions.erase(it);
    } else {
      it->expiresAt = expires;
      ++it;
    }
  }

  for (auto &session : portalSessions) {
    if (session.mac == key) {
      uint64_t expires = 0;
      if (vouchers.isActiveCode(session.voucherCode, expires)) {
        if (touch) session.lastSeen = now;
        return true;
      }
    }
  }
  return false;
}

void rememberPortalSession(AsyncWebServerRequest *r, const String &code) {
  const String key = clientMac(r);
  const String ip = r->client()->remoteIP().toString();
  const uint32_t now = millis();
  uint64_t expires = 0;
  vouchers.isActiveCode(code, expires);
  for (auto &session : portalSessions) {
    if (session.mac == key) {
      session.ip = ip;
      session.voucherCode = code;
      session.expiresAt = expires;
      session.lastSeen = now;
      return;
    }
  }
  portalSessions.push_back({key, ip, code, expires, now});
}

void purgePortalSessions() {
  const uint32_t now = millis();
  for (auto it = portalSessions.begin(); it != portalSessions.end();) {
    uint64_t expires = 0;
    bool valid = vouchers.isActiveCode(it->voucherCode, expires);
    if (!valid || (uint32_t)(now - it->lastSeen) >= PORTAL_SESSION_MS) {
      it = portalSessions.erase(it);
    } else {
      ++it;
    }
  }
}

void purgeSessionsByVoucher(const String &code) {
  for (auto it = portalSessions.begin(); it != portalSessions.end();) {
    if (it->voucherCode.equalsIgnoreCase(code)) {
      it = portalSessions.erase(it);
    } else {
      ++it;
    }
  }
}

void purgeSessionByMac(const String &mac) {
  for (auto it = portalSessions.begin(); it != portalSessions.end();) {
    if (it->mac.equalsIgnoreCase(mac)) {
      it = portalSessions.erase(it);
    } else {
      ++it;
    }
  }
}

String page(const char *head, const char *body) {
  String out;
  out.reserve(12000);
  out += FPSTR(head);
  out += FPSTR(STYLE_JS);
  out += FPSTR(body);
  return out;
}

bool adminOk(AsyncWebServerRequest *r) {
  if (adminAuthenticated) {
    return true;
  }
  r->send(401, "application/json", "{\"ok\":false,\"message\":\"Sesi admin berakhir\"}");
  return false;
}

void redirectToPortal(AsyncWebServerRequest *r) {
  String body = "<!doctype html><html><head><meta charset=\"utf-8\"><meta http-equiv=\"refresh\" content=\"0;url=http://";
  body += PORTAL_HOSTNAME;
  body += "/\"><title>Redirect</title></head><body><p>Redirecting to <a href=\"http://";
  body += PORTAL_HOSTNAME;
  body += "/\">login portal</a>...</p><script>location.replace('http://";
  body += PORTAL_HOSTNAME;
  body += "/');</script></body></html>";
  AsyncWebServerResponse *res = r->beginResponse(302, "text/html; charset=utf-8", body);
  res->addHeader("Location", String("http://") + PORTAL_HOSTNAME + "/");
  res->addHeader("Cache-Control", "no-store");
  res->addHeader("Connection", "close");
  r->send(res);
}

void json(AsyncWebServerRequest *r, const String &s) { r->send(200, "application/json", s); }

void setupRoutes() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){
    if (portalSessionActive(r)) { r->redirect("/welcome"); return; }
    r->send(200,"text/html; charset=utf-8",page(LOGIN_HTML,LOGIN_BODY));
  });

  auto connectivityCheck = [](AsyncWebServerRequest *r) {
    if (portalSessionActive(r, false)) {
      AsyncWebServerResponse *res = r->beginResponse(204, "text/plain", "");
      res->addHeader("Cache-Control", "no-store");
      res->addHeader("Connection", "close");
      r->send(res);
      return;
    }
    redirectToPortal(r);
  };

  server.on("/generate_204", HTTP_GET, connectivityCheck);
  server.on("/gen_204", HTTP_GET, connectivityCheck);
  server.on("/mobile/blank", HTTP_GET, connectivityCheck);
  server.on("/clients3.google.com/generate_204", HTTP_GET, connectivityCheck);
  server.on("/connectivitycheck.android.com/generate_204", HTTP_GET, connectivityCheck);
  server.on("/connectivitycheck.gstatic.com/generate_204", HTTP_GET, connectivityCheck);
  server.on("/hotspot-detect.html", HTTP_GET, connectivityCheck);
  server.on("/library/test/success.html", HTTP_GET, connectivityCheck);
  server.on("/connecttest.txt", HTTP_GET, connectivityCheck);
  server.on("/ncsi.txt", HTTP_GET, connectivityCheck);
  server.on("/redirect", HTTP_GET, connectivityCheck);
  server.on("/canonical.html", HTTP_GET, connectivityCheck);
  server.on("/kindle-wifi/wifistub.html", HTTP_GET, connectivityCheck);
  server.on("/kindle-wifi/wifistub", HTTP_GET, connectivityCheck);
  server.on("/wpad.dat", HTTP_GET, connectivityCheck);
  server.on("/captiveportal.html", HTTP_GET, connectivityCheck);
  server.on("/check_network_status.txt", HTTP_GET, connectivityCheck);
  server.on("/mobile/status.php", HTTP_GET, connectivityCheck);
  server.on("/probe.html", HTTP_GET, connectivityCheck);
  server.on("/network-test", HTTP_GET, connectivityCheck);
  server.on("/success.txt", HTTP_GET, [](AsyncWebServerRequest *r){
    if (portalSessionActive(r, false)) {
      AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", "success");
      res->addHeader("Connection", "close");
      r->send(res);
      return;
    }
    redirectToPortal(r);
  });

  server.on("/api/session", HTTP_GET, [](AsyncWebServerRequest *r) {
    const String key = clientMac(r);
    bool active = portalSessionActive(r);
    uint64_t remaining = 0;
    if (active) {
      for (auto &s : portalSessions) {
        if (s.mac == key) {
          uint64_t exp = 0;
          if (vouchers.isActiveCode(s.voucherCode, exp)) {
            uint64_t now = nowEpochGlobal();
            remaining = now < exp ? exp - now : 0;
          }
          break;
        }
      }
    }
    DynamicJsonDocument d(256);
    d["ok"] = true;
    d["active"] = active;
    if (active) d["remaining"] = remaining;
    String out;
    serializeJson(d, out);
    AsyncWebServerResponse *res = r->beginResponse(200, "application/json", out);
    res->addHeader("Cache-Control", "no-store");
    res->addHeader("Connection", "close");
    r->send(res);
  });

  server.on("/api/login", HTTP_POST, [](AsyncWebServerRequest *r){
    String code = r->hasParam("code", true) ? r->getParam("code", true)->value() : "";
    code.trim();

    if (code.equalsIgnoreCase(adminCode)) {
      adminAuthenticated = true;
      adminPrefs.putBool("admin_logged", true);
      adminLastActivity = millis();
      AsyncWebServerResponse *res = r->beginResponse(200, "application/json",
              "{\"ok\":true,\"admin\":true,\"message\":\"Akses admin berhasil. Membuka dashboard...\"}");
      res->addHeader("Connection", "close");
      r->send(res);
      return;
    }

    String message;
    bool ok = vouchers.activate(code, message);
    if (ok) {
      rememberPortalSession(r, code);
      if (wifiManager.staHasInternet() && !wifiManager.naptEnabled()) {
        wifiManager.enableNapt();
      }
    }
    DynamicJsonDocument d(512);
    d["ok"] = ok;
    d["admin"] = false;
    d["message"] = message;
    String out;
    serializeJson(d, out);
    AsyncWebServerResponse *res = r->beginResponse(200, "application/json", out);
    res->addHeader("Connection", "close");
    r->send(res);
  });

  server.on("/welcome", HTTP_GET, [](AsyncWebServerRequest *r){
    if (!portalSessionActive(r, false)) {
      AsyncWebServerResponse *res = r->beginResponse(302, "text/plain", "Sesi berakhir");
      res->addHeader("Location", "/");
      res->addHeader("Cache-Control", "no-store");
      res->addHeader("Connection", "close");
      r->send(res);
      return;
    }
    r->send(200,"text/html; charset=utf-8",page(WELCOME_HTML,WELCOME_BODY));
  });

  server.on("/admin/login", HTTP_POST, [](AsyncWebServerRequest *r){
    String code = r->hasParam("code",true) ? r->getParam("code",true)->value() : "";
    code.trim();
    adminAuthenticated = code.equalsIgnoreCase(adminCode);
    if (adminAuthenticated) adminPrefs.putBool("admin_logged", true);
    adminLastActivity = millis();
    r->send(adminAuthenticated?200:403,"application/json",
            adminAuthenticated?"{\"ok\":true}":"{\"ok\":false,\"message\":\"Kode admin salah\"}");
  });

  server.on("/admin", HTTP_GET, [](AsyncWebServerRequest *r){
    if(!adminAuthenticated){
      r->send(200,"text/html; charset=utf-8",
        "<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Admin Login</title></head><body style='font-family:sans-serif;background:#090b0e;color:#f3f4f6;display:flex;align-items:center;justify-content:center;min-height:100vh'><form method='post' action='/admin/login-form' style='background:#15191e;padding:24px;border-radius:16px;border:1px solid #343b43'><h2>Login Admin</h2><input name='code' type='password' placeholder='Kode admin' style='padding:12px;border-radius:8px;border:1px solid #385071;background:#101419;color:#fff;width:100%'><button style='margin-top:12px;padding:12px 18px;border:0;border-radius:8px;background:#2563eb;color:#fff;font-weight:700;cursor:pointer'>Login</button></form></body></html>");
      return;
    }
    r->send(200,"text/html; charset=utf-8",page(ADMIN_HTML,ADMIN_BODY));
  });

  server.on("/admin/login-form", HTTP_POST, [](AsyncWebServerRequest *r){
    String c = r->hasParam("code",true) ? r->getParam("code",true)->value() : "";
    c.trim();
    adminAuthenticated = c.equalsIgnoreCase(adminCode);
    if (adminAuthenticated) adminPrefs.putBool("admin_logged", true);
    adminLastActivity = millis();
    r->redirect("/admin");
  });

  server.on("/admin/logout", HTTP_GET, [](AsyncWebServerRequest *r){
    adminAuthenticated = false;
    adminPrefs.putBool("admin_logged", false);
    r->redirect("/");
  });

  server.on("/api/admin/status", HTTP_GET, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    DynamicJsonDocument d(65536);
    d["connected"] = wifiManager.staConnected();
    d["ap"] = wifiManager.apSsid();
    d["ssid"] = WiFi.SSID();
    d["ip"] = WiFi.localIP().toString();
    d["napt"] = wifiManager.naptEnabled();
    d["sessions"] = portalSessions.size();
    JsonArray arr = d.createNestedArray("vouchers");
    vouchers.fillJson(arr);
    String out;
    serializeJson(d, out);
    json(r, out);
  });

  server.on("/api/admin/generate", HTTP_POST, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    DynamicJsonDocument d(1024);
    if(!voucherStorageReady) {
      d["ok"] = false;
      d["message"] = "Penyimpanan LittleFS belum siap.";
      String out; serializeJson(d, out);
      r->send(503, "application/json", out);
      return;
    }
    if (vouchers.count() >= MAX_VOUCHERS) {
      d["ok"] = false;
      d["message"] = "Batas 300 voucher tercapai. Hapus voucher terpakai/kedaluwarsa terlebih dahulu.";
      String out; serializeJson(d, out);
      r->send(409, "application/json", out);
      return;
    }
    String codes;
    bool ok = vouchers.generate(DEFAULT_VOUCHER_SECONDS, 1, codes);
    d["ok"] = ok;
    d["message"] = ok
      ? "1 voucher berhasil dibuat. Masa aktif 12 jam sejak pertama digunakan."
      : "Gagal menyimpan ke flash internal.";
    d["codes"] = codes;
    String out; serializeJson(d, out);
    r->send(ok ? 200 : 507, "application/json", out);
  });

  server.on("/api/admin/delete", HTTP_POST, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    String c = r->hasParam("code",true) ? r->getParam("code",true)->value() : "";
    bool ok = vouchers.removeUsed(c);
    if (ok) purgeSessionsByVoucher(c);
    r->send(200,"application/json",ok?"{\"ok\":true,\"message\":\"Dihapus dan sesi terputus\"}":"{\"ok\":false,\"message\":\"Tidak dapat menghapus\"}");
  });

  server.on("/repeater", HTTP_GET, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    r->send(200,"text/html; charset=utf-8",page(REPEATER_HTML,REPEATER_BODY));
  });

  server.on("/api/admin/scan", HTTP_GET, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    String out = wifiManager.scanJson();
    AsyncWebServerResponse *res = r->beginResponse(200, "application/json", out);
    res->addHeader("Cache-Control", "no-store");
    res->addHeader("Connection", "close");
    r->send(res);
  });

  server.on("/api/admin/connect", HTTP_POST, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    String s = r->hasParam("ssid",true) ? r->getParam("ssid",true)->value() : "";
    String p = r->hasParam("pass",true) ? r->getParam("pass",true)->value() : "";
    bool ok = wifiManager.connectStation(s,p);
    r->send(200,"application/json",ok
      ?"{\"ok\":true,\"message\":\"Kredensial disimpan, ESP32 sedang menghubungkan STA.\"}"
      :"{\"ok\":false,\"message\":\"SSID tidak valid\"}");
  });

  server.on("/settings", HTTP_GET, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    r->send(200,"text/html; charset=utf-8",page(SETTINGS_HTML,SETTINGS_BODY));
  });

  server.on("/api/admin/ap", HTTP_POST, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    String s = r->hasParam("ssid",true) ? r->getParam("ssid",true)->value() : "";
    String p = r->hasParam("pass",true) ? r->getParam("pass",true)->value() : "";
    bool ok = wifiManager.setAccessPoint(s,p);
    r->send(200,"application/json",ok
      ?"{\"ok\":true,\"message\":\"Pengaturan AP disimpan. Hubungkan ulang ke SSID baru.\"}"
      :"{\"ok\":false,\"message\":\"SSID/password tidak valid\"}");
  });

  server.on("/api/admin/settings", HTTP_POST, [](AsyncWebServerRequest *r){
    if(!adminOk(r)) return;
    String c = r->hasParam("adminCode",true) ? r->getParam("adminCode",true)->value() : "";
    c.trim();
    c.toLowerCase();
    if(c.length()<6||c.length()>32){
      r->send(400,"application/json","{\"ok\":false,\"message\":\"Kode admin harus 6-32 karakter huruf kecil\"}");
      return;
    }
    adminPrefs.putString("admin_code",c);
    adminCode = c;
    r->send(200,"application/json","{\"ok\":true,\"message\":\"Kode admin berhasil diperbarui.\"}");
  });

  server.onNotFound([](AsyncWebServerRequest *r){
    String host = r->host();
    IPAddress localIp = r->client()->localIP();
    if (localIp == AP_IP) {
      if (portalSessionActive(r, false)) {
        r->send(404, "text/plain", "Not found");
        return;
      }
      redirectToPortal(r);
      return;
    }
    if (host.indexOf("generate_204") >= 0 || host.indexOf("gstatic.com") >= 0 ||
        host.indexOf("android.com") >= 0 || host.indexOf("apple.com") >= 0 ||
        host.indexOf("msftconnecttest.com") >= 0 || host.indexOf("msftncsi.com") >= 0 ||
        host.indexOf("kindle") >= 0 || host.indexOf("firefox") >= 0 ||
        host.indexOf("mozilla") >= 0 || host.indexOf("ubuntu") >= 0) {
      if (portalSessionActive(r, false)) {
        AsyncWebServerResponse *res = r->beginResponse(204, "text/plain", "");
        res->addHeader("Cache-Control", "no-store");
        res->addHeader("Connection", "close");
        r->send(res);
        return;
      }
      redirectToPortal(r);
      return;
    }
    if (portalSessionActive(r, false)) {
      r->send(404, "text/plain", "Not found");
      return;
    }
    redirectToPortal(r);
  });

  server.begin();
}

void factoryReset() {
  Preferences p;
  p.begin("hotspot-vcr",false); p.clear(); p.end();
  Preferences pa;
  pa.begin("gunz-admin",false); pa.clear(); pa.end();
  LittleFS.remove(VOUCHER_FILE);
  LittleFS.remove(VOUCHER_TMP_FILE);
  LittleFS.remove(VOUCHER_BAK_FILE);
  ESP.restart();
}

void setup() {
  adminPrefs.begin("gunz-admin", false);
  adminCode = adminPrefs.getString("admin_code", ADMIN_CODE);
  adminCode.toLowerCase();
  adminAuthenticated = adminPrefs.getBool("admin_logged", false);

  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  setLed(LED1_PIN, false);
  setLed(LED2_PIN, false);

  pinMode(BOOT_PIN,INPUT_PULLUP);
  delay(50);
  if (digitalRead(BOOT_PIN)==LOW) {
    delay(1800);
    if(digitalRead(BOOT_PIN)==LOW) factoryReset();
  }

  bool fsWasInitialized = adminPrefs.getBool("fs_init", false);
  bool fsMounted = LittleFS.begin(false);
  if (!fsMounted && !fsWasInitialized) {
    if (LittleFS.format()) fsMounted = LittleFS.begin(false);
    if (fsMounted) adminPrefs.putBool("fs_init", true);
  } else if (!fsMounted) {
  } else {
    adminPrefs.putBool("fs_init", true);
  }

  if (fsMounted) {
    voucherStorageReady = vouchers.begin();
  } else {
    voucherStorageReady = false;
  }

  wifiManager.begin(dnsServer);
  wifiManager.connectSaved();

  hybridDns.begin(AP_IP, UPSTREAM_DNS_1, UPSTREAM_DNS_2);
  hybridDns.setCaptiveMode(true);

  setupRoutes();
}

void loop() {
  hybridDns.poll();
  wifiManager.ensureAutoConnect();
  updateLeds();

  if (millis() - lastExpiryCheck >= EXPIRY_CHECK_MS) {
    lastExpiryCheck = millis();
    vouchers.purgeExpired();
    purgePortalSessions();
    wifiManager.updateInternetStatus();

    bool anyUsedVoucher = vouchers.hasAnyUsed();
    bool staOnline = wifiManager.staConnected();

    if (staOnline && !wifiManager.naptEnabled()) {
      wifiManager.enableNapt();
    }
    if (!staOnline && wifiManager.naptEnabled()) {
      wifiManager.disableNapt();
    }

    if (anyUsedVoucher && staOnline) {
      wifiManager.setDhcpDns(true);
      if (hybridDns.isCaptive()) {
        hybridDns.setCaptiveMode(false);
      }
    } else {
      wifiManager.setDhcpDns(false);
      if (!hybridDns.isCaptive()) {
        hybridDns.setCaptiveMode(true);
      }
    }
  }

  if (nowEpochGlobal() == 0 && wifiManager.staConnected()) {
    if (millis() - lastNtpRetry >= 10000) {
      lastNtpRetry = millis();
      wifiManager.syncClock();
    }
  }

  yield();
}
