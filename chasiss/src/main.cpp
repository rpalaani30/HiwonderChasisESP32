
// ESP32 port of control.ino
// Requires the "ESP32Servo" library (Install via Library Manager) because ESP32
// has no hardware Servo class and the original delayMicroseconds() bit-banging
// approach is unreliable on ESP32 (WiFi/BT stack interrupts break the timing).
#include <Wire.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

#define I2C_ADDR        0x34

#define GET_LOW_BYTE(A) (uint8_t)((A))
//宏函数 获得A的低八位
#define GET_HIGH_BYTE(A) (uint8_t)((A) >> 8)
//宏函数 获得A的高八位
#define BYTE_TO_HW(A, B) ((((uint16_t)(A)) << 8) | (uint8_t)(B))
//宏函数 以A为高八位 B为低八位 合并为16位整形

#define ADC_BAT_ADDR                  0
#define MOTOR_TYPE_ADDR               20 //编码电机类型设置
#define MOTOR_ENCODER_POLARITY_ADDR   21 //设置编码方向极性，
//如果发现电机转速根本不受控制，要么最快速度转动，要么停止。可以将此地址的值重新设置一下
//范围0或1，默认0
#define MOTOR_FIXED_PWM_ADDR      31 //固定PWM控制，属于开环控制,范围（-100~100）
//#define SERVOS_ADDR_CMD 40
#define MOTOR_FIXED_SPEED_ADDR    51 //固定转速控制，属于闭环控制，
//单位：脉冲数每10毫秒，范围（根据具体的编码电机来，受编码线数，电压大小，负载大小等影响，一般在±50左右）

#define MOTOR_ENCODER_TOTAL_ADDR  60 //4个编码电机各自的总脉冲值
//如果已知电机每转一圈的脉冲数为U，又已知轮子的直径D，那么就可以通过脉冲计数的方式得知每个轮子行进的距离
//比如读到电机1的脉冲总数为P，那么行进的距离为(P/U) * (3.14159*D)
//对于不同的电机可以自行测试每圈的脉冲数U，可以手动旋转10圈读出脉冲数，然后取平均值得出

//电机类型具体值
#define MOTOR_TYPE_WITHOUT_ENCODER        0
#define MOTOR_TYPE_TT                     1
#define MOTOR_TYPE_N20                    2
#define MOTOR_TYPE_JGB37_520_12V_110RPM   3 //磁环每转是44个脉冲   减速比:90  默认

// ESP32-S3 boards don't break out GPIO21/22 (those are the original ESP32's
// default I2C pins); use GPIO8/GPIO9 instead, which exist on S3 DevKits.
int sdaPin = 8;
int sclPin = 9;

// GPIO12 is an ESP32 boot-strapping pin, so the servo is moved to GPIO13.
int servopin = 13;    //使用13号口输出舵机PWM信号
Servo myServo;
void servo(int myangle)
{
  myServo.write(myangle);   //ESP32Servo处理占空比与信号生成
}

uint8_t data[20];
bool WireWriteByte(uint8_t val)   //通过I2C发送字节数据
{
    Wire.beginTransmission(I2C_ADDR);
    Wire.write(val);
    if( Wire.endTransmission() != 0 ) {
        return false;
    }
    return true;
}
bool WireWriteDataArray(  uint8_t reg,uint8_t *val,unsigned int len)    //通过I2C发送数据
{
    unsigned int i;

    Wire.beginTransmission(I2C_ADDR);   //设置任务开始地址
    Wire.write(reg);    //头地址内容写入
    for(i = 0; i < len; i++) {
        Wire.write(val[i]);   //传入的内容写入I2C
    }
    if( Wire.endTransmission() != 0 ) {     //写入是否联通荣判断
        return false;
    }

    return true;
}

uint8_t MotorType = MOTOR_TYPE_JGB37_520_12V_110RPM;    //电机模式设置
uint8_t MotorEncoderPolarity = 0;     //电机极性设置
unsigned long lastSpeedSend = 0;
unsigned long lastControlReceived = 0;
int8_t currentThrottle = 0;
int8_t currentSteer = 0;
WebServer server(80);
DNSServer dnsServer;

const char *WIFI_SSID = "Chassis-Joystick";
const char *WIFI_PASSWORD = "chassis123";
const unsigned long COMMAND_TIMEOUT_MS = 1000;
const int MAX_MOTOR_SPEED = 30;

