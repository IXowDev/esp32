ESP32-CAM + HX711 Auto-Capture (Trigger at >= 60 g)
===========================================

What’s included
- auto_capture_esp32cam_hx711.ino   -> Arduino sketch for ESP32-CAM (AI-Thinker)
- app.py                            -> Simple Flask server to receive JPEG POSTs
- requirements.txt                  -> Python requirements for server
- README.md                         -> This file

How it works
- ESP32-CAM reads weight from HX711. When weight >= 60 g the camera takes a photo and sends it via HTTP POST to POST_URL.
- The Flask server (app.py) listens on /upload and saves the raw JPEG body to the folder `received_photos/`.

Setup steps (ESP32-CAM)
1. Install Arduino ESP32 board package and HX711 library (e.g. Bogde/HX711).
2. Edit `auto_capture_esp32cam_hx711.ino`:
   - Set WIFI_SSID and WIFI_PASS
   - Set POST_URL to your server (e.g. http://192.168.1.100:8000/upload)
   - Adjust `calibration_factor` for your load cell (see Calibrating below)
3. Upload sketch to AI-Thinker ESP32-CAM.
4. Power the ESP32-CAM and ensure it connects to WiFi and the Flask server is reachable.

Setup steps (Server)
1. (Optional) Create a Python virtual environment.
2. Install requirements: `pip install -r requirements.txt`
3. Run server: `python app.py`
4. Received images will be saved under `received_photos/`.

Wiring (suggested)
- HX711 DOUT -> GPIO33
- HX711 SCK  -> GPIO32
- HX711 VCC  -> 5V (or 3.3V depending on module)
- HX711 GND  -> GND
- ESP32-CAM powered with stable 5V supply
- Make sure grounds are common (ESP32 + HX711)

Calibrating HX711 (quick guide)
1. Set calibration_factor to an approximate value (example in code: 2280.0).
2. Upload and open Serial Monitor (115200 baud). Tare the scale (code calls tare() on startup).
3. Place a known weight (e.g. 100 g). Note the value printed by `scale.get_units()`.
4. New calibration = calibration_factor * (measured_value / known_weight)
5. Update `calibration_factor` and re-upload until weights read correctly.

Notes & Troubleshooting
- If HTTP POST fails, check WiFi connectivity and POST_URL reachable from ESP32 network.
- If camera init fails, ensure correct camera pins for your module and adequate power.
- For production, secure the endpoint or use authentication. This example is for local/test use only.
