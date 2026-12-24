# Flask joystick

1. Flash the ESP32 firmware with PlatformIO.
2. Connect the computer or phone running the Flask server to the
   `Chassis-Joystick` Wi-Fi network. Password: `chassis123`.
3. Install the server dependencies and start it:

   ```powershell
   python -m pip install -r server\requirements.txt
   python server\app.py
   ```

4. Open `http://localhost:5000` in a browser. The ESP32 defaults to
   `http://192.168.4.1/control`.

Set `CHASSIS_ESP32_URL` to use a different ESP32 control URL. Port 5000 can be
changed with the `PORT` environment variable.
