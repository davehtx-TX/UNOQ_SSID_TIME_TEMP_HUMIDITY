from arduino.app_utils import *
import time
import os

os.environ['TZ'] = 'America/Chicago'
time.tzset()

g_temp = "---"
g_hum  = "---"

def read_file(path, default):
    try:
        with open(path) as f:
            val = f.read().strip()
            return val if val else default
    except Exception as e:
        print(f"Error reading {path}: {e}")
        return default

def update_sensor(temp, hum):
    global g_temp, g_hum
    g_temp = temp
    g_hum  = hum

Bridge.provide("update_sensor", update_sensor)

def loop():
    ssid     = read_file("/app/ssid.txt", "No WiFi")
    ip       = read_file("/app/ip.txt",   "No IP")
    now      = time.localtime()
    date_str = time.strftime("%m/%d/%Y", now)
    time_str = time.strftime("%I:%M %p",  now)

    print(f"SSID: {ssid}  IP: {ip}  Date: {date_str}  Time: {time_str}  Temp: {g_temp}  Humidity: {g_hum}")
    try:
        Bridge.call("set_network_info", ssid, ip, date_str, time_str, timeout=60)
    except Exception as e:
        print(f"Bridge call failed: {e}")
    time.sleep(30)

App.run(user_loop=loop)