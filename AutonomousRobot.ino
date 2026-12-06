// Libraries
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>

// OLED parameters
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// DC Motors
int motFwdL = 19;     // Left motor forward command
int motRevL = 18;     // Left motor reverse command
int motFwdR = 25;     // Right motor forward command
int motRevR = 26;     // Right motor reverse command


// Ultrasonic Sensor

int trig = 4;    // Trigger pin
int echo = 13;    // Echo pin
int dist; 
int duration;
int obsFB;        // Obstacle feedback

// Servo Motor
int servoPin = 2;
Servo myServo;

// Wifi Hotspot
const char* ssid = "YOUR_SSID";      //  Set "your" Wi-Fi credentials
const char* password = "YOUR_PASSWORD";

// Web Server
WebServer server(80);

// Control Variables
bool manualMode = true;             // Feedback for Manual Mode (true ---> Auto)
bool motorMoving = false;           // Feedback for running motors
unsigned long lastCommandTime = 0;  // Timestamp of the last received command
bool autoStarted = false;           // Feedback for Autonomous Mode (false ---> Manual)

// HTML Webpage  to make the screen
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
  <title>Robot Control</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; user-select: none; }
    body { background-color: #0b1320; color: #ffffff; display: flex; justify-content: center; padding: 20px; }
    .container { width: 100%; max-width: 420px; display: flex; flex-direction: column; gap: 20px; }
    
    /* Header */
    .header { display: flex; justify-content: space-between; align-items: center; padding: 5px 0; }
    .header h1 { font-size: 20px; font-weight: 700; letter-spacing: 0.5px; }
    .badge-top { background-color: #3a2322; color: #e86c3a; padding: 5px 12px; border-radius: 15px; font-size: 12px; font-weight: 700; border: 1px solid #5c332c; }
    .badge-top.manual { background-color: #163b2a; color: #2ecc71; border-color: #215e42; }

    /* Cards */
    .card { background-color: #172334; border-radius: 14px; padding: 22px 18px; }
    .card-title { font-size: 16px; font-weight: 700; margin-bottom: 20px; letter-spacing: 0.5px; }
    .center-title { text-align: center; }

    /* D-Pad Grid (With Center Mode Icon) */
    .dpad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 14px; align-items: center; justify-items: center; }
    .btn-dir { 
      background-color: #253142; border: none; color: #b0bec5; width: 100%; height: 48px; 
      border-radius: 24px; font-size: 20px; display: flex; align-items: center; justify-content: center; 
      cursor: pointer; transition: background-color 0.1s, transform 0.1s, opacity 0.2s; touch-action: manipulation;
    }
    .btn-dir:active { background-color: #3a4b63; color: #ffffff; transform: scale(0.96); }
    .btn-dir.disabled { opacity: 0.35; cursor: not-allowed; pointer-events: none; }
    
    .up { grid-column: 2; grid-row: 1; }
    .left { grid-column: 1; grid-row: 2; }
    .center { grid-column: 2; grid-row: 2; }
    .right { grid-column: 3; grid-row: 2; }
    .down { grid-column: 2; grid-row: 3; }

    /* Center Mode Badge */
    .mode-icon {
      width: 48px; height: 48px; border-radius: 50%;
      background-color: #1e2c3f; border: 1px solid #2e4057;
      font-size: 24px; display: flex; align-items: center; justify-content: center;
      transition: transform 0.2s, border-color 0.2s;
    }
    .mode-icon.auto { border-color: #e86c3a; }

    /* Mode Toggle Button */
    .btn-mode { 
      background-color: #128c46; color: #ffffff; border: none; width: 100%; padding: 15px; 
      border-radius: 10px; font-size: 15px; font-weight: 700; display: flex; align-items: center; 
      justify-content: center; gap: 10px; cursor: pointer; letter-spacing: 0.5px;
    }
    .btn-mode.auto-active { background-color: #d35400; }

    /* Status Rows */
    .status-row { display: flex; justify-content: space-between; align-items: center; padding: 10px 0; font-size: 15px; }
    .status-label { color: #8c9ba5; }
    .status-val { font-weight: 700; }
    .pill { background-color: #263242; color: #cfd8dc; padding: 4px 12px; border-radius: 12px; font-size: 12px; font-weight: 700; }
    .pill-conn { background-color: #3a2322; color: #e86c3a; padding: 4px 12px; border-radius: 12px; font-size: 12px; font-weight: 600; }
    .pill-conn.online { background-color: #163b2a; color: #2ecc71; }
  </style>
</head>
<body>
  <div class="container">
    <div class="header">
      <h1>ROBOT CONTROL</h1>
      <div id="top-badge" class="badge-top manual">MANUAL MODE</div>
    </div>

    <div class="card">
      <div class="card-title center-title">MOVEMENT CONTROL</div>
      <div class="dpad">
        <button class="btn-dir up" 
          onmousedown="move('forward')" onmouseup="stop()" onmouseleave="stop()" 
          ontouchstart="move('forward'); event.preventDefault();" ontouchend="stop()" ontouchcancel="stop()">&#8593;</button>
        <button class="btn-dir left" 
          onmousedown="move('left')" onmouseup="stop()" onmouseleave="stop()" 
          ontouchstart="move('left'); event.preventDefault();" ontouchend="stop()" ontouchcancel="stop()">&#8592;</button>
        
        <div id="center-icon" class="mode-icon center">&#127918;</div>
        
        <button class="btn-dir right" 
          onmousedown="move('right')" onmouseup="stop()" onmouseleave="stop()" 
          ontouchstart="move('right'); event.preventDefault();" ontouchend="stop()" ontouchcancel="stop()">&#8594;</button>
        <button class="btn-dir down" 
          onmousedown="move('reverse')" onmouseup="stop()" onmouseleave="stop()" 
          ontouchstart="move('reverse'); event.preventDefault();" ontouchend="stop()" ontouchcancel="stop()">&#8595;</button>
      </div>
    </div>

    <button id="mode-btn" class="btn-mode auto-active" onclick="toggleMode()">
      <span id="mode-btn-icon">&#129302;</span> <span id="mode-btn-text">SWITCH TO AUTO</span>
    </button>

    <div class="card">
      <div class="card-title">ROBOT STATUS</div>
      <div class="status-row">
        <span class="status-label">Mode</span>
        <span id="status-mode" class="status-val">MANUAL</span>
      </div>
      <div class="status-row">
        <span class="status-label">Movement</span>
        <span id="status-move" class="pill">STOPPED</span>
      </div>
      <div class="status-row">
        <span class="status-label">Connection</span>
        <span id="status-conn" class="pill-conn online">Connected</span>
      </div>
    </div>
  </div>

  <script>
    let isManual = true;
    let isMoving = false;

    function sendCmd(url) {
      fetch(url + (url.includes('?') ? '&' : '?') + 't=' + Date.now())
        .then(res => {
          const conn = document.getElementById('status-conn');
          if (res.ok) {
            conn.innerText = 'Connected';
            conn.classList.add('online');
          }
        })
        .catch(() => {
          const conn = document.getElementById('status-conn');
          conn.innerText = 'Disconnected';
          conn.classList.remove('online');
        });
    }

    function move(dir) {
      if (!isManual) return;
      isMoving = true;
      document.getElementById('status-move').innerText = dir.toUpperCase();
      sendCmd('/move?dir=' + dir);
    }

    function stop() {
      if (!isManual || !isMoving) return;
      isMoving = false;
      document.getElementById('status-move').innerText = 'STOPPED';
      sendCmd('/stop');
    }

    function toggleMode() {
      isManual = !isManual;
      isMoving = false;

      const topBadge = document.getElementById('top-badge');
      const modeBtn = document.getElementById('mode-btn');
      const modeBtnIcon = document.getElementById('mode-btn-icon');
      const modeBtnText = document.getElementById('mode-btn-text');
      const statusMode = document.getElementById('status-mode');
      const centerIcon = document.getElementById('center-icon');
      const dirBtns = document.querySelectorAll('.btn-dir');

      if (isManual) {
        topBadge.innerText = 'MANUAL MODE';
        topBadge.classList.add('manual');
        modeBtnIcon.innerHTML = '&#129302;';
        modeBtnText.innerText = 'SWITCH TO AUTO';
        modeBtn.classList.add('auto-active');
        statusMode.innerText = 'MANUAL';
        document.getElementById('status-move').innerText = 'STOPPED';
        
        // Show controller emoji in center & enable arrows
        centerIcon.innerHTML = '&#127918;';
        centerIcon.classList.remove('auto');
        dirBtns.forEach(btn => btn.classList.remove('disabled'));
        
        sendCmd('/mode?set=manual');
      } else {
        topBadge.innerText = 'AUTO MODE';
        topBadge.classList.remove('manual');
        modeBtnIcon.innerHTML = '&#127918;';
        modeBtnText.innerText = 'MANUAL MODE';
        modeBtn.classList.remove('auto-active');
        statusMode.innerText = 'AUTONOMOUS';
        document.getElementById('status-move').innerText = 'RUNNING';
        
        // Show robot emoji in center & disable arrows
        centerIcon.innerHTML = '&#129302;';
        centerIcon.classList.add('auto');
        dirBtns.forEach(btn => btn.classList.add('disabled'));
        
        sendCmd('/mode?set=auto');
      }
    }
  </script>
</body>
</html>
)rawliteral";

// Non-blocking delay that keeps Wi-Fi active and stops motors immediately if mode changes
void smartDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    server.handleClient();
    if (manualMode || !autoStarted) {
      robotStop();
      return; // Immediately abort delay if STOP or MANUAL is pressed
    }
    delay(5);
  }
}

//  Function for the unltrasonic sensor
int distUltraSonicSensor()
{
  digitalWrite(trig, LOW);
  delayMicroseconds(2);

  digitalWrite(trig, HIGH);
  delayMicroseconds(10);

  digitalWrite(trig, LOW);

  duration = pulseIn(echo, HIGH);
  dist = duration * 0.034/2;

  if (duration == 0)
  {
    return 100;
  }
  else 
  {
    return dist;
  }
}

//  OLED Display to show obstacle distance at the front
void showObstacle_Oled(int d_oled){

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 15);
  display.println("OBSTACLE DETECTED!");

  
  display.setTextSize(2);
  display.setCursor(35, 35);
  display.print(d_oled);
  display.println(" cm");

  display.display();

}

//  OLED Display to show "scanning" while the robot moves forward
void scanning_oled(){
  
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 25);
  display.println("SCANNING!");

  display.display();
}

//  OLED Display for Manual Operation
void showManual_oled(){
  
display.clearDisplay();

display.setTextSize(2);
display.setTextColor(SSD1306_WHITE);

display.setCursor(31, 15);
display.println("MANUAL");

display.setCursor(12, 40);
display.println("OPERATION");

display.display();
}

//  OLED Display to show obstacle distance at the right
void distanceRight_oled(int right_oled){

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(23, 15);
  display.println("RIGHT DISTANCE");

  
  display.setTextSize(2);
  display.setCursor(35, 35);
  display.print(right_oled);
  display.println(" cm");

  display.display();
}

//  OLED Display to show obstacle distance at the left
void distanceLeft_oled(int left_oled){
 
  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(25, 15);
  display.println("LEFT DISTANCE");

  
  display.setTextSize(2);
  display.setCursor(35, 35);
  display.print(left_oled);
  display.println(" cm");

  display.display();
}

//  OLED Display to show the robot is turning right
void turnRight_oled(){
  
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(5, 25);
  display.println("TURN RIGHT");

  // Arrow
  display.drawLine(105, 54, 122, 54, SSD1306_WHITE);  // Shaft
  display.drawLine(122, 54, 116, 49, SSD1306_WHITE);  // Upper head
  display.drawLine(122, 54, 116, 59, SSD1306_WHITE);  // Lower head

  display.display();
}

//  OLED Display to show the robot is turning left
void turnLeft_oled(){
  
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 25);
  display.println("TURN LEFT");

  // Arrow
  display.drawLine(5, 54, 22, 54, SSD1306_WHITE);  // Shaft
  display.drawLine(5, 54, 11, 49, SSD1306_WHITE);  // Upper head
  display.drawLine(5, 54, 11, 59, SSD1306_WHITE);  // Lower head

  display.display();
}

//  Clear the OLED Display
void clear_oled(){
  display.clearDisplay();
  display.display();
}

//  Function to stop the robot
void robotStop()
{
  
  digitalWrite(motFwdL, LOW);
  digitalWrite(motRevL, LOW);
  digitalWrite(motFwdR, LOW);
  digitalWrite(motRevR, LOW);

}

//  Function to move the robot forward
void robotForward()
{
  
  digitalWrite(motFwdL, HIGH);
  digitalWrite(motRevL, LOW);
  digitalWrite(motFwdR, HIGH);
  digitalWrite(motRevR, LOW); 
  
}
  
//  Function to move the robot Reverse
void robotReverse()
{
  
  digitalWrite(motFwdL, LOW);
  digitalWrite(motRevL, HIGH);
  digitalWrite(motFwdR, LOW);
  digitalWrite(motRevR, HIGH);
  
}

//  Function to turn the robot to the left
void robotLeft()
{

  digitalWrite(motFwdL, LOW);
  digitalWrite(motRevL, HIGH);
  digitalWrite(motFwdR, HIGH);
  digitalWrite(motRevR, LOW);

}

//  Function to turn the robot to the right
void robotRight()
{

  digitalWrite(motFwdL, HIGH);
  digitalWrite(motRevL, LOW);
  digitalWrite(motFwdR, LOW);
  digitalWrite(motRevR, HIGH);

}

//  Scanning done by Servo Motor (RIGHT)
int right(){
  myServo.write(0);
  delay(500);
  int d_servoR = distUltraSonicSensor();
  myServo.write(100);
  delay(1000);
  return d_servoR;
}

//  Scanning done by Servo Motor (LEFT)
int left(){
  myServo.write(180);
  delay(500);
  int d_servoL = distUltraSonicSensor();
  myServo.write(100);
  delay(1000);
  return d_servoL;
}

//  Function for Autonomous Operation
void autonomousOperation() {
    int distF = distUltraSonicSensor();  // Front distance
    int obstacle = 15;                  // Minimum obstacle distance

    if (distF >= obstacle || distF == 0) {
        obsFB = 0;
        robotForward();
        scanning_oled();
        smartDelay(60);  // Prevents OLED flickering
    }
    else {
        showObstacle_Oled(distF);
        robotStop();
        smartDelay(200);

        if (manualMode || !autoStarted) return;

        robotReverse();
        smartDelay(500);

        if (manualMode || !autoStarted) return;

        robotStop();
        smartDelay(200);

        if (manualMode || !autoStarted) return;

        obsFB = 1;
        int distR = right();  // Right distance

        if (manualMode || !autoStarted) return;

        distanceRight_oled(distR);
        smartDelay(500);

        if (manualMode || !autoStarted) return;

        int distL = left();  // Left distance

        if (manualMode || !autoStarted) return;

        distanceLeft_oled(distL);
        smartDelay(500);

        if (manualMode || !autoStarted) return;

        if (distR >= distL && obsFB == 1) {
            robotRight();
            turnRight_oled();
            smartDelay(250);
        }
        else {
            robotLeft();
            turnLeft_oled();
            smartDelay(250);
        }

        robotStop();
        smartDelay(200);
    }
}

//  Main HTML control webpage when ESP32's IP address is entered at the URL
void handleRoot() {
    server.send(200, "text/html", index_html);
}

//  Function for Manual operation
void manualOperation() {
    if (!manualMode) {
        robotStop();
        server.send(403, "text/plain", "Manual mode disabled");
        return;
    }

    String direction = server.arg("dir");

    if (direction == "forward") {
        robotForward();
    }
    else if (direction == "reverse") {
        robotReverse();
    }
    else if (direction == "left") {
        robotLeft();
    }
    else if (direction == "right") {
        robotRight();
    }
    else {
        robotStop();
    }

    motorMoving = true;
    lastCommandTime = millis();

    server.send(200, "text/plain", "OK");
}

//  Stops motors and resets servo
void handleStop() {
    autoStarted = false;

    robotStop();
    myServo.write(100);  // Center servo when stopped

    server.send(200, "text/plain", "STOPPED");
}

//  Starts Autonomous Mode
void handleStart() {
    if (manualMode) {
        server.send(403, "text/plain", "Auto mode disabled");
        return;
    }

    autoStarted = true;

    server.send(200, "text/plain", "STARTED");
}

//  Switches between Manual and Auto Modes
void handleMode() {
  robotStop();
  myServo.write(100);

  if (server.hasArg("set")) {
    manualMode = (server.arg("set") == "manual");
  }

  if (manualMode) {
    autoStarted = false;
  } else {
    autoStarted = true;
  }
  server.send(200, "text/plain", "OK");
}


// Setup function
void setup() {
  //  Baud Rate
  Serial.begin(115200);

  //  WiFi Setup
  WiFi.mode(WIFI_AP);

  WiFi.softAP(ssid, password);

  Serial.println("Robot WiFi Started");

  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  //  Website routes
  server.on("/", handleRoot);

  server.on("/move", manualOperation);

  server.on("/stop", handleStop);

  server.on("/mode", handleMode);

  server.begin();

  Serial.println("Web server started");


  //  OLED Display Setup
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
  Serial.println(F("SSD1306 allocation failed"));
  while (true); 
  }
  clear_oled();

  //  Ultrasonic Sensor Setup
  pinMode(echo, INPUT);
  pinMode(trig, OUTPUT);

  //  DC Motors Setup
  pinMode(motFwdL, OUTPUT);
  pinMode(motRevL, OUTPUT);
  pinMode(motFwdR, OUTPUT);
  pinMode(motRevR, OUTPUT);

  //  Servo Motor Setup
  myServo.attach(servoPin);
  myServo.write(100);
}

//  Main program
void loop() {
    server.handleClient();

    if (!manualMode && autoStarted) {
        autonomousOperation();
    }
    else{
      showManual_oled();
    }
}
