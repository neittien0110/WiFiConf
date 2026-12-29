#ifndef WEB_PAGES_H
#define WEB_PAGES_H

#include <Arduino.h>

/** @brief Trang chủ (trước đây là /index.html trên LittleFS) */
const char PAGE_INDEX[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html>
<head>
<title>OnDevice - Homepage</title> 
<meta charset="utf-8">
<style>
html {
    font-size: 42px;
    padding-left: 5px;
    font-family: Arial, sans-serif;
}

.button {
  border: none;
  color: white;
  padding: 16px 32px;
  text-align: center;
  text-decoration: none;
  display: inline-block;
  font-size: 2em;
  margin: 0.1em 15% 0.1em 15%;
  transition-duration: 0.4s;
  width: 70%;
}

.button1 {
  background-color: white; 
  color: black; 
  border: 2px solid #4CAF50;
}
.button1:hover {
  background-color: #4CAF50;
  color: white;
}
.button2 {
  background-color: white; 
  color: black; 
  border: 2px solid #008CBA;
}
.button2:hover {
  background-color: #008CBA;
  color: white;
}
table {
  border-collapse: collapse;
  width: 100%;
}
td {
  padding: 8px;
  overflow-wrap: anywhere;
}
tr:nth-child(even) {
  background-color: #D6EEEE;
}
.actions {
  text-align: right;
  white-space: nowrap;
}
.move {
  font-size: 1em;
  padding: 4px 24px;
  margin-left: 8px;
}
</style>
<script>
    function GetSettings() {
        fetch('/cgi/settings')
        .then(res => res.json())
        .then(cfg => {
            document.getElementById("ssid").textContent = cfg.ssid;
            document.getElementById("did").textContent = cfg.did;
            document.getElementById("mac").textContent = cfg.mac;
            document.getElementById("spoof").textContent = cfg.spoof || "none";
            document.querySelector(".max").textContent = cfg.max;
        })
    }
    function LoadWiFiList() {
        fetch('/cgi/list')
        .then(res => res.json())
        .then(list => {
            let table = document.getElementById("saved");
            table.textContent = "";
            list.forEach((net, i) => {
                let name = net.s;
                let row = table.insertRow();
                let info = row.insertCell();
                info.textContent = (i + 1) + ". " + name + " ";
                info.appendChild(LockIcon(net.lock));
                let cell = row.insertCell();
                cell.className = "actions";
                cell.appendChild(MoveButton("\u25B2", i, -1, i === 0));
                cell.appendChild(MoveButton("\u25BC", i, 1, i === list.length - 1));
                cell.appendChild(DeleteButton(name, i));
            });
        })
    }
    function MoveButton(label, index, dir, disabled) {
        let btn = document.createElement("button");
        btn.textContent = label;
        btn.className = "move";
        btn.disabled = disabled;
        btn.onclick = () => fetch('/cgi/move?i=' + index + '&d=' + dir).then(LoadWiFiList);
        return btn;
    }
    function LockIcon(lock) {
        let icon = document.createElement("span");
        icon.textContent = lock ? "\u{1F512}" : "\u{1F513}";
        icon.title = lock ? "Password" : "No password";
        return icon;
    }
    function DeleteButton(name, index) {
        let btn = document.createElement("button");
        btn.textContent = "\u2715";
        btn.className = "move";
        btn.onclick = () => {
            if (!confirm("Delete WiFi " + name + "?")) return;
            fetch('/cgi/delete?i=' + index + '&s=' + encodeURIComponent(name)).then(LoadWiFiList);
        };
        return btn;
    }
    function SetDeviceID() {
      let DeviceID = prompt("Please enter new Device ID:", "");
      if (DeviceID == null)  return;
      fetch('/cgi/save?d=' + DeviceID)
      .then(res => res.text())
      .then(text => {
        window.alert(text);
      })      
    }    
    function SetMac() {
      let mac = prompt("New MAC address (XX:XX:XX:XX:XX:XX)\nType clear to remove the spoofed MAC:", "");
      if (mac == null || mac.trim() === "")  return;
      mac = mac.trim();
      if (mac.toLowerCase() === "clear") mac = "-";
      fetch('/cgi/save?m=' + encodeURIComponent(mac))
      .then(res => res.text().then(text => {
        window.alert(res.ok ? "Saved. Press Restart to apply." : text);
        GetSettings();
      }))
    }
    function PureSettings() {
      if (confirm("Reset ALL settings (saved WiFi, Device ID, MAC) to default?")) {
        fetch('/cgi/save?clear=true')
        .then(res => res.text())
        .then(text => {
          window.alert(text);
          GetSettings();
          LoadWiFiList();
        });
      }
    }
</script>
</head>
<title>IoT - Scan WiFi Networks</title> 
<body onload="GetSettings(); LoadWiFiList()">
<div>
	<h2>Device WiFi Adhoc</h2>
	<p>Detect wifi network and permanent store ssid/password inside the device</p>
</div>
<div>
	<div>Current WiFi SSID:
        <span style="color: green; font-weight: bold;" id="ssid"></span>
    </div>       
    <div>Device ID:
        <span style="color: purple; font-weight: bold;" id="did"></span>
    </div> 
    <div>MAC (real):
        <span style="font-weight: bold;" id="mac"></span>
    </div>
    <div>MAC (spoofed):
        <span style="color: #c0392b; font-weight: bold;" id="spoof"></span>
    </div>
</div>
<div>
    <p>Saved WiFi, max <span class="max"></span> (top = highest priority)</p>
    <table id="saved"></table>
</div>
<div>
<button class="button button1" onclick="window.location.href='/enroll';">WiFiScan</button>
<button class="button button2" onclick="SetDeviceID()">DeviceID</button>
<button class="button button2" onclick="SetMac()">MAC Spoofing</button>
<button class="button button2" onclick="PureSettings()">Pure settings</button>
<button class="button button2" onclick="window.location.href='/restart';">Restart</button>
</div>
</body>
</html>)rawliteral";

