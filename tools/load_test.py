"""
load_test.py - ThermoGuard HTTP Stability Test (REQ-10)
Sends 20 rapid GET requests to http://192.168.4.1/data and checks:
  1. All 20 requests return HTTP 200 OK with valid JSON.
  2. ESP32 free_heap stays stable (no memory leak or crash).

Usage:
  1. Connect your laptop WiFi to "ThermoGuard-AP"
  2. Run: python tools/load_test.py
"""

import json
import time
import urllib.request

URL = "http://192.168.4.1/data"
TOTAL_REQUESTS = 20

passed = 0
failed = 0
heap_readings = []

print(f"Starting {TOTAL_REQUESTS} rapid requests to {URL}...\n")
start_time = time.time()

for i in range(1, TOTAL_REQUESTS + 1):
    try:
        with urllib.request.urlopen(URL, timeout=3) as response:
            status = response.status
            body = response.read().decode("utf-8")
            data = json.loads(body)

            if status == 200 and "free_heap" in data:
                passed += 1
                heap_readings.append(data["free_heap"])
                print(
                    f"[{i:02d}/{TOTAL_REQUESTS}] OK | "
                    f"T={data['temp_c']} C | Online={data['online']} | "
                    f"Heap={data['free_heap']} B | BadCS={data['bad_cs']}"
                )
            else:
                failed += 1
                print(f"[{i:02d}/{TOTAL_REQUESTS}] FAIL | Unexpected status/JSON")
    except Exception as err:
        failed += 1
        print(f"[{i:02d}/{TOTAL_REQUESTS}] ERROR | {err}")

elapsed = time.time() - start_time

print("\n=== Load Test Summary ===")
print(f"Passed: {passed}/{TOTAL_REQUESTS} | Failed: {failed} | Time: {elapsed:.2f} s")

if heap_readings:
    first_heap = heap_readings[0]
    last_heap = heap_readings[-1]
    min_heap = min(heap_readings)
    print(f"First Heap: {first_heap} B | Last Heap: {last_heap} B | Min Heap: {min_heap} B")