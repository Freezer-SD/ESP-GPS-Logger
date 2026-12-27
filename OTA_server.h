/*
For OTA without internet access, see : 
https://github.com/italocjs/ESP32_OTA_APMODE/blob/main/Main.cpp
*/
//#include <SD_MMC.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include "fs_select.h"
#include "Definitions.h"
#include "Display_select.h"
#include "OTA_html.h"
#include "web_gz.h"  // app.css / app.js gzip-compressed, see web/gzip_web.py
#include "favicon.h"
#include <Preferences.h>
#include "esp_ota_ops.h"
//#include "ESP_functions.h"

// web_gz.h must match the text in OTA_html.h. Position-weighted sum, the same
// as checksum() in web/gzip_web.py (split in halves to keep the recursion short).
constexpr uint32_t webChecksum(const char* c, uint32_t lo, uint32_t hi) {
  return hi - lo == 1 ? uint32_t(uint8_t(c[lo])) * (lo * 2654435761u + 1u)
                      : webChecksum(c, lo, lo + (hi - lo) / 2) + webChecksum(c, lo + (hi - lo) / 2, hi);
}
#ifdef WEB_GZ
static_assert(webChecksum(app_css, 0, sizeof(app_css) - 1) == APP_CSS_SUM, "app_css changed: run  python3 web/gzip_web.py");
static_assert(webChecksum(app_js, 0, sizeof(app_js) - 1) == APP_JS_SUM, "app_js changed: run  python3 web/gzip_web.py");
#endif
bool downloading_file = false;
const char* host = "esp32";
extern char E_paper_version[16];
extern RTC_DATA_ATTR float RTC_calibration_bat;
extern RTC_DATA_ATTR int RTC_highest_read;
extern Preferences preferences;
extern char apiKey[MAX_API_KEY_LENGTH] ;
extern TaskHandle_t UploadTaskHandle;
void uploadTask(void* pvParameters);  // ESP_functions.h
WebServer server(80);

//SD Card webinterface download section
String webpage = "";  //String to save the html code
String loginIndex = "";
// Every page: the header (about 17 KB) is streamed straight from flash, so it
// never needs a copy in RAM (a 17-40 KB String fragmented the heap; the next
// allocation, e.g. in the DNS server, then failed and the logger rebooted).
// `webpage` only holds the page's own content.
void SendHTML_Header() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "-1");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");  //Empty content inhibits Content-length header so we have to close the socket ourselves.
  // "@V@" in the header is replaced by the firmware version, so a new firmware
  // makes the browser fetch app.css / app.js / icons again (cache busting).
  static char ver[16];
  if (!ver[0]) {
    int n = 0;
    for (const char* c = SW_version; *c && n < 14; c++)
      if (isalnum((unsigned char)*c) || *c == '.' || *c == '-') ver[n++] = *c;
    if (!n) ver[n++] = '0';
    ver[n] = 0;
  }
  const char* p = html_header;
  const char* q;
  while ((q = strstr(p, "@V@")) != NULL) {
    server.sendContent_P(p, q - p);
    server.sendContent(ver);
    p = q + 3;
  }
  server.sendContent_P(p);
  webpage = "";
}
void append_page_header() {
  SendHTML_Header();
}

//Saves repeating many lines of code for HTML page footers
void append_page_footer() {
  webpage += F("</main></body></html>");
}

//SendHTML_Content
void SendHTML_Content() {
  server.sendContent(webpage);
  webpage = "";
}

//SendHTML_Stop
void SendHTML_Stop() {
  server.sendContent("");
  server.client().stop();  //Stop is needed because no content length was sent
}