/** @brief Trang quét WiFi (trước đây là /enroll.html trên LittleFS) */
const char PAGE_ENROLL[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>SIOT - Scan WiFi</title>    
<style>
  html {
      font-size: 42px;
      padding-left: 5px;
  }
 .button {
  border: none;
  color: white;
  padding: 10px 16px;
  text-align: center;
  text-decoration: none;
  display: inline-block;
  font-size: 1.5em;
  margin: 0.1em 15% 0.1em 15%;
  transition-duration: 0.4s;
  width: 70%;
}
.button1 {
  background-color: white; 
  color: black; 
  border: 2px solid #4CAF50;
}
.button1:hover {
  background-color: #4CAF50;
  color: white;
}
.button2 {
  background-color: white; 
  color: black; 
  border: 2px solid #008CBA;
}
.button2:hover {
  background-color: #008CBA;
  color: white;
}
table {
  border-collapse: collapse;
  width: 100%;
}

th, td {
  text-align: left;
  padding: 8px;
}

tr:nth-child(even) {
  background-color: #D6EEEE;
}
</style>
<script>
function showMax(){
    fetch('/cgi/settings')
    .then(res => res.json())
    .then(cfg => { document.getElementById("max").textContent = cfg.max; })
}
function scanwifi(){
    var table = document.getElementById("WiFiList");
    while (table.rows.length > 1) table.deleteRow(1);
    fetch('/cgi/scan')
    .then(res => res.json())
    .then(list => {
      list.forEach(net => { if (net.s) AddRow(table, net.s, net.rssi, net.lock); });
      AddRow(table, "<hidden>", "", null);
    })
}
function AddRow(table, ssid, rssi, lock){
  var row = table.insertRow(-1);
  var name = row.insertCell();
  name.textContent = ssid + " ";
  if (lock !== null) {
    var icon = document.createElement("span");
    icon.textContent = lock ? "\u{1F512}" : "\u{1F513}";
    icon.title = lock ? "Password" : "No password";
    name.appendChild(icon);
  }
  row.insertCell().textContent = rssi;
  var btn = document.createElement("button");
  btn.className = "button button2";
  btn.textContent = "Save..";
  btn.onclick = () => setpassword(ssid, lock);
  row.insertCell().appendChild(btn);
}
function setpassword(ssid, lock){
  if (lock === null) {
    ssid = prompt("Please enter the hidden WiFi Name:", "");
    if (!ssid) return;
  }
  var pass = "";
  if (lock === false) {
    if (!confirm("Save the open WiFi " + ssid + "?")) return;
  } else {
    pass = prompt("Please enter the password of the WiFi " + ssid + ":", "");
    if (pass == null) return;
  }
  SaveWiFi('/cgi/save?s=' + encodeURIComponent(ssid) + '&p=' + encodeURIComponent(pass));
}
function SaveWiFi(url){
  fetch(url).then(res => {
    if (res.status === 409) return AskReplace(url);
    return res.text().then(text => window.alert(text));
  })
}
function AskReplace(url){
  return fetch('/cgi/list')
    .then(res => res.json())
    .then(list => {
      let menu = list.map((net, i) => (i + 1) + ". " + net.s).join("\n");
      let choice = prompt("WiFi list is full. Number to overwrite:\n" + menu, "");
      if (choice == null) return;
      let n = Number(choice);
      if (!Number.isInteger(n) || n < 1 || n > list.length) {
        window.alert("Not saved: invalid number");
        return;
      }
      SaveWiFi(url + '&r=' + (n - 1));
    })
}
</script>
</head>
<body onload="showMax(); scanwifi()">
<div>
  <a href='/'>&lt;&lt;&lt; </a>
  <h2>WiFi Networks</h2>
</div>
<p>select an WiFi SSID and save its password.</p>
<p>You can save up to <b id="max"></b> networks.</p>
<button class="button button1" onclick="scanwifi()">Rescan...</button>
<table id="WiFiList">
  <tr>
  <th>SSID</th><th>S/N</th>
  <th>Action</th>
  </tr>
</table>
</body>
</html>)rawliteral";

#endif // WEB_PAGES_H