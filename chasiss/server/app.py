import os
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import Request, urlopen

from flask import Flask, jsonify, render_template, request


app = Flask(__name__)
ESP32_CONTROL_URL = os.environ.get(
    "CHASSIS_ESP32_URL", "http://192.168.4.1/control"
)


@app.get("/")
def joystick():
    return render_template("index.html")


@app.post("/api/control")
def control():
    payload = request.get_json(silent=True)
    if payload is None:
        return jsonify(error="A JSON command is required"), 400

    throttle = payload.get("throttle")
    steer = payload.get("steer")
    if throttle not in (-1, 0, 1) or steer not in (-1, 0, 1):
        return jsonify(error="throttle and steer must be -1, 0, or 1"), 400

    body = urlencode({"throttle": throttle, "steer": steer}).encode()
    esp_request = Request(
        ESP32_CONTROL_URL,
        data=body,
        headers={"Content-Type": "application/x-www-form-urlencoded"},
    )

    try:
        with urlopen(esp_request, timeout=2) as response:
            response.read()
    except HTTPError as error:
        return jsonify(error=f"ESP32 rejected command ({error.code})"), 502
    except URLError as error:
        return jsonify(error=f"Cannot reach ESP32: {error.reason}"), 502
    except TimeoutError:
        return jsonify(error="ESP32 request timed out"), 504

    return jsonify(status="ok", throttle=throttle, steer=steer)


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=int(os.environ.get("PORT", "5000")))