//ReportSDNotPresent
void ReportSDNotPresent() {
  SendHTML_Header();
  webpage += F("<h3>No SD Card present</h3>");
  webpage += F("<a href='/'>[Back]</a><br><br>");
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

//ReportFileNotPresent
void ReportFileNotPresent(String target) {
  SendHTML_Header();
  webpage += F("<h3>File does not exist</h3>");
  webpage += F("<a href='/");
  webpage += target + "'>[Back]</a><br><br>";
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

//File size conversion kb-> MB / GB
String file_size(int kbytes) {
  String fsize = "";
  //if (kbytes < 1024) fsize = String(kbytes) + " B";
  if (kbytes < 1024) fsize = String(kbytes) + " KB";
  else if (kbytes < (1024 * 1024)) fsize = String(kbytes /1024.0, 2) + " MB";
  else fsize = String(kbytes / 1024.0 / 1024.0, 2) + " GB";
  return fsize;
}
String logtime_left(int log_minutes){
  String logtime="";
  if (log_minutes<600) logtime= String(log_minutes)+ " Minutes";
  else logtime = String(log_minutes/60)+ " Hours";
  return logtime;
}
//changes JH 19/11/2022, added for formatting timestamp file
String Print_time(time_t timestamp) {
  char buff[30];
  tm *tm_local=localtime(&timestamp);
  if((tm_local->tm_isdst==1)&(sdOK))timestamp=timestamp-3600;//correction for littlefs bug if dst is active and sdOK
  strftime(buff, 30, "%Y-%m-%d  %H:%M:%S", localtime(&timestamp));//was localtime
  return buff;
}

volatile uint32_t lastHttpMs = 0;  //last request from an app or a browser, for the soft AP grace
/*Download a file from the SD, it is called in void SD_dir()
void SD_file_download(String filename) {
  if (sdOK | LITTLEFS_OK) {
    File download;
    if (sdOK) download = SD_MMC.open("/" + filename);
    if (LITTLEFS_OK) download = LITTLEFS.open("/" + filename);
    if (download) {
      downloading_file = true;
      if (sdOK|LITTLEFS_OK) filename.remove(0, 1);  //remove 1 character starting at index 0, this is /, after downloading -> _filename....
      server.sendHeader("Content-Disposition", "attachment; filename=" + filename);
      server.sendHeader("Connection", "close");
      server.streamFile(download, "application/octet-stream");
      download.close();
    } else {
      ReportFileNotPresent("download");
      downloading_file = false;
    }
  } else {
    ReportSDNotPresent();
  }
}
*/
//Aangepaste versie van Claude met sommige optimeringen
void SD_file_download(String filename) {
  if (sdOK || LITTLEFS_OK) {
    File download;
    if (sdOK) download = SD_MMC.open("/" + filename);
    if (LITTLEFS_OK) download = LITTLEFS.open("/" + filename);
    if (download) {
      downloading_file = true;
      filename.remove(0, 1);   // je bestaande logica
      server.sendHeader("Content-Disposition", "attachment; filename=\"" + filename + "\"");
      server.sendHeader("Connection", "close");

      uint32_t t0 = millis();
      size_t total = download.size();
      size_t sent = server.streamFile(download, "application/octet-stream");
      lastHttpMs = millis();  //a long download counts as being here, for the soft AP grace
      Serial.printf("Download %s: %u van %u bytes, %lu ms, clients=%d\n",
                    filename.c_str(), (unsigned)sent, (unsigned)total,
                    (unsigned long)(millis() - t0), WiFi.softAPgetStationNum());
      download.close();
      downloading_file = false;       // altijd terugzetten
    } else {
      ReportFileNotPresent("download");
      downloading_file = false;
    }
  } else {
    ReportSDNotPresent();
  }
}
//Prints the directory, it is called in void SD_dir()
// ---------------------------------------------------------------------------
// File manager: list, move to /Archive and actions on selected files.
extern SemaphoreHandle_t fileSystemMutex;

fs::FS& logFs() { return sdOK ? (fs::FS&)SD_MMC : (fs::FS&)LITTLEFS; }
String baseName(const String& p) { return p.substring(p.lastIndexOf('/') + 1); }
bool isProtectedFile(const String& p) {
  const String b = baseName(p);
  return b == "config.txt" || b == "config_backup.txt";
}
// Can the logger send to speedsurf.app (auto upload built in and an API key that was not rejected)?
bool uploadPossible() {
#ifdef AUTO_UPLOAD_SPEEDSURF
  return apiKeyValid && strlen(apiKey) > 35;  // "sk_live_leeg" = no key stored
#else
  return false;
#endif
}

// ---- Which sessions were posted where ---------------------------------
// /.posted.txt (hidden in the file list), one line per post:
//   S<TAB>name<TAB>2026-11-25 18:02     S = SpeedSurf.app, G = GPS-Speedsurfing
// name = file name without folder, '$'/'!' and '.gpy', so the mark survives
// queueing, archiving and the rename after a successful upload.
#define POSTED_FILE "/.posted.txt"
String postedKey(const String& path) {
  String k = baseName(path);
  String low = k;
  low.toLowerCase();
  if (low.endsWith(".gpy")) k.remove(k.length() - 4);
  if (k.endsWith("$") || k.endsWith("!")) k.remove(k.length() - 1);
  return k;
}
void postedAdd(char svc, const String& path) {
  const String key = postedKey(path);
  if (!key.length()) return;
  char when[20] = "";
  time_t now;
  time(&now);
  if (now > EPOCH_2022) strftime(when, sizeof(when), "%Y-%m-%d %H:%M", localtime(&now));
  File f = logFs().open(POSTED_FILE, FILE_APPEND);
  if (!f) return;
  f.printf("%c\t%s\t%s\n", svc, key.c_str(), when);
  f.close();
}
// Rewrite the list: rename a key (to = new key) or drop it (to = "", svc 0 = all services).
void postedRewrite(const String& from, const String& to, char svc) {
  if (!logFs().exists(POSTED_FILE)) return;
  File in = logFs().open(POSTED_FILE, FILE_READ);
  if (!in) return;
  String out, line;
  bool changed = false;
  while (in.available()) {
    line = in.readStringUntil('\n');
    if (line.length() < 3) continue;
    const int t2 = line.indexOf('\t', 2);
    const String key = line.substring(2, t2 < 0 ? line.length() : t2);
    if (key == from && (svc == 0 || line[0] == svc)) {
      changed = true;
      if (!to.length()) continue;
      line = line.substring(0, 2) + to + (t2 < 0 ? "" : line.substring(t2));
    }
    out += line + "\n";
  }
  in.close();
  if (!changed) return;
  File f = logFs().open(POSTED_FILE, FILE_WRITE);
  if (f) { f.print(out); f.close(); }
}
// GET /posted : the list as text, for the file page.
void postedList() {
  lastHttpMs = millis();
  server.sendHeader("Cache-Control", "no-store");
  const bool lock = fileSystemMutex && xSemaphoreTake(fileSystemMutex, pdMS_TO_TICKS(3000)) == pdTRUE;
  File f = (sdOK || LITTLEFS_OK) ? logFs().open(POSTED_FILE, FILE_READ) : File();
  if (!f) server.send(200, "text/plain", "");
  else {
    server.streamFile(f, "text/plain");
    f.close();
  }
  if (lock) xSemaphoreGive(fileSystemMutex);
}

// Files older than archive_days (config) move to /Archive (the "Archive Files" menu item).
void autoArchive() {
  File root = logFs().open("/");
  if (!root) return;
  time_t now;
  time(&now);
  if (!logFs().exists("/Archive")) logFs().mkdir("/Archive");
  File f = root.openNextFile();
  while (f) {
    const String name = String(f.name());
    const time_t t = f.getLastWrite();
    const bool old = !f.isDirectory() && t > EPOCH_2022 && t < now - config.archive_days * 24 * 3600;
    f = root.openNextFile();
    if (old && !isProtectedFile(name) && !baseName(name).startsWith(".")) {
      logFs().rename(name, "/Archive/" + baseName(name));
      Serial.println("[files] archived " + name);
    }
  }
  root.close();
}

void listFiles(const char* dir) {
  File root = logFs().open(dir);
  if (!root || !root.isDirectory()) return;
  File file = root.openNextFile();
  while (file) {
    String path = String(file.name());
    if (!path.startsWith("/")) path = String(dir) + (strcmp(dir, "/") ? "/" : "") + path;
    const String base = baseName(path);
    //Skip directories and hidden / system files (._name, .Trashes, System Volume Information...)
    if (!file.isDirectory() && !base.startsWith(".") && base != "System Volume Information") {
      if (webpage.length() > 1000) SendHTML_Content();
      webpage += "<tr><td><label class='f'><input type='checkbox' class='sel' value=" + attr(path) +
                 (isProtectedFile(path) ? " data-keep='1'" : "") + "> <span class='fn'>" + base + "</span></label></td>";
      webpage += "<td>" + String(file.size() / 1024.0 / 1024.0, 3) + "</td>";  // MB, the unit is in the column header
      const time_t t = file.getLastWrite();  //the internal flash (LittleFS) keeps no time: show "-" instead of 1970
      if (t > EPOCH_2022) {  // short: no seconds; the full time stays in data-t for sorting
        const String f = Print_time(t);  // "2026-12-26  11:58:00"
        webpage += "<td data-t='" + f + "'>" + f.substring(0, 10) + " " + f.substring(12, 17) + "</td></tr>\n";
      } else webpage += "<td>-</td></tr>\n";
    }
    file = root.openNextFile();
  }
  root.close();
}

// GET /dl?f=/name : download one file (the page fetches the selected files one by one)
void fileDownload() {
  lastHttpMs = millis();  //a long download counts as being here, for the soft AP grace
  const String path = server.arg("f");
  File f = logFs().open(path, FILE_READ);
  if (!f || f.isDirectory()) {
    server.send(404, "text/plain", "not found");
    return;
  }
  downloading_file = true;
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + baseName(path) + "\"");
  server.sendHeader("Connection", "close");
  server.streamFile(f, "application/octet-stream");
  f.close();
}

// POST /fileop  act=delete|archive|restore|rename, files=path\npath..., to=new name (rename)
void fileOp() {
  lastHttpMs = millis();
  const String act = server.arg("act");
  String list = server.arg("files");
  int done = 0, skipped = 0;
  const bool lock = fileSystemMutex && xSemaphoreTake(fileSystemMutex, pdMS_TO_TICKS(3000)) == pdTRUE;
  if ((act == "archive") && !logFs().exists("/Archive")) logFs().mkdir("/Archive");
  while (list.length()) {
    int nl = list.indexOf('\n');
    String path = nl < 0 ? list : list.substring(0, nl);
    list = nl < 0 ? "" : list.substring(nl + 1);
    path.trim();
    if (!path.length() || !logFs().exists(path) || (act != "delete" && isProtectedFile(path))) {  //config files can be deleted (the Configuration page or an upload restores them), not renamed or archived
      skipped++;
      continue;
    }
    bool ok = false;
    if (act == "delete") ok = logFs().remove(path);
    else if (act == "rename") {
      // New name in the same folder; no folders, no overwriting.
      String to = server.arg("to");
      to.trim();
      const String target = path.substring(0, path.lastIndexOf('/') + 1) + to;
      ok = to.length() && to.indexOf('/') < 0 && !to.startsWith(".") && !isProtectedFile(target) &&
           !logFs().exists(target) && logFs().rename(path, target);
      if (ok) postedRewrite(postedKey(path), postedKey(target), 0);  // the marks follow the new name
    }
    else if (act == "posted" || act == "unpost") {
      // Mark/unmark as posted: svc=S (SpeedSurf.app) or G (GPS-Speedsurfing). Only here; nothing is sent.
      const char svc = server.arg("svc").length() ? server.arg("svc")[0] : 0;
      ok = svc == 'S' || svc == 'G';
      if (ok && act == "posted") postedAdd(svc, path);
      if (ok && act == "unpost") postedRewrite(postedKey(path), "", svc);
    }
#ifdef AUTO_UPLOAD_SPEEDSURF  // V6 has no upload task: no $.gpy from the web page
    else if (act == "upload") {
      // Queue for speedsurf.app: x.gpy / x!.gpy -> x$.gpy (the upload task sends it).
      String low = path;
      low.toLowerCase();
      if (low.endsWith(GPY_WACHTRIJ)) ok = true;  // already queued
      else if (low.endsWith(".gpy")) {
        String stem = path.substring(0, path.length() - 4);
        if (stem.endsWith("!")) stem.remove(stem.length() - 1);
        ok = logFs().rename(path, stem + GPY_WACHTRIJ);
      }
    }
#endif
    else if (act == "archive") ok = logFs().rename(path, "/Archive/" + baseName(path));
    else if (act == "restore") ok = logFs().rename(path, "/" + baseName(path));
    ok ? done++ : skipped++;
    Serial.printf("[files] %s %s: %s\n", act.c_str(), path.c_str(), ok ? "ok" : "failed");
  }
  if (lock) xSemaphoreGive(fileSystemMutex);
#ifdef AUTO_UPLOAD_SPEEDSURF
  // Posted from the web while the upload task is not running (auto upload off in the config): start it now.
  if (act == "upload" && done && sdOK && UploadTaskHandle == NULL && fileSystemMutex && uploadPossible())
    xTaskCreatePinnedToCore(uploadTask, "UploadTask", 8192, NULL, 1, &UploadTaskHandle, 0);
#endif
  server.send(200, "application/json",
              "{\"done\":" + String(done) + ",\"skipped\":" + String(skipped) + "}");
}


#ifndef NO_WEB_RESULTS
// GET /files.json : the session .txt files (up to 64 KB) in / and /Archive, for the Results page.
// [{"p":"/x.txt","s":2731,"t":"2026-11-25  09:15:00"}, ...]   (no SD: the internal flash)
void filesJson() {
  lastHttpMs = millis();
  if (!sdOK && !LITTLEFS_OK) {
    server.send(200, "application/json", "[]");
    return;
  }
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "");
  const bool lock = fileSystemMutex && xSemaphoreTake(fileSystemMutex, pdMS_TO_TICKS(3000)) == pdTRUE;
  String out = "[";
  bool first = true;
  const char* dirs[] = {"/", "/Archive"};
  for (const char* dir : dirs) {
    File root = logFs().open(dir);
    if (!root || !root.isDirectory()) continue;
    File f = root.openNextFile();
    while (f) {
      String path = String(f.name());
      if (!path.startsWith("/")) path = String(dir) + (strcmp(dir, "/") ? "/" : "") + path;
      String low = baseName(path);
      low.toLowerCase();
      if (!f.isDirectory() && low.endsWith(".txt") && !low.startsWith(".") && !isProtectedFile(path) &&
          f.size() <= 64 * 1024) {  //a session .txt is a few KB; skips e.g. the 1 MB test.txt
        const time_t t = f.getLastWrite();
        out += String(first ? "" : ",") + "{\"p\":\"" + path + "\",\"s\":" + String((unsigned)f.size()) +
               ",\"t\":\"" + (t > EPOCH_2022 ? Print_time(t) : String("")) + "\"}";
        first = false;
        if (out.length() > 1000) { server.sendContent(out); out = ""; }
      }
      f = root.openNextFile();
    }
    root.close();
  }
  if (lock) xSemaphoreGive(fileSystemMutex);
  server.sendContent(out + "]");
  server.sendContent("");
}

// GET /results : ranking of all sessions; the page script (app.js) reads the .txt files.
void resultsPage() {
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  SendHTML_Header();
  webpage += F("<div class='fhead'><h3>Results</h3></div><div id='res'><p class='sub'>Reading sessions...</p></div>");
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}
#endif

//Delete a file from the SD, it is called in void SD_dir()
void SD_file_delete(String filename) {
  if (sdOK | LITTLEFS_OK) {
    //SendHTML_Header();
    File dataFile;
    if (sdOK) dataFile = SD_MMC.open("/" + filename, FILE_READ);               //Now read data from SD Card
    if (LITTLEFS_OK) dataFile = LITTLEFS.open("/" + filename, FILE_READ);  //Now read data from SD Card
    if (dataFile) {
      if (sdOK) {
        if (SD_MMC.remove("/" + filename)) {
          Serial.println(F("SD File deleted successfully"));
        }  //toegevoegd
      }
      if (LITTLEFS_OK) {
        dataFile.close();
        if (LITTLEFS.remove("/" + filename)) {
          Serial.println(F("LITTLEFS File deleted successfully"));
        }
      }

    }  //toegevoegd
  }    //toegevoegd
       /*
        webpage += F("<div style='overflow-x:auto;'><table id='esplogger'>");
        webpage += "<tr><th>File '"+filename+"' has been erased</th></tr></table></div>"; 
        webpage += F("<a href='/'>[Back]</a><br><br>");
      }
      else
      { 
        webpage += F("<div style='overflow-x:auto;'><table id='esplogger'>");
        webpage += F("<tr><th>File was not deleted - error</th></tr></table></div>");
        webpage += F("<a href='/'>[Back]</a><br><br>");
      }
    } else ReportFileNotPresent("delete");
    append_page_footer(); 
    SendHTML_Content();
    SendHTML_Stop();
  } else ReportSDNotPresent();
*/
}