const char CONTROL_PAGE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
  <meta name="theme-color" content="#10151b">
  <title>Chassis Control</title>
  <style>
    *{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
    body{margin:0;min-height:100vh;display:grid;place-items:center;overflow:hidden;background:radial-gradient(circle at top,#263b4d,#10151b 62%);color:#fff;font-family:system-ui,sans-serif;touch-action:none}
    main{width:min(96vw,520px);text-align:center;padding:16px}
    h1{margin:0 0 4px}.hint{margin:0;color:#b7c5d1;font-size:.95rem}
    .controls{display:flex;align-items:center;justify-content:center;gap:22px;margin:28px 0 20px}
    .control-group{display:grid;gap:9px;color:#c9d6df;font-size:.9rem;font-weight:700}
    .pad{position:relative;border:2px solid #47647b;background:linear-gradient(#1a2b38,#111b24);box-shadow:inset 0 0 22px #0008,0 12px 30px #0006;touch-action:none}
    .pad:after{content:"";position:absolute;background:#55758c66}
    #throttlePad{width:min(30vw,130px);height:min(55vw,240px);border-radius:65px}
    #throttlePad:after{left:12%;top:50%;width:76%;height:2px;transform:translateY(-50%)}
    #steerPad{width:min(55vw,240px);height:min(30vw,130px);border-radius:65px}
    #steerPad:after{left:50%;top:12%;width:2px;height:76%;transform:translateX(-50%)}
    .stick{position:absolute;left:50%;top:50%;z-index:1;width:min(22vw,88px);aspect-ratio:1;border:4px solid #79caff;border-radius:50%;background:linear-gradient(145deg,#43b6ff,#176da9);box-shadow:0 8px 16px #0008,inset 0 3px 5px #ffffff44;transform:translate(-50%,-50%);pointer-events:none}
    .readout{display:flex;justify-content:center;gap:22px;margin-bottom:16px;color:#c9d6df;font-variant-numeric:tabular-nums}.readout strong{color:#fff}
    #stop{border:0;border-radius:16px;padding:13px 42px;background:#d84b4b;color:#fff;font-size:1rem;font-weight:800;box-shadow:0 5px 0 #812727}
    #stop:active{transform:translateY(4px);box-shadow:0 1px 0 #812727}
    #status{min-height:24px;margin:16px 0 0;color:#8de5ad;font-weight:700}#status.error{color:#ff8c8c}
  </style>
</head>
<body>
<main>
  <h1>Chassis Control</h1>
  <p class="hint">Use the left control for speed and the right control for steering.</p>
  <div class="controls">
    <div class="control-group">
      <span>FORWARD / BACK</span>
      <div id="throttlePad" class="pad" aria-label="Forward and back control">
        <div id="throttleStick" class="stick"></div>
      </div>
    </div>
    <div class="control-group">
      <span>LEFT / RIGHT</span>
      <div id="steerPad" class="pad" aria-label="Left and right steering control">
        <div id="steerStick" class="stick"></div>
      </div>
    </div>
  </div>
  <div class="readout"><span>Speed <strong id="speed">0%</strong></span><span>Steer <strong id="steer">0%</strong></span></div>
  <button id="stop" type="button">EMERGENCY STOP</button>
  <p id="status">Ready</p>
</main>
<script>
  const throttlePad = document.getElementById('throttlePad');
  const throttleStick = document.getElementById('throttleStick');
  const steerPad = document.getElementById('steerPad');
  const steerStick = document.getElementById('steerStick');
  const statusBox = document.getElementById('status');
  const speedBox = document.getElementById('speed');
  const steerBox = document.getElementById('steer');
  let throttle = 0;
  let steer = 0;
  let throttlePointerId = null;
  let steerPointerId = null;
  let lastSentAt = 0;
  let httpRequestActive = false;
  let queuedCommand = false;

  function displayControl() {
    speedBox.textContent = `${throttle}%`;
    steerBox.textContent = `${steer}%`;
  }

  function sendCommand(force = false) {
    const now = Date.now();
    if (!force && now - lastSentAt < 25) return;
    lastSentAt = now;
    if (httpRequestActive) {
      queuedCommand = true;
      return;
    }
    httpRequestActive = true;
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 250);
    fetch('/control', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: new URLSearchParams({throttle: String(throttle), steer: String(steer)}),
      cache: 'no-store',
      signal: controller.signal
    }).then(response => {
      if (!response.ok) throw new Error('Control failed');
      statusBox.textContent = throttle ? (throttle > 0 ? 'Forward' : 'Reverse') : steer ? 'Steering' : 'Connected';
      statusBox.className = '';
    }).catch(() => {
      throttle = 0;
      steer = 0;
      throttleStick.style.top = '50%';
      steerStick.style.left = '50%';
      displayControl();
      statusBox.textContent = 'Reconnecting...';
      statusBox.className = 'error';
    }).finally(() => {
      clearTimeout(timeout);
      httpRequestActive = false;
      if (queuedCommand) {
        queuedCommand = false;
        sendCommand(true);
      }
    });
  }

  function updateThrottle(event) {
    const rect = throttlePad.getBoundingClientRect();
    const travel = (rect.height - throttleStick.offsetHeight) / 2;
    const y = Math.max(-travel, Math.min(travel, event.clientY - rect.top - rect.height / 2));
    throttleStick.style.top = `${50 + y / rect.height * 100}%`;
    throttle = Math.round(-y / travel * 100);
    if (Math.abs(throttle) < 5) throttle = 0;
    displayControl();
    sendCommand();
  }

  function updateSteer(event) {
    const rect = steerPad.getBoundingClientRect();
    const travel = (rect.width - steerStick.offsetWidth) / 2;
    const x = Math.max(-travel, Math.min(travel, event.clientX - rect.left - rect.width / 2));
    steerStick.style.left = `${50 + x / rect.width * 100}%`;
    steer = Math.round(x / travel * 100);
    if (Math.abs(steer) < 5) steer = 0;
    displayControl();
    sendCommand();
  }

  function stop() {
    throttlePointerId = null;
    steerPointerId = null;
    throttle = 0;
    steer = 0;
    throttleStick.style.top = '50%';
    steerStick.style.left = '50%';
    displayControl();
    sendCommand(true);
  }

  throttlePad.addEventListener('pointerdown', event => {
    event.preventDefault();
    throttlePointerId = event.pointerId;
    throttlePad.setPointerCapture(throttlePointerId);
    updateThrottle(event);
  });
  throttlePad.addEventListener('pointermove', event => {
    if (event.pointerId === throttlePointerId) {
      event.preventDefault();
      updateThrottle(event);
    }
  });
  steerPad.addEventListener('pointerdown', event => {
    event.preventDefault();
    steerPointerId = event.pointerId;
    steerPad.setPointerCapture(steerPointerId);
    updateSteer(event);
  });
  steerPad.addEventListener('pointermove', event => {
    if (event.pointerId === steerPointerId) {
      event.preventDefault();
      updateSteer(event);
    }
  });
  ['pointerup', 'pointercancel', 'lostpointercapture'].forEach(type => {
    throttlePad.addEventListener(type, event => {
      if (event.pointerId === throttlePointerId) {
        throttlePointerId = null;
        throttle = 0;
        throttleStick.style.top = '50%';
        displayControl();
        sendCommand(true);
      }
    });
    steerPad.addEventListener(type, event => {
      if (event.pointerId === steerPointerId) {
        steerPointerId = null;
        steer = 0;
        steerStick.style.left = '50%';
        displayControl();
        sendCommand(true);
      }
    });
  });
  document.getElementById('stop').addEventListener('click', stop);
  window.addEventListener('blur', stop);
  window.addEventListener('pagehide', stop);
  setInterval(() => {
    sendCommand(true);
  }, 30);
</script>
</body>
</html>
)rawliteral";

void stopCar()
{
  currentThrottle = 0;
  currentSteer = 0;
}

void handleRoot()
{
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", CONTROL_PAGE);
}

void handleControl()
{
  if (!server.hasArg("throttle") || !server.hasArg("steer")) {
    server.send(400, "application/json", "{\"error\":\"throttle and steer are required\"}");
    return;
  }

  int throttle = server.arg("throttle").toInt();
  int steer = server.arg("steer").toInt();
  if (throttle < -100 || throttle > 100 || steer < -100 || steer > 100) {
    server.send(400, "application/json", "{\"error\":\"throttle and steer must be between -100 and 100\"}");
    return;
  }

  currentThrottle = throttle;
  currentSteer = steer;
  lastControlReceived = millis();
  server.send(200, "application/json", "{\"status\":\"ok\"}");
}

void handleStatus()
{
  server.send(
    200,
    "application/json",
    "{\"throttle\":" + String(currentThrottle) +
      ",\"steer\":" + String(currentSteer) + "}"
  );
}

void setup()
{
  Serial.begin(115200);
  Wire.begin(sdaPin, sclPin);   //S3: SDA=GPIO8, SCL=GPIO9 (check your board's silkscreen)
  Wire.setClock(100000);
  Serial.printf("I2C bus scan: SDA=GPIO%d SCL=GPIO%d\n", sdaPin, sclPin);
  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    uint8_t result = Wire.endTransmission();
    if (result == 0) Serial.printf("I2C device found at 0x%02X\n", address);
  }
  // ESP32Servo needs an explicit LEDC timer + pulse-width range or attach() silently no-ops on S3.
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);
  // Steering servo is an LD-1501MG: 180° range, datasheet pulse width 500-2500us (1500us = center).
  int servoChannel = myServo.attach(servopin, 500, 2500);
  Serial.printf("Servo attach() channel=%d attached=%d\n", servoChannel, myServo.attached());
  delay(200);
  Serial.println(WireWriteDataArray(MOTOR_TYPE_ADDR,&MotorType,1) ? "MOTOR_TYPE write OK" : "MOTOR_TYPE write FAILED (check I2C wiring)");
  delay(5);
  Serial.println(WireWriteDataArray(MOTOR_ENCODER_POLARITY_ADDR,&MotorEncoderPolarity,1) ? "ENCODER_POLARITY write OK" : "ENCODER_POLARITY write FAILED (check I2C wiring)");
  servo(90);
  Serial.println("Servo centered to 90 at startup");

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  const IPAddress localIp(192, 168, 4, 1);
  const IPAddress gateway(192, 168, 4, 1);
  const IPAddress subnet(255, 255, 255, 0);
  if (!WiFi.softAPConfig(localIp, gateway, subnet)) {
    Serial.println("Failed to configure Wi-Fi access point IP");
  }

  // Fixed channel avoids channel switching; one client is expected and reduces radio contention.
  if (!WiFi.softAP(WIFI_SSID, WIFI_PASSWORD, 6, false, 4)) {
    Serial.println("Failed to start Wi-Fi access point");
  } else {
    Serial.printf("Wi-Fi ready: %s\n", WIFI_SSID);
    Serial.printf("Wi-Fi channel: %d, sleep disabled, TX power maximum\n", WiFi.channel());
    Serial.printf("ESP32 control URL: http://%s\n", WiFi.softAPIP().toString().c_str());
  }

  dnsServer.start(53, "*", WiFi.softAPIP());
  server.on("/", HTTP_GET, handleRoot);
  server.on("/generate_204", HTTP_GET, handleRoot);
  server.on("/hotspot-detect.html", HTTP_GET, handleRoot);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleRoot);
  server.begin();
  Serial.println("HTTP controller started");
}

void loop()
{
  dnsServer.processNextRequest();
  server.handleClient();

  if (lastControlReceived != 0 &&
      millis() - lastControlReceived > COMMAND_TIMEOUT_MS) {
    stopCar();
  }

  static int lastAngle = -1;
  int targetAngle = 90 + (currentSteer * 55 / 100);

  if (targetAngle != lastAngle) {
    servo(targetAngle);
    lastAngle = targetAngle;
    Serial.printf("Servo: %d° (us=%d)\n", targetAngle, myServo.readMicroseconds());
  }

  if (millis() - lastSpeedSend >= 20) {
    int baseSpeed = currentThrottle * MAX_MOTOR_SPEED / 100;
    // Motor mounting orientation is inverted, so reverse the command for the whole drivetrain.
    int8_t motorCmd[4] = {
      static_cast<int8_t>(-baseSpeed),
      static_cast<int8_t>(-baseSpeed),
      static_cast<int8_t>(baseSpeed),
      static_cast<int8_t>(-baseSpeed)
    };
    WireWriteDataArray(MOTOR_FIXED_SPEED_ADDR, (uint8_t*)motorCmd, 4);
    lastSpeedSend = millis();
  }
}

