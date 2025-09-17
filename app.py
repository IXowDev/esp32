# app.py
# Simple Flask server to receive JPEG POSTs and save them to disk.
from flask import Flask, request, abort
from datetime import datetime
from pathlib import Path
import os

UPLOAD_DIR = Path("received_photos")
UPLOAD_DIR.mkdir(exist_ok=True)

app = Flask(__name__)

@app.route("/upload", methods=["POST"])
def upload_image():
    content_type = request.headers.get("Content-Type", "")
    if "image/jpeg" not in content_type and "application/octet-stream" not in content_type:
        return "Unsupported Content-Type", 400
    data = request.get_data()
    if not data:
        return "No data", 400
    ts = datetime.now().strftime("%Y%m%d_%H%M%S")
    filename = UPLOAD_DIR / f"photo_{ts}.jpg"
    with open(filename, "wb") as f:
        f.write(data)
    print(f"Saved {filename} ({len(data)} bytes)")
    return "OK", 200

if __name__ == "__main__":
    # For testing only. In production use a proper WSGI server.
    app.run(host="0.0.0.0", port=8000, debug=True)