/*********  FUNCTIONS  **********/
void SD_dir(int archive);
void SD_directory(void) {
  SD_dir(0);
}
void SD_archive_list(void) {
  SD_dir(1);
}
void SD_archive_file(void) {
  SD_dir(2);
}
void GPSTC_info(char* GPSTC_post );
void GPSTC_page(String& o);
void GPSTC_Upload(void){
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  SendHTML_Header();
  GPSTC_page(webpage);
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}
//POST /sleep : turn the logger off from an app, after the files are fetched (GET /sleep answers 405: the app's capability check).
//Only a flag here, taskOne turns the logger off WEB_SLEEP_DELAY ms later through the normal off path
//(same as a long push), so this answer still reaches the client first. A GET never turns it off.
volatile bool web_sleep_request = false;
uint32_t web_sleep_millis = 0;
void Web_sleep(void) {
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", "Going to sleep");
  server.client().stop();
  web_sleep_millis = millis();
  web_sleep_request = true;
  Serial.println("Sleep requested from web");
}
//Initial page of the server web, list directory and give you the chance of deleting and uploading
void SD_dir(int archive) {
  lastHttpMs = millis();
  if (sdOK | LITTLEFS_OK) {
    //Action acording to post, dowload or delete, by MC 2022
    if (server.args() > 0)  //Arguments were received, ignored if there are not arguments
    {
      Serial.println(server.arg(0));

      String Order = server.arg(0);
      Serial.println(Order);

      if (Order.indexOf("download_") >= 0) {
        Order.remove(0, 9);
        SD_file_download(Order);
        Serial.println(Order);
      }

      if ((server.arg(0)).indexOf("delete_") >= 0) {
        Order.remove(0, 7);
        SD_file_delete(Order);
        Serial.println(Order);
      }
    }
    File root;
    if (sdOK) root = SD_MMC.open("/");
    if (LITTLEFS_OK) root = LITTLEFS.open("/");
    /*
    uint64_t free_kbytes=0;
    if(LITTLEFS_OK) free_kbytes = (LITTLEFS.totalBytes() - LITTLEFS.usedBytes())/1024;
    if(sdOK) {
        uint64_t totalBytes=SD_MMC.totalBytes();
        uint64_t usedBytes=SD_MMC.usedBytes();
        free_kbytes=(totalBytes-usedBytes)/1024;
        }   
    int data_rate = (config.logGPY*24+config.logUBX*100+config.logSBP*32)*config.sample_rate+config.logGPX*230;
    int logtime_left_sec = free_kbytes/data_rate*1024;
    int logtime_left_min = logtime_left_sec/60; 
    */  
    float bat_perc = 100 * (1 - (VOLTAGE_100 - RTC_voltage_bat) / (VOLTAGE_100 - VOLTAGE_0));
    if (bat_perc>100)bat_perc=100;
     if (bat_perc<0)bat_perc=0;
    String font_color_start = "<FONT COLOR=\"RED\">";
    String font_color_end ="</FONT>"; 
    String voltage_percent;
    String free_space = "Free storage space = " + file_size(Free_space()) + ". Logspace left: "+logtime_left(Logtime_left(Free_space()));
    if(Logtime_left(Free_space())<200)free_space= "<h3>"+ font_color_start+free_space+font_color_end + "</h3>";
    String voltage_lipo = "&emsp;Bat voltage = " + String(RTC_voltage_bat, 2) + " Volt";
    String firmware = "Firmware "+ String(SW_version);
    String gps_warning = "<h3>"+ font_color_start+"Sample-rate too high for the actual gnss setting, possible lost points in the log file !!"+font_color_end + "</h3>";
    String CPU_freq =  "<h3>"+ font_color_start+"For 5 or 10 Hz sample_rate, CPU freq of 80 MHz is sufficient. For 20 Hz, CPU freq of 240 MHz gives the maximal performance."+font_color_end + "</h3>";
    String Data_rate_high = "<h3>"+ font_color_start+"Max 2 file types set to ON, otherwise data rate too high and lost points possible !!"+font_color_end + "</h3>";
    String Shutdown_low = "<h3>"+ font_color_start+"Shutdown voltage in config lower then 3.1V, power down when lipo goes low !!"+font_color_end + "</h3>";
    /*
    .gpy = ca 24 byte/datapoint
    .ubx = 100 byte/datapoint
    .gpx = 230 byte/sekonde
    .sbp = 32 bytes/datapoint
  Datarate/sek = (sum)*data_rate+ .gpx
  Free_space/datarate/60 = minutes Logspace left
*/
    
    
    bool GPS_warning=false;
    bool CPU_freq_warning = false;
    bool Shutdown_warning = false;
    bool Data_rate_overload = false;
    if(bat_perc<VOLTAGE_LOW) voltage_percent = "&emsp;"+font_color_start+"Bat = " + String(bat_perc,0)+" % &emsp;"+font_color_end;
    else voltage_percent = "&emsp;Bat % = " + String(bat_perc,0)+" % &emsp;";
    if ((config.ublox_type == M10_9600BD) | (config.ublox_type == M10_38400BD) | (config.ublox_type == M10_115200BD)|(config.ublox_type == AUTO_DETECT)) {  //limit sample rate for 3/4 GNSS M10, prevent lost points
      if (((config.gnss == 3) & (config.sample_rate> 10)) | ((config.gnss== 4) & (config.sample_rate > 8)) | ((config.gnss== 5) & (config.sample_rate > 4))) {GPS_warning=true;}
       }
    if(config.M10_high_nav) {GPS_warning=false;} 
    if((config.sample_rate==20)&!(config.cpu_freq<160))CPU_freq_warning=true;
    if(config.shutdown_voltage<3.1) Shutdown_warning=true;
    if (root) {
      root.rewindDirectory();
      SendHTML_Header();
      // Storage, battery and firmware are in the page header now; only the
      // warnings stay here.
      if (Logtime_left(Free_space()) < 200) webpage += free_space;
      if(GPS_warning) webpage += gps_warning;
      if(CPU_freq_warning) webpage += CPU_freq;
      if(Data_rate_overload)webpage += Data_rate_high;
      if(Shutdown_warning)webpage += Shutdown_low;
      const bool inArchive = (archive == 1);
      webpage += inArchive ? F("<div class='fhead'><h3>Archive</h3><a class='nerd on' href='/' title='Back to the files'>")
                           : F("<div class='fhead'><h3>Files</h3><a class='nerd' href='/archive_list' title='Show the archive'>");
      webpage += F("<svg viewBox='0 0 24 24'><path d='M3 3h18v5H3zm1 6h16v12H4zm5 3v2h6v-2z'/></svg></a>"
                   "<span id='selcount'></span><label class='selall'><input type='checkbox' id='selall'> all</label></div>");
      webpage += F("<table id='esplogger' class='filelist'>");
      webpage += F("<tr><th>Name</th><th>Size (MB)</th><th>Timestamp</th></tr>");
      if (archive == 2 && config.archive_days > 0) autoArchive();  //"Archive Files": move the old files first
      listFiles(inArchive ? "/Archive" : "/");
      webpage += F("\n</table>");
      if (!inArchive && config.archive_days > 0)  //was the "Archive Files" menu item
        webpage += "<p class='sub'><a class='button' href='/archive_file' onclick=\"return confirm('Move all files older than " +
                   String(config.archive_days) + " days to the archive?')\">Archive old files (&gt;" + String(config.archive_days) +
                   " days)</a></p>";
      // Action bar for the selected files (shown by the page script).
      webpage += F("<div id='actbar'><button type='button' data-act='download'>Download</button>");
      webpage += inArchive ? F("<button type='button' data-act='restore'>Restore</button>")
                           : F("<button type='button' data-act='archive'>Archive</button>");
      webpage += F("<button type='button' data-act='delete' class='button_del'>Delete</button>"
                   "<button type='button' data-act='rename'>Rename</button>");
#ifdef AUTO_UPLOAD_SPEEDSURF
      if (!inArchive) webpage += F("<button type='button' data-act='post'>Post</button>");
#endif
      if (!inArchive) webpage += F("<button type='button' data-act='tag'>Tag</button>");
      webpage += F("<button type='button' data-act='add'>Add file</button></div>");
      SendHTML_Content();
      root.close();
    } else {
      SendHTML_Header();
      webpage += F("<h3>No Files Found</h3>");
    }
    append_page_footer();
    SendHTML_Content();
    SendHTML_Stop();  //Stop is needed because no content length was sent
  } else ReportSDNotPresent();
}

//ReportCouldNotCreateFile
void ReportCouldNotCreateFile(String target) {
  SendHTML_Header();
  webpage += F("<div style='overflow-x:auto;'><table id='esplogger'>");
  webpage += F("<tr><th>Could Not Create Uploaded File (write-protected?)</th></tr></table></div>");
  webpage += F("<a href='/");
  webpage += target + "'>[Back]</a><br><br>";
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}
//Upload files to the SD
void File_Upload() {
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  append_page_header();
  // Several files at once: the page sends them one by one (one POST per file),
  // with progress; the logger needs no extra memory for that.
  webpage += F("<form class='card fw' id='upf' action='/fupload' method='post' enctype='multipart/form-data'>"
               "<h3>Add files to the logger</h3>"
               "<input type='file' name='fupload' id='fupload' multiple style='display:none' "
               "onchange=\"document.getElementById('file-input').textContent=this.files.length?(this.files.length>1?this.files.length+' files':this.files[0].name):'Choose files...'\">"
               "<label id='file-input' for='fupload'>Choose files...</label>"
               "<button class='button' type='submit'>Upload</button><div id='upl' style='text-align:left;margin-top:10px'></div></form>"
               "<script>document.getElementById('upf').onsubmit=function(e){e.preventDefault();var f=document.getElementById('fupload').files,l=document.getElementById('upl'),i=0,ok=0,ow=0;"
               "if(!f.length)return alert('Choose one or more files first');l.innerHTML='';busy=true;"
               "(function next(){if(i>=f.length){busy=false;prog(ok+' of '+f.length+' files uploaded'+(ow?', '+ow+' overwritten':''),100,100);l.insertAdjacentHTML('beforeend','<p>'+ok+' of '+f.length+' uploaded'+(ow?', '+ow+' replaced an existing file':'')+'</p>');setTimeout(function(){prog(null)},2500);"
               "l.insertAdjacentHTML('beforeend','<p style=\"margin-top:8px\"><a class=\"button\" href=\"/\">Files</a></p>');return}"
               "var x=f[i],k=i++,r=document.createElement('div'),d=new FormData(),q=new XMLHttpRequest(),lab=(f.length>1?(k+1)+'/'+f.length+' ':'')+x.name;"
               "r.textContent=x.name;l.appendChild(r);d.append('fupload',x,x.name);prog(lab+' ...',0,k/f.length*100);"
               "q.upload.onprogress=function(v){if(v.lengthComputable){var p=v.loaded/v.total;prog(lab+' '+Math.round(p*100)+'%',p*100,(k+p)/f.length*100);if(p>=1)prog(lab+' writing to card ...',-1,(k+1)/f.length*100)}};"
               "q.onload=function(){var g=q.status==200&&q.responseText.indexOf('File uploaded')>=0,w=g&&q.responseText.indexOf('was overwritten')>=0;if(g)ok++;if(w)ow++;r.textContent=x.name+(g?' \\u2713 '+Math.round(x.size/1024)+' KB'+(w?' (overwritten)':''):' \\u2717 failed');next()};"
               "q.onerror=function(){r.textContent=x.name+' \\u2717 no connection';next()};q.open('POST','/fupload');q.send(d)})()}</script>");
  SendHTML_Content();
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

//Handles the file upload a file to the SD
File UploadFile;
bool uploadOk = false;
bool uploadOverwritten = false;  //the file existed and was replaced
String uploadName;
size_t uploadSize = 0;
//Upload a new file to the Filing system
void handleFileUpload() {
  HTTPUpload& uploadfile = server.upload();
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  if (uploadfile.status == UPLOAD_FILE_START) {
    uploadOk = false;
    String filename = uploadfile.filename;
    if (!filename.startsWith("/")) filename = "/" + filename;
    Serial.print("Upload File Name: ");
    Serial.println(filename);
    uploadOverwritten = false;
    if (sdOK) {
      uploadOverwritten = SD_MMC.exists(filename);
      SD_MMC.remove(filename);                         //Remove a previous version, otherwise data is appended the file again
      UploadFile = SD_MMC.open(filename, FILE_WRITE);  //Open the file for writing in SD (create it, if doesn't exist)
    }
    if (LITTLEFS_OK) {
      uploadOverwritten = LITTLEFS.exists(filename);
      LITTLEFS.remove(filename);                         //Remove a previous version, otherwise data is appended the file again
      UploadFile = LITTLEFS.open(filename, FILE_WRITE);  //Open the file for writing in SD (create it, if doesn't exist)
    }
    filename = String();
  } else if (uploadfile.status == UPLOAD_FILE_WRITE) {
    if (UploadFile) UploadFile.write(uploadfile.buf, uploadfile.currentSize);  // Write the received bytes to the file
  } else if (uploadfile.status == UPLOAD_FILE_END) {
    uploadOk = (bool)UploadFile;
    uploadName = uploadfile.filename;
    uploadSize = uploadfile.totalSize;
    if (UploadFile) {
      UploadFile.close();  //Close the file again
      Serial.print("Upload Size: ");
      Serial.println(uploadfile.totalSize);
    }
  }
}

// Answer to the upload POST (sent once, after the whole file is received).
void fileUploadDone() {
  lastHttpMs = millis();
  if (!uploadOk) {
    ReportCouldNotCreateFile("upload");
    return;
  }
  SendHTML_Header();
  webpage += F("<div class='card fw'><h3>File uploaded</h3><div class='kv' style='text-align:left'>");
  webpage += "<span>Name</span><span>" + uploadName + "</span>";
  webpage += "<span>Size</span><span>" + (uploadSize < 1024 ? String(uploadSize) + " bytes" : file_size(uploadSize / 1024)) + "</span>";
  if (uploadOverwritten) webpage += F("<span>Note</span><span>An existing file with this name was overwritten</span>");
  webpage += F("</div>");
  webpage += F("<p style='margin-top:12px'><a class='button' href='/upload'>Upload another</a> <a class='button' href='/'>Files</a></p></div>");
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

//Config Part - allow to change the config on txt by webinterface
void Config_TXT() {
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  append_page_header();
  server.sendContent_P(html_config_header);
  html_config(webpage);
  SendHTML_Content();
  server.sendContent_P(html_config_footer);
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

//Result page of the config upload, also used for all error cases (the browser always gets an answer)
void sendConfigResult(const String& message) {
  SendHTML_Header();
  webpage += F("<div style='overflow-x:auto;'><table id='esplogger'>");
  webpage += "<tr><th>" + message + "</th></tr></table></div>";
  webpage += F("<a href='/config'>[Back]</a><br><br>");
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}

#ifndef NO_WEB_SCREENS
// ---------------------------------------------------------------------------
// Screens tab: stat and speed screens (Screen_def.h). Reads the current
// settings, the page script builds the editor, the save changes only these
// keys in config.txt and applies them at once (no reboot).
void screensPage() {
  SendHTML_Header();
  webpage += F("<div id='scr'><p class='sub'>Reading the settings...</p></div>");
  append_page_footer();
  SendHTML_Content();
  SendHTML_Stop();
}
static String jsonText(const char* t) {
  String o = "\"";
  for (const char* c = t; *c; c++) {
    if (*c == '"' || *c == '\\') o += '\\';
    if ((uint8_t)*c >= 32) o += *c;
  }
  return o + "\"";
}
void screensJson() {
  String o = "{\"stat\":" + jsonText(config.stat_screen) + ",\"speed\":" + jsonText(config.speed_screen) +
             ",\"gpio\":" + jsonText(config.gpio12_screen) + ",\"gpioOn\":";
#ifdef GPIO12_ACTIF
  o += "true";
#else
  o += "false";
#endif
  o += ",\"font\":" + String(config.speed_large_font) + ",\"bar\":" + String(config.bar_length) +
       ",\"stime\":" + String(config.speed_screen_time) + ",\"pint\":" + String(config.param_interval) +
       ",\"time\":" + String(config.Stat_screens_time) + ",\"sspeed\":" + String(config.stat_speed) +
       ",\"max\":[" + String(sizeof(config.stat_screen) - 1) + "," + String(sizeof(config.speed_screen) - 1) +
       "],\"graphs\":" + String(MAX_DISTANCE_GRAPHS) + ",\"pw\":" + String(displayIs266() ? 296 : 250) +
       ",\"ph\":" + String(displayIs266() ? 152 : 122) + "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", o);
}
// A screen definition from the form: only the characters the syntax uses.
static bool screenArg(const char* name, char* dest, size_t size) {
  String v = server.arg(name);
  v.trim();
  if (v.length() == 0 || v.length() >= size) return false;
  for (unsigned i = 0; i < v.length(); i++) {
    const char c = v[i];
    if (!isalnum((unsigned char)c) && c != '(' && c != ')' && c != ',' && c != ' ' && c != '.') return false;
  }
  strlcpy(dest, v.c_str(), size);
  return true;
}
static long clampArg(const char* name, long lo, long hi, long fallback) {
  if (!server.hasArg(name) || server.arg(name).length() == 0) return fallback;
  const long v = server.arg(name).toInt();
  return v < lo ? lo : v > hi ? hi : v;
}
// GET /preview?k=stat|speed&s=9(500m)d&p=1&f=0&ph=1 : one screen as BMP, drawn
// by the logger with its live data (same code as the e-paper). ph: which of two
// alternating parameters of a large speed screen.
uint8_t* previewBmp(const ScreenDef& d, bool stat, int font, int phase, size_t& len);  // E_paper.cpp
void screenPreview() {
  const bool stat = server.arg("k") != "speed";
  ScreenDef defs[2];
  const int font = server.hasArg("f") ? server.arg("f").toInt() : config.speed_large_font;
  const uint8_t n = parseScreens(server.arg("s").c_str(), defs, 2, stat, stat ? '1' : '2', font);
  const int page = server.arg("p").toInt();
  size_t len = 0;
  uint8_t* bmp = previewBmp(defs[page > 0 && n > 1 ? 1 : 0], stat, server.hasArg("f") ? font : -1,
                            server.hasArg("ph") ? server.arg("ph").toInt() : -1, len);
  if (!bmp) {
    server.send(503, "text/plain", "busy");
    return;
  }
  server.sendHeader("Cache-Control", "private, max-age=120");  // the page adds a version per load
  server.send_P(200, "image/bmp", (const char*)bmp, len);
  free(bmp);
}

void screensSave() {
  auto answer = [](int code, const String& msg) {
    server.send(code, "application/json", String("{\"ok\":") + (code == 200 ? "true" : "false") + ",\"msg\":" + jsonText(msg.c_str()) + "}");
  };
  if (!(sdOK | LITTLEFS_OK)) return answer(500, F("No SD card"));
  char stat[sizeof(config.stat_screen)], speed[sizeof(config.speed_screen)], gpio[sizeof(config.gpio12_screen)];
  strlcpy(gpio, config.gpio12_screen, sizeof(gpio));
  if (!screenArg("stat", stat, sizeof(stat))) return answer(400, F("stat_screen is empty or invalid"));
  if (!screenArg("speed", speed, sizeof(speed))) return answer(400, F("speed_screen is empty or invalid"));
  if (server.hasArg("gpio") && !screenArg("gpio", gpio, sizeof(gpio))) return answer(400, F("gpio12_screen is invalid"));
  const int font = clampArg("font", 0, 4, config.speed_large_font);
  const int stime = clampArg("stime", 0, 600, config.speed_screen_time);
  const int pint = clampArg("pint", 0, 60, config.param_interval);
  const int bar = clampArg("bar", 100, 10000, config.bar_length);
  const int time = clampArg("time", 0, 10, config.Stat_screens_time);
  const int sspeed = clampArg("sspeed", 0, 10, config.stat_speed);
  fs::FS& fs = sdOK ? (fs::FS&)SD_MMC : (fs::FS&)LITTLEFS;
  {  // read config.txt, change the screen keys, write it back (other keys untouched)
    DynamicJsonDocument doc(4096);
    File in = fs.open("/config.txt");
    if (!in) return answer(500, F("No config.txt: save the Configuration page once first"));
    const DeserializationError err = deserializeJson(doc, in);
    in.close();
    if (err) return answer(500, String(F("config.txt could not be read: ")) + err.c_str());
    doc["stat_screen"] = (const char*)stat;
    doc["speed_screen"] = (const char*)speed;
    doc["gpio12_screen"] = (const char*)gpio;
    doc["speed_large_font"] = font;
    doc["speed_screen_time"] = stime;
    doc["param_interval"] = pint;
    doc["bar_length"] = bar;
    doc["Stat_screens_time"] = time;
    doc["stat_speed"] = sspeed;
    File out = fs.open("/config.tmp", FILE_WRITE);
    if (!out) return answer(500, F("Could not write (SD full?), config.txt was NOT changed"));
    const size_t written = serializeJsonPretty(doc, out);
    out.close();
    if (written == 0) {
      fs.remove("/config.tmp");
      return answer(500, F("Could not write, config.txt was NOT changed"));
    }
    fs.remove("/config_backup.txt");
    fs.rename("/config.txt", "/config_backup.txt");
    if (!fs.rename("/config.tmp", "/config.txt"))
      return answer(500, F("Could not save config.txt, the previous one is config_backup.txt"));
  }
  // Apply at once.
  strlcpy(config.stat_screen, stat, sizeof(config.stat_screen));
  strlcpy(config.speed_screen, speed, sizeof(config.speed_screen));
  strlcpy(config.gpio12_screen, gpio, sizeof(config.gpio12_screen));
  config.speed_large_font = font;
  config.speed_screen_time = stime;
  config.param_interval = pint;
  config.bar_length = bar;
  config.Stat_screens_time = time;
  config.stat_speed = sspeed;
  config.screen_count = parseScreens(config.stat_screen, statDefs, MAX_STAT_DEFS, true, '1') - 1;
  config.speed_count = parseScreens(config.speed_screen, speedDefs, MAX_SPEED_DEFS, false, '1', config.speed_large_font) - 1;
  config.gpio12_count = parseScreens(config.gpio12_screen, gpio12Defs, MAX_STAT_DEFS, true, '4') - 1;
  enableGraphHistory();
  activeSpeed = speedDefs[0];
  config.field_actual = activeSpeed.code;
  answer(200, F("Saved in config.txt and active now"));
}
#endif  // NO_WEB_SCREENS

//Returns a form field as raw JSON number text (for serialized()), or the fallback if the field
//is empty or not a plain decimal number. serialized() writes the text 1:1 into the json, so an
//empty field would give "cal_bat": , = invalid json -> config_fail @ boot -> wlan settings lost !
//A comma as decimal separator ("3,6") is accepted and converted to a point.
String jsonNumber(const String& name, const char* fallback) {
  String v = server.arg(name);
  v.trim();
  v.replace(',', '.');
  if (v.length() == 0 || v.length() > 12) return fallback;
  bool digit = false, point = false;
  int decimals = 0;
  for (unsigned int i = 0; i < v.length(); i++) {
    char c = v[i];
    if (c >= '0' && c <= '9') {
      digit = true;
      if (point) decimals++;
    } else if (c == '.' && !point) point = true;
    else if (c == '-' && i == 0) continue;
    else return fallback;
  }
  if (!digit) return fallback;
  if (decimals > 6) decimals = 6;
  //Re-format, so "1." / ".5" / "01" (not valid json) become "1" / "0.5" / "1",
  //but the number of decimals stays as typed : "1.9438" stays "1.9438", "3.60" stays "3.60".
  return String(v.toDouble(), (unsigned int)decimals);
}

void handleConfigUpload() {
  lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
  if (!(sdOK | LITTLEFS_OK)) {
    ReportSDNotPresent();
    return;
  }
  //Only accept a complete form. A request without the form fields (old browser tab, history,
  //typing the url) would otherwise write a config.txt with only empty / zero values.
  if (!server.hasArg("ssid") || !server.hasArg("sample_rate") || !server.hasArg("UBXfile")) {
    sendConfigResult(F("Incomplete form, config.txt was NOT changed"));
    return;
  }
  {  //own scope : the 2 KB json document is freed before the answer page is built
    StaticJsonDocument<2048> doc;
    // Set the values in the document
    //Serial.println("calspeed:"+server.arg("cal_speed"));
    //gnss 4 = GPS + GALILEO + BEIDOU_B1C
    //gnss x = GPS + GLONASS + BEIDOU   (impossible for the M10 ???)
    //gnss 3 = GPS + GLONASS + GALILEO
    //gnss 2 = GPS + GLONASS (default M8 ROM 2)
    //gnss 1 = GPS + GALILEO (not working for M8)
    //gnss 0 = GPS + BEIDOU
    String cal_bat = jsonNumber("cal_bat", "1.75");
    doc["cal_bat"] = serialized(cal_bat);
    config.cal_bat = cal_bat.toFloat();
    doc["cal_speed"] = serialized(jsonNumber("cal_speed", "3.6"));
    doc["sample_rate"] = server.arg("sample_rate").toInt();
    doc["gnss"] = server.arg("gnss").toInt();
    doc["max_Svs"] = server.arg("max_Svs").toInt();
    doc["M10_full_power"] = server.arg("M10_full_power").toInt();
    doc["M10_min_elevation"] = server.arg("M10_min_elevation").toInt();
    doc["speed_screen"] = server.arg("speed_screen");
    doc["speed_large_font"] = server.arg("speed_large_font").toInt();
    doc["speed_screen_time"] = server.arg("speed_screen_time").toInt();
    doc["param_interval"] = server.arg("param_interval").toInt();
    doc["bar_length"] = server.arg("bar_length").toInt();
    doc["stat_screen"] = server.arg("stat_screen");
    doc["Stat_screens_time"] = server.arg("Stat_screens_time").toInt();
    doc["stat_speed"] = server.arg("stat_speed").toInt();
    doc["start_logging_speed"] = server.arg("start_logging_speed").toInt();
    doc["archive_days"] = server.arg("archive_days").toInt();
    doc["gpio12_screen"] = server.arg("gpio12_screen");
    doc["Board_Logo"] = server.arg("Board_Logo").toInt();
    doc["Sail_Logo"] = server.arg("Sail_Logo").toInt();
    doc["sleep_off_screen"] = server.arg("sleep_off_screen").toInt();
#ifndef FIXED_DISPLAY_TYPE
    if (server.hasArg("display")) {
      doc["display"] = server.arg("display").toInt();
      config.display = doc["display"];
      displaySetType(config.display);  //takes effect at the next screen update
    }
#endif
    if (server.hasArg("footer_battery")) {
      doc["footer_battery"] = server.arg("footer_battery").toInt();
      doc["footer_storage"] = server.arg("footer_storage").toInt();
      config.footer_battery = doc["footer_battery"];  //takes effect at the next screen update
      config.footer_storage = doc["footer_storage"];
    }
    doc["screen_orientation"] = server.arg("screen_orientation").toInt();
    doc["logTXT"] = server.arg("logTXT").toInt();
    doc["logSBP"] = server.arg("logSBP").toInt();
    doc["logUBX"] = server.arg("logUBX").toInt();
    doc["logUBX_nav_set"] = server.arg("logUBX_nav_set").toInt();
    doc["logGPY"] = server.arg("logGPY").toInt();
    #ifdef AUTO_UPLOAD_SPEEDSURF
    doc["auto_upload_speedsurf"] = server.arg("auto_upload").toInt();
    #endif
    doc["logGPX"] = server.arg("logGPX").toInt();
    doc["file_date_time"] = server.arg("file_date_time").toInt();
    doc["dynamic_model"] = server.arg("dynamic_model").toInt();
    doc["GPIO12_screens"] = server.arg("GPIO12_screens").toInt();
    doc["ublox_type"] = server.arg("GPS_Type").toInt();//select is named GPS_Type, is overwritten @ boot by EEPROM value !!!
    doc["cpu_freq"] = server.arg("CPU_freq").toInt();
    doc["timezone"] = serialized(jsonNumber("timezone", "1.0"));
    doc["timezone_DST"] = server.arg("timezone_DST").toInt();
    doc["UBXfile"] = server.arg("UBXfile");
    doc["Sleep_info"] = server.arg("Sleep_info");
    doc["ssid"] = server.arg("ssid");
    doc["password"] = server.arg("password");
    doc["ssid2"] = server.arg("ssid2");
    doc["password2"] = server.arg("password2");
    apiKeyShort = server.arg("apiKeyShort");
    // Kopiëer de String veilig naar de globale char-array 'apiKey'
    //apiKeyString.toCharArray(apiKey, MAX_API_KEY_LENGTH);
    String shutdown_voltage = jsonNumber("shutdown_voltage", "3.2");
    doc["shutdown_voltage"] = serialized(shutdown_voltage);
    config.shutdown_voltage = shutdown_voltage.toFloat();
    doc["track_distance"] = server.arg("track_distance").toInt();
    doc["p1_lon"] = server.arg("p1_lon");
    doc["p1_lat"] = server.arg("p1_lat");
    doc["p2_lon"] = server.arg("p2_lon");
    doc["p2_lat"] = server.arg("p2_lat");

    int Ublox_type = server.arg("GPS_Type").toInt();
    if(Ublox_type == 0xFF) {  //not in config.txt but saved in EEPROM !!!)
      preferences.begin("gps_config", false); 
      preferences.putUChar("ublox_type", Ublox_type);
      preferences.end();
    }
    config.M10_high_nav = server.arg("M10_high_nav").toInt();
    if( config.M10_high_nav == SET_M10_HIGH_NAV) {  //not in config.txt but saved in EEPROM !!!)
      preferences.begin("gps_config", false);
      preferences.putUChar("M10_high_nav", SET_M10_HIGH_NAV);
      preferences.end();
      //config.M10_high_nav=SET_M10_HIGH_NAV;
    }
    apiKeyShort.trim();
    if(apiKeyShort.length()>35){
      preferences.begin("gps_config", false); // Open namespace in read-write modus
      // Sla de string permanent op onder de naam "api_key"
      preferences.putString("api_key", apiKeyShort);  
      preferences.end(); // Sluit en sla fysiek op 
      // Update direct de actieve globale char-array voor de uploadTask
      apiKeyShort.toCharArray(apiKey, MAX_API_KEY_LENGTH);
      // Een nieuwe sleutel krijgt een nieuwe kans: na een 401/403 stond de upload
      // anders stil tot een reboot, ook met de goede sleutel erin.
      apiKeyValid = true;
      // En de pagina toont daarna weer alleen het begin, zoals na een boot.
      apiKeyShort = kortApiKey(apiKeyShort);
    }
    //Write the new config first to a temporary file. Only if that worked, the old config.txt
    //becomes config_backup.txt and the temporary file becomes config.txt.
    //Before, config.txt was renamed first : if writing failed, there was no config.txt anymore.
    fs::FS& fs = sdOK ? (fs::FS&)SD_MMC : (fs::FS&)LITTLEFS;
    File file = fs.open("/config.tmp", FILE_WRITE);
    if (!file) {
      Serial.println(F("Failed to create /config.tmp"));
      sendConfigResult(F("Could not create the file (SD full / write-protected?), config.txt was NOT changed"));
      return;
    }
    size_t written = serializeJsonPretty(doc, file);
    file.close();
    if (written == 0) {
      Serial.println(F("Failed to write to /config.tmp"));
      fs.remove("/config.tmp");
      sendConfigResult(F("Failed to write the file, config.txt was NOT changed"));
      return;
    }
    if (config.config_fail == 2) {
      fs.remove("/config.txt");                         //config.txt was unreadable, keep the good config_backup.txt
    } else {
      fs.remove("/config_backup.txt");                  //rename fails on FAT if the target exists
      if (fs.exists("/config.txt")) fs.rename("/config.txt", "/config_backup.txt");
    }
    if (!fs.rename("/config.tmp", "/config.txt")) {
      Serial.println(F("Failed to rename /config.tmp -> /config.txt"));
      sendConfigResult(F("Failed to save config.txt, the previous config is in config_backup.txt"));
      return;
    }
    config.config_fail = 0;
  }
  sendConfigResult(F("Upload was successful!"));
  if (server.arg("reboot") == "yes") {
    Ublox_off();
    delay(1000);
    ESP.restart();  //restart as wanted
  }
}

//end SD Card webinterface download section

//begin OTA
/* Style */
String style =
  "<style>#file-input{display:inline-block;padding:6px 16px;border:1px solid var(--line);border-radius:999px;cursor:pointer;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;vertical-align:middle;margin-right:6px}"
  ".kvt.ck{table-layout:fixed}.kvt.ck td:first-child{white-space:normal}.kvt.ck td:nth-child(2){text-align:left;padding-left:8px}.kvt.ck td:last-child{font-weight:400;font-size:.85rem;text-align:right}"
  "#prgbar{background:var(--bg);border-radius:999px;overflow:hidden}#bar{background:var(--acc);width:0%;height:10px}</style>";

/* Login page *//*
void makeLoginString(void) {
  String actual_SW = SW_version;
  String e_type = E_paper_version;
  loginIndex = "";
  loginIndex += F("<form name=loginForm>");
  loginIndex += F("<h1>ESP32 Login</h1>");
  loginIndex += F("<h2>Actual firmware : ");
  loginIndex += actual_SW + "</h2>";
  loginIndex += F("<h2>");
  loginIndex += e_type + "</h2>";
  loginIndex += F("<input name=userid placeholder='User ID'> ");
  loginIndex += F("<input name=pwd placeholder=Password type=Password> ");
  loginIndex += F("<input type=submit onclick=check(this.form) class=btn value=Login></form>");
  loginIndex += F("<script>");
  loginIndex += F("function check(form) {");
  loginIndex += F("if(form.userid.value=='admin' && form.pwd.value=='admin')");  //hier wordt het paswoord bepaald !!
  loginIndex += F("{window.open('/serverIndex')}");
  loginIndex += F("else");
  loginIndex += F("{alert('Error Password or Username')}");
  loginIndex += F("}");
  loginIndex += F("</script>");
  loginIndex += style;
}
*/
//Table with the running firmware, display and the size of the partition the .bin has to fit in (login and update page).
String firmwareInfoTable(bool withCheck = false) {
  String partition_size_str = "unknown";
  const esp_partition_t* running_partition = esp_ota_get_running_partition();
  if (running_partition != NULL) {
    float size_mb = (float)running_partition->size / 1024.0 / 1024.0;
    partition_size_str = String(size_mb, 2) + " MB";
  }
  //withCheck: a third column in which the update page shows the result of the check of the chosen .bin (ids c-v, c-d, c-p)
  String t = withCheck ? F("<table class='kvt ck'><colgroup><col style='width:34%'><col style='width:30%'><col></colgroup>") : F("<table class='kvt'>");
  t += F("<tr><td>Actual firmware</td><td>");
  t += String(SW_version) + F("</td>") + (withCheck ? F("<td id='c-v' class='sub'>&ndash;</td>") : F("")) + F("</tr><tr><td>Display</td><td>");
  t += String(E_paper_version) + F("</td>") + (withCheck ? F("<td id='c-d' class='sub'>&ndash;</td>") : F("")) + F("</tr><tr><td>The .bin has to fit in</td><td>");
  t += partition_size_str + F("</td>") + (withCheck ? F("<td id='c-p' class='sub'>&ndash;</td>") : F("")) + F("</tr></table>");
  return t;
}
void makeLoginString(void) {
  loginIndex = "";
  loginIndex += F("<div class='fhead'><h3>Firmware</h3></div><div class='card'>");
  loginIndex += firmwareInfoTable();
  loginIndex += F("<form name=loginForm onsubmit='return check(this)'>");
  loginIndex += F("<input name=userid placeholder='User ID' style='display:block;width:100%;max-width:22em;margin:0 0 8px'>");
  loginIndex += F("<input name=pwd placeholder=Password type=Password style='display:block;width:100%;max-width:22em;margin:0 0 10px'>");
  loginIndex += F("<input type=submit class=btn value=Login></form></div>");
  loginIndex += F("<script>");
  loginIndex += F("function check(form) {");
  loginIndex += F("if(form.userid.value=='admin' && form.pwd.value=='admin')");  //hier wordt het paswoord bepaald !!
  loginIndex += F("{location.href='/serverIndex'}");
  loginIndex += F("else");
  loginIndex += F("{alert('Error Password or Username')}");
  loginIndex += F("return false}");
  loginIndex += F("</script>");
}

/* Server Index Page */
//https://github.com/italocjs/ESP32_OTA_APMODE/blob/main/Main.cpp
//Plain JavaScript, no external libraries (jQuery from googleapis was removed):
//in AP mode the browser has no internet access, so the page has to work stand-alone (issue #16).
//action='/update' is also the fallback if JavaScript is disabled.
String serverIndex =
  "<div class='fhead'><h3>Firmware update</h3></div><div class='card'>"
  "<form method='POST' action='/update' enctype='multipart/form-data' id='upload_form'>"
  "<input type='file' name='update' id='file' accept='.bin' onchange='sub(this)' style='display:none'>"
  "<label id='file-input' for='file'>   Choose file...</label>"
  "<input type='submit' class='btn' value='Update'>"
  "<div id='prg'></div>"
  "<br><div id='prgbar'><div id='bar'></div></div><br></form></div>"
  "<script>"
  "function sub(obj){"
  "var fileName = obj.value.split('\\\\');"
  "document.getElementById('file-input').innerHTML = '   '+ fileName[fileName.length-1];"
  "chk(obj.files[0]);"
  "}"
  //Simple check of the chosen file against this logger (DEV is filled in by the page): size against the partition, display type and version from the file name.
  "window.BLK='';window.WRN='';"
  "function ver(t){var m=/(\\d+)\\.(\\d+)([a-z]?)/.exec(t);return m?[+m[1],+m[2],m[3]||'']:null}"
  "function cmp(a,b){for(var i=0;i<3;i++){if(a[i]<b[i])return -1;if(a[i]>b[i])return 1}return 0}"
  "function chk(f){var n=f.name,R={},B='',W='',mb=function(x){return (Math.floor(x/10485.76)/100).toFixed(2)+' MB'};"
  "function set(r,k,t,lg){R[r]=[k,t];if(k=='x'&&!B)B=lg||t;if(k=='w')W+=(W?' ':'')+(lg||t)}"
  "if(f.size>DEV.part)set('p','x','Too big ('+mb(f.size)+')','Does not fit: this file is '+mb(f.size)+' and the partition of this logger is '+mb(DEV.part)+'. A V7 firmware needs the larger partition table; flash it once over USB.');"
  "else if(f.size<100000)set('p','x','Too small ('+(f.size/1024).toFixed(0)+' kB)','This file is too small to be a firmware ('+(f.size/1024).toFixed(0)+' kB).');"
  "else set('p','v','Fits ('+mb(f.size)+')');"
  "var dp=/(B72|B73|B74|BN)/.exec(DEV.disp),fp=/(B72|B73|B74|BN)/.exec(n),ds=/(213|266)/.exec(DEV.disp),fs=/(213|266)/.exec(n),fz=fs?fs[1]:(fp?'213':null);"
  "if(dp&&fp&&dp[1]!=fp[1])set('d','x','Is for '+fp[1],'Wrong display type: this logger has '+dp[1]+', the file is for '+fp[1]+'.');"
  "else if(ds&&fz&&ds[1]!=fz)set('d','x','Is for '+fz,'Wrong screen size: this logger has the '+ds[1]+' display, the file is for '+fz+(fs?'':' (the name has no 266)')+'.');"
  "else if(dp&&fp)set('d','v',fp[1]+' '+fz+' is correct');"
  "else if(ds&&fs)set('d','v',fs[1]+(fp||fs[1]!='213'?'':' (all types)')+' is correct');"
  "else set('d','w','Display unknown','The display type could not be read from the file name.');"
  "var a=ver(DEV.fw),b=ver(n);"
  "if(a&&b){var c=cmp(b,a),nm=function(x){return x[0]+'.'+x[1]+x[2]};"
  "if(c>0)set('v','v','Newer ('+nm(b)+')');"
  "else if(c==0)set('v','w','Same version','This is the same version as the running firmware ('+nm(b)+').');"
  "else set('v','w','Older ('+nm(b)+')','This is an older version ('+nm(b)+') than the running firmware ('+nm(a)+').')}"
  "else set('v','w','Version unknown','The version could not be read from the file name, so it was not compared.');"
  "var col={v:'#1a9d54',w:'#d48806',x:'var(--bad)'},sy={v:'\\u2713',w:'!',x:'\\u2717'};"
  "function rd(){['v','d','p'].forEach(function(r){var e=R[r],c=document.getElementById('c-'+r);if(c)c.innerHTML=e?'<span style=\"color:'+col[e[0]]+'\"><b>'+sy[e[0]]+'</b> '+e[1]+'</span>':''});window.BLK=B;window.WRN=W}rd();"
  //a firmware image starts with the byte 0xE9
  "var fr=new FileReader();fr.onload=function(){if(f.size>=100000&&new Uint8Array(fr.result)[0]!=233){set('p','x','Not a firmware','The file does not start with the header of a firmware image (0xE9), so it is not a firmware.');rd()}};fr.readAsArrayBuffer(f.slice(0,1))}"
  "document.getElementById('upload_form').addEventListener('submit', function(e){"
  "e.preventDefault();"
  "if (!document.getElementById('file').files.length) { alert('Choose a .bin file first'); return; }"
  "if (window.BLK) { alert(window.BLK); return; }"
  "if (window.WRN && !confirm(window.WRN + '\\n\\nUpdate anyway?')) return;"
  "var prg = document.getElementById('prg');"
  "var bar = document.getElementById('bar');"
  "var xhr = new XMLHttpRequest();"
  "xhr.upload.addEventListener('progress', function(evt) {"
  "if (evt.lengthComputable) {"
  "var per = Math.round(evt.loaded / evt.total * 100);"
  "prg.innerHTML = 'progress: ' + per + '%';"
  "bar.style.width = per + '%';"
  "}"
  "});"
  "xhr.onload = function() {"
  "prg.innerHTML = (xhr.responseText == 'OK') ? 'Update OK, the logger reboots now...' : 'Update FAILED';"
  "};"
  "xhr.onerror = function() { prg.innerHTML = 'Upload error, connection lost?'; };"
  "xhr.open('POST', '/update');"
  "xhr.send(new FormData(this));"
  "});"
  "</script>"
  + style;

const uint16_t OTA_CHECK_INTERVAL = 20000;  // ms
uint32_t _lastOTACheck = 0;

/* setup function */
// Status for the header of the web pages (time, GPS, Wi-Fi, SD, battery), polled by app.js.
const char* gpsChip(int longname);  // E_paper.cpp
static void jsonText(String& j, const char* key, const char* value) {
  j += "\""; j += key; j += "\":\"";
  for (const char* p = value; *p; p++) {
    if (*p == '"' || *p == '\\') { j += '\\'; j += *p; }
    else if ((uint8_t)*p >= 0x20) j += *p;
  }
  j += "\",";
}
String statusJson() {
  String j = "{";
  j.reserve(400);
  jsonText(j, "name", config.Sleep_info);
  jsonText(j, "fw", SW_version);
  jsonText(j, "display", E_paper_version);
  jsonText(j, "unit", config.cal_speed > 3 ? "km/h" : "kn");
  char t[8] = "", d[12] = "";
  if (time(nullptr) > 1700000000) {  // clock set (NTP or GPS)
    struct tm now;
    time_t tt = time(nullptr);
    localtime_r(&tt, &now);
    snprintf(t, sizeof(t), "%02d:%02d", now.tm_hour, now.tm_min);
    snprintf(d, sizeof(d), "%02d-%02d-%04d", now.tm_mday, now.tm_mon + 1, now.tm_year + 1900);
  }
  jsonText(j, "time", t);
  jsonText(j, "date", d);
  float bat_perc = 100 * (1 - (VOLTAGE_100 - RTC_voltage_bat) / (VOLTAGE_100 - VOLTAGE_0));
  if (bat_perc > 100) bat_perc = 100;
  if (bat_perc < 0) bat_perc = 0;
  j += "\"bat\":" + String(RTC_voltage_bat, 2) + ",\"batPct\":" + String((int)(bat_perc + 0.5f));
  const bool store = sdOK || LITTLEFS_OK;
  const uint64_t freeKB = store ? Free_space() : 0;
  j += ",\"sd\":" + String(store ? "true" : "false") + ",\"storeH\":" + String(store ? Logtime_left(freeKB) / 60 : 0) +
       ",\"freeKB\":" + String((unsigned long)freeKB);
  if (Wifi_on) {
    j += ",\"wifi\":{\"ap\":" + String(SoftAP_connection ? "true" : "false") + ",\"rssi\":" + String(Wifi_rssi) + ",";
    jsonText(j, "ssid", SoftAP_connection ? "ESP32AP" : actual_ssid.c_str());
    jsonText(j, "ip", IP_adress.c_str());
    j.remove(j.length() - 1);  // trailing comma
    j += "}";
  } else {
    j += ",\"wifi\":null";
  }
  j += ",\"gps\":{\"chip\":\"" + String(ubxMessage.monVER.swVersion[0] ? gpsChip(0) : "") + "\",\"sats\":" +
       String(ubxMessage.navPvt.numSV) + ",\"fix\":" + String(ubxMessage.navPvt.fixType) + "}";
  if (ubxMessage.navPvt.fixType >= 2)  // position of the logger, 3 decimals (about 100 m), only for the weather bar
    j += ",\"pos\":{\"lat\":" + String(ubxMessage.navPvt.lat / 10000000.0f, 3) + ",\"lon\":" + String(ubxMessage.navPvt.lon / 10000000.0f, 3) + "}";
  j += ",\"upload\":" + String(uploadPossible() ? "true" : "false");
#ifdef AUTO_UPLOAD_SPEEDSURF
  // auto upload: busy, bytes sent and the last result, for the "upload queued" label in the file list
  j += ",\"up\":{\"busy\":" + String(isUploading ? "true" : "false") + ",\"bytes\":" + String((unsigned)uploadBytes) + ",";
  jsonText(j, "msg", uploadStatus);
  j.remove(j.length() - 1);  // trailing comma
  j += "}";
#endif
  j += "}";
  return j;
}

void OTA_setup(void) {
  //Wifi connection already started !!
  /*use mdns for host name resolution*/

  /* add initialize sd card */
  if (!MDNS.begin(host)) {  //http://esp32.local
    Serial.println("Error config up MDNS responder!");
    while (1) {
      delay(1000);
    }
  }
  Serial.println("mDNS responder started");
  /*return index page which is stored in serverIndex */
  server.on("/firmware", HTTP_GET, []() {
    lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
    makeLoginString();
    SendHTML_Header();
    webpage += loginIndex;
    append_page_footer();
    SendHTML_Content();
    SendHTML_Stop();
  });
  server.on("/serverIndex", HTTP_GET, []() {
    lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
    SendHTML_Header();
    {
      int f = serverIndex.indexOf("<form method='POST'");  //the info table goes in front of the form
      webpage += serverIndex.substring(0, f);
      webpage += firmwareInfoTable(true);
      webpage += serverIndex.substring(f);
      const esp_partition_t* rp = esp_ota_get_running_partition();
      webpage += "<script>var DEV={fw:'" + String(SW_version) + "',disp:'" + String(E_paper_version) + "',part:" + String(rp ? rp->size : 0) + "}</script>";
    }
    append_page_footer();
    SendHTML_Content();
    SendHTML_Stop();
  });
  // Favicons (PNG, cached by the browser for a week).
  auto icon = [](const uint8_t* data, size_t len) {
    server.sendHeader("Cache-Control", "max-age=604800");
    server.send_P(200, "image/png", (const char*)data, len);
  };
  // Style and script of all pages: cached by the browser and only sent again
  // after a firmware update (ETag = build time; otherwise "304 Not Modified").
  static const char* kHeaders[] = {"If-None-Match"};
  server.collectHeaders(kHeaders, 1);
  // With WEB_GZ (the standard V6 and V7 builds) both are stored gzip-compressed
  // and the browser unpacks them; len 0 = plain text.
  auto asset = [](const char* data, size_t len, const char* type) {
    static const char kTag[] = "\"" __DATE__ " " __TIME__ "\"";
    server.sendHeader("ETag", kTag);
    server.sendHeader("Cache-Control", "no-cache");
    if (server.header("If-None-Match") == kTag) {
      server.send(304, type, "");
      return;
    }
    if (len == 0) return server.send_P(200, type, data);
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, type, data, len);
  };
#ifdef WEB_GZ
  server.on("/app.css", HTTP_GET, [asset]() { asset((const char*)app_css_gz, sizeof(app_css_gz), "text/css"); });
  server.on("/app.js", HTTP_GET, [asset]() { asset((const char*)app_js_gz, sizeof(app_js_gz), "application/javascript"); });
#else
  server.on("/app.css", HTTP_GET, [asset]() { asset(app_css, 0, "text/css"); });
  server.on("/app.js", HTTP_GET, [asset]() { asset(app_js, 0, "application/javascript"); });
#endif
  server.on("/favicon.ico", HTTP_GET, [icon]() { icon(kFavicon32, kFavicon32_len); });
  server.on("/favicon.png", HTTP_GET, [icon]() { icon(kFavicon32, kFavicon32_len); });
#ifdef NO_ESP_GPS_ICON
  server.on("/esp-gps-icon-180.png", HTTP_GET, [icon]() { icon(kFavicon32, kFavicon32_len); });
#else
  server.on("/esp-gps-icon-180.png", HTTP_GET, [icon]() { icon(kEspGpsIcon180, kEspGpsIcon180_len); });
#endif
  server.on("/status.json", HTTP_GET, []() {  // header chips of the web pages
    server.sendHeader("Cache-Control", "no-cache");
    server.send(200, "application/json", statusJson());
  });
  //add webserver and fileupload part
  server.on("/", SD_directory);
  server.on("/archive_list", SD_archive_list);
  server.on("/archive_file", SD_archive_file);
  server.on("/dl", HTTP_GET, fileDownload);
  server.on("/fileop", HTTP_POST, fileOp);
  server.on("/posted", HTTP_GET, postedList);
#ifndef NO_WEB_RESULTS
  server.on("/files.json", HTTP_GET, filesJson);
  server.on("/results", HTTP_GET, resultsPage);
#endif
#ifndef NO_WEB_SCREENS
  server.on("/screens", HTTP_GET, screensPage);
  server.on("/screens.json", HTTP_GET, screensJson);
  server.on("/screens", HTTP_POST, screensSave);
#endif
#ifndef NO_WEB_SCREENS
  server.on("/preview", HTTP_GET, screenPreview);
#endif
  server.on("/upload", File_Upload);
  server.on("/gpstc",GPSTC_Upload);
  server.on("/sleep", HTTP_POST, Web_sleep);
  server.on("/sleep", HTTP_GET, []() {
    //GET never turns the logger off (prefetch, crawler); a 405 here tells an app this firmware has POST /sleep
    lastHttpMs = millis();  //also the app's keep-alive, every 15 s
    server.sendHeader("Allow", "POST");
    server.send(405, "text/plain", "Use POST to turn the logger off");
  });
  server.on("/fupload", HTTP_POST, fileUploadDone, handleFileUpload);
  server.on("/config", Config_TXT);
  server.on("/configupload", HTTP_POST, handleConfigUpload);  //POST only, a GET must never overwrite config.txt
  /*handling uploading firmware file */
  server.on("/update", HTTP_POST, []() {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
      Ublox_off();
      delay(1000);  //to force the ublox again to default (9600 bd)
      ESP.restart();
    },
    []() {
      HTTPUpload& upload = server.upload();
      static bool update_rejected = false;  //set when the file is not a valid firmware, the running firmware stays untouched
      lastHttpMs = millis();  //a person on this page is here, for the soft AP grace
      if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        update_rejected = false;
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {  //start with max available size
          Update.printError(Serial);
          update_rejected = true;
        }
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (update_rejected) return;  //ignore the rest of a rejected upload
        //first block : totalSize is still 0 ; every ESP32 app image starts with magic byte 0xE9, anything else is not a firmware .bin
        if (upload.totalSize == 0 && upload.buf[0] != 0xE9) {
          Serial.println("Update rejected : not a valid ESP32 firmware file");
          Update.abort();
          update_rejected = true;
          return;
        }
        /* flashing firmware to ESP*/
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
          Update.printError(Serial);
          Update.abort();  //.bin too big for the partition, or write error : stop, running firmware stays untouched
          update_rejected = true;
        }
      } else if (upload.status == UPLOAD_FILE_END) {
        if (update_rejected) {
          Serial.println("Update FAILED, firmware not changed");
        } else if (Update.end(true)) {  //true to set the size to the current progress
          Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
        } else {
          Update.printError(Serial);
        }
      }
    });
  server.begin();

  _lastOTACheck = millis();
}

#if defined USE_AUTO_OTA_UPDATE
#include "HTTPClient.h"
/**
 * from https://github.com/platformio/bintray-secure-ota
*/
#define STRINGV(s) #s
#ifndef OTA_URL
#define OTA_URL http://esplogger.majasa.ee
#endif
#ifndef OTA_PATH
#define OTA_PATH / api / firmware / versions /
#endif
//const char *test_host = "http://esplogger.majasa.ee";  
// Connection port (HTTPS)
const int port = 443;

// Connection timeout
const uint32_t RESPONSE_TIMEOUT_MS = 5000;

// Variables to validate firmware content
volatile int contentLength = 0;
volatile bool isValidContentType = false;

inline String getHeaderValue(String header, String headerName) {
  return header.substring(strlen(headerName.c_str()));
}

String getApiHost() {
  return String("https://esplogger.majasa.ee");
  //return String(STRINGV(OTA_URL));
}

String getLatestVersionRequestPath() {
  //String path = STRINGV(OTA_PATH);
  String path ="https://esplogger.majasa.ee/api/firmware/versions/";
  return String(path + "_stable");
}

String getBinaryRequestPath(const String& version) {
  return String("/api/firmware/versions/" + version + "/firmware_v_" + version + ".bin");
}

void processOTAUpdate(const String version) {
  String currentHost = getApiHost();
  String prevHost = currentHost;
  String firmwarePath = getBinaryRequestPath(version);
  if (!firmwarePath.endsWith(".bin")) {
    Serial.println("Unsupported binary format. OTA update cannot be performed!");
    return;
  }
  WiFiClientSecure client;
  client.setInsecure();
  //WiFiClient client;
  if (!client.connect(currentHost.c_str(), port)) {
    Serial.println("Cannot connect to " + currentHost);
    return;
  }
  bool redirect = true;
  while (redirect) {
    if (currentHost != prevHost) {
      client.stop();
      //client.setCACert(bintray.getCertificate(currentHost));
      if (!client.connect(currentHost.c_str(), port)) {
        Serial.println("Redirect detected! Cannot connect to " + currentHost + " for some reason!");
        return;
      }
    }
    client.print(String("GET ") + firmwarePath  + " HTTP/1.1\r\n");
   // client.print(String("Host: ") + currentHost + "\r\n");
   // client.print("Cache-Control: no-cache\r\n");
    client.print("Connection: close\r\n\r\n");

    unsigned long timeout = millis();
    while (client.available() == 0) {
      if (millis() - timeout > RESPONSE_TIMEOUT_MS) {
        Serial.println("Client Timeout !");
        client.stop();
        return;
      }
    }
    while (client.available()) {
      String line = client.readStringUntil('\n');
      Serial.println(line);
      // Check if the line is end of headers by removing space symbol
      line.trim();
      // if the the line is empty, this is the end of the headers
      if (!line.length()) {
        break;  // proceed to OTA update
      }
      // Check allowed HTTP responses
      if (line.startsWith("HTTP/1.1")) {
        if (line.indexOf("200") > 0) {
          Serial.println("Got 200 status code from server. Proceeding to firmware flashing");
          redirect = false;
        } else if (line.indexOf("302") > 0) {
          Serial.println("Got 302 status code from server. Redirecting to the new address");
          redirect = true;
        } else {
          Serial.println("Could not get a valid firmware url");
          //Unexptected HTTP response. Retry or skip update?
          redirect = false;
        }
      }

      // Extracting new redirect location
      if (line.startsWith("Location: ")) {
        String newUrl = getHeaderValue(line, "Location: ");
        Serial.println("Got new url: " + newUrl);
        newUrl.remove(0, newUrl.indexOf("//") + 2);
        currentHost = newUrl.substring(0, newUrl.indexOf('/'));
        newUrl.remove(newUrl.indexOf(currentHost), currentHost.length());
        firmwarePath = newUrl;
        Serial.println("firmwarePath: " + firmwarePath);
        continue;
      }

      // Checking headers
      if (line.startsWith("content-length: ")) {
        contentLength = atoi((getHeaderValue(line, "content-length: ")).c_str());
        Serial.println("Got " + String(contentLength) + " bytes from server");
      }

      if (line.startsWith("content-type: ")) {
        String contentType = getHeaderValue(line, "content-type: ");
        Serial.println("Got " + contentType + " payload.");
        if (contentType == "application/octet-stream") {
          isValidContentType = true;
        }
      }
    }

    // check whether we have everything for OTA update
    if (contentLength && isValidContentType) {
      Serial.println("Starting Over-The-Air update. This may take some time to complete ...");
    } else {
      Serial.println("There was no valid content in the response from the OTA server!");
      client.flush();
    }
  }
}

String requestHTTPContent() {
  String payload = "";
  String currentHost = getApiHost();
  WiFiClientSecure client;
  client.setInsecure();
  String versionPath = getLatestVersionRequestPath();
  Serial.println(versionPath);
  if (!client.connect(currentHost.c_str(), port)) {
    Serial.println("request : Cannot connect to " + currentHost);
    return payload;
  }
  client.print(String("GET ") + versionPath + " HTTP/1.1\r\n");
  Serial.println(String("GET ") + versionPath + " HTTP/1.1\r\n");
  //client.print(String("Host: ") + currentHost + "\r\n");
  //Serial.println(String("Host: ") + currentHost + "\r\n");
  client.print("Cache-Control: no-cache\r\n");
  client.print("Connection: close\r\n\r\n");
  unsigned long timeout = millis();
  while (client.available() == 0) {
    if (millis() - timeout > RESPONSE_TIMEOUT_MS) {
      Serial.println("Client Timeout !");
      client.stop();
      return payload;
    }
  }
  while (client.available()) {
    String line = client.readStringUntil('\n');
    line.trim();
    Serial.print("Return  ");
    Serial.print(line);
    Serial.print(" length");
    Serial.println(line.length());
    int content = 0;
   
    // if the the line is empty, this is the end of the headers
    if (!content && !line.length()) {
      content = 1;  // proceed to OTA update
      continue;
    }
    if (line.startsWith("content-type: ")) {
      String contentType = getHeaderValue(line, "content-type: ");
      Serial.println(contentType);
      //if (contentType == "text/plain") {
      //if (contentType == "application/octet_stream") { 
      if(true){
        Serial.println("ValidContentType") ;
        isValidContentType = true;
      }
      continue;
    }
    if (isValidContentType && content == 1) {
      if (!line.length()) {
        Serial.println("isValidContentType && content == 1");
        continue;
      }
      payload += line;
      Serial.print(payload);Serial.print(" Line length "); Serial.println(line.length());
      break;  //1 line for version string
    }
  }
  client.flush();
  Serial.println(payload);
  return payload;
}

void checkFirmwareUpdates() {
  // Fetch the latest firmware version
 // const String latest = requestHTTPContent();
  const String latest = "https://github.com/RP6conrad/ESP-GPS-Logger/blob/master/Bin_files_B74/Rtos5.89B74.bin"
  if (latest.length() == 0) {
    Serial.println("Could not load info about the latest firmware, so nothing to update. Continue ...");
    return;
  } else if (atoi(latest.c_str()) <= VERSION) {
    //Serial.println("The current firmware is up to date. Continue ...");
    return;
  }

  Serial.println("There is a new version of firmware available: v." + latest);
 // https://github.com/RP6conrad/ESP-GPS-Logger/blob/master/Bin_files_B74/Rtos5.89B74.bin
  processOTAUpdate(latest);
}

#endif