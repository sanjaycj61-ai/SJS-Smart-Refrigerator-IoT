#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Preferences.h>
#include <time.h>

// =====================================================
// WIFI
// =====================================================
#include "secrets.h"

// =====================================================
// PINS
// =====================================================
#define DHT_PIN       4

#define IR1_PIN       5
#define IR2_PIN       18
#define IR3_PIN       19

#define MQ2_PIN       34
#define FLAME_PIN     27

#define DOOR_PIN      23

#define LED_PIN       2
#define BUZZER_PIN    25

#define LCD_SDA       21
#define LCD_SCL       22

// =====================================================
// SETTINGS
// =====================================================
#define DHT_TYPE DHT11

#define IR_STABLE_TIME 25UL

#define LCD_PAGE_TIME   2000UL
#define DOOR_ALARM_TIME 120000UL
#define GAS_BUZZER_TIME 5000UL

// =====================================================
// OBJECTS
// =====================================================
DHT dht(DHT_PIN, DHT_TYPE);

WebServer server(80);

LiquidCrystal_I2C lcd(
  0x27,
  16,
  2
);

Preferences preferences;

// =====================================================
// INVENTORY
// =====================================================
String itemName[3] = {
  "",
  "",
  ""
};

volatile int quantity[3] = {
  0,
  0,
  0
};

// true = Loading
// false = Use
bool loadingMode = true;

// =====================================================
// IR STATES
// =====================================================
bool irStableState[3] = {
  false,
  false,
  false
};

bool irLastReading[3] = {
  false,
  false,
  false
};

unsigned long irChangeTime[3] = {
  0,
  0,
  0
};

// =====================================================
// SENSOR VALUES
// =====================================================
float temperature = 0;
float humidity = 0;

bool doorOpen = false;
bool gasDetected = false;
bool flameDetected = false;

// =====================================================
// DOOR
// =====================================================
unsigned long doorOpenTime = 0;

// =====================================================
// GAS
// =====================================================
bool gasPrevious = false;

bool gasAlarmDone = false;

unsigned long gasStartTime = 0;

// =====================================================
// DHT
// =====================================================
unsigned long lastDHTRead = 0;

// =====================================================
// LCD
// =====================================================
unsigned long lastLCDPageChange = 0;

int lcdPage = 0;

String lastLCDLine1 = "";
String lastLCDLine2 = "";

// =====================================================
// WEB PAGE
// =====================================================
const char MAIN_PAGE[] PROGMEM = R"rawliteral(

<!DOCTYPE html>

<html>

<head>

<meta charset="UTF-8">

<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>Smart Fridge</title>

<style>

*{
box-sizing:border-box;
}

body{
margin:0;
font-family:Arial,Helvetica,sans-serif;
background:linear-gradient(135deg,#5b2be0,#8b5cf6);
min-height:100vh;
padding:20px;
color:#222;
}

.container{
max-width:1000px;
margin:auto;
background:#fff;
border-radius:22px;
padding:25px;
box-shadow:0 15px 40px rgba(0,0,0,.2);
}

.header{
text-align:center;
margin-bottom:25px;
}

.header h1{
margin:0;
font-size:32px;
color:#4c1d95;
}

.header p{
margin-top:6px;
color:#666;
}

.stats{
display:grid;
grid-template-columns:repeat(3,1fr);
gap:15px;
margin-bottom:20px;
}

.stat{
background:#f5f3ff;
border-radius:15px;
padding:18px;
text-align:center;
}

.stat-title{
font-size:13px;
color:#777;
margin-bottom:8px;
}

.stat-value{
font-size:22px;
font-weight:bold;
color:#4c1d95;
}

.card{
background:#fafafa;
border-radius:18px;
padding:20px;
margin-bottom:20px;
border:1px solid #eee;
}

.card h2{
margin-top:0;
color:#4c1d95;
font-size:21px;
}

.mode-buttons{
display:flex;
gap:12px;
flex-wrap:wrap;
}

button{
border:none;
padding:12px 18px;
border-radius:10px;
cursor:pointer;
font-weight:bold;
font-size:14px;
}

.loading-btn{
background:#7c3aed;
color:white;
}

.use-btn{
background:#2563eb;
color:white;
}

.reset-btn{
background:#dc2626;
color:white;
}

.save-btn{
background:#16a34a;
color:white;
}

button:hover{
opacity:.85;
}

.mode-status{
margin-top:15px;
padding:12px;
border-radius:10px;
background:#eee;
font-weight:bold;
}

.sensor-grid{
display:grid;
grid-template-columns:repeat(3,1fr);
gap:15px;
}

.sensor{
background:white;
border-radius:14px;
padding:15px;
border:1px solid #ddd;
}

.sensor-title{
color:#777;
font-size:13px;
}

.sensor-value{
font-size:18px;
font-weight:bold;
margin-top:7px;
}

.normal{
color:#16a34a;
}

.alert{
color:#dc2626;
}

.slot-grid{
display:grid;
grid-template-columns:repeat(3,1fr);
gap:15px;
}

.slot{
background:white;
border:1px solid #ddd;
border-radius:15px;
padding:18px;
}

.slot h3{
margin-top:0;
color:#4c1d95;
}

input{
width:100%;
padding:12px;
border:1px solid #ccc;
border-radius:9px;
font-size:15px;
margin-bottom:10px;
}

.quantity{
font-size:28px;
font-weight:bold;
color:#4c1d95;
margin:10px 0;
}

.slot-status{
padding:8px;
border-radius:8px;
background:#f3f4f6;
margin-bottom:12px;
font-weight:bold;
}

.slot-buttons{
display:flex;
flex-direction:column;
gap:8px;
}

.save-all{
margin-top:15px;
width:100%;
background:#16a34a;
color:white;
}

.alert-box{
background:#fff7ed;
border:1px solid #fdba74;
border-radius:12px;
padding:15px;
min-height:50px;
}

.recipe-grid{
display:grid;
grid-template-columns:repeat(3,1fr);
gap:15px;
}

.recipe{
background:#f5f3ff;
padding:15px;
border-radius:12px;
}

.recipe-title{
font-weight:bold;
color:#4c1d95;
margin-bottom:6px;
}

.footer{
text-align:center;
color:#888;
margin-top:20px;
font-size:13px;
}

@media(max-width:700px){

.stats,
.sensor-grid,
.slot-grid,
.recipe-grid{
grid-template-columns:1fr;
}

body{
padding:10px;
}

}

</style>

</head>

<body>

<div class="container">

<div class="header">

<h1>SMART FRIDGE</h1>

<p>Smart Inventory System</p>

</div>


<div class="stats">

<div class="stat">

<div class="stat-title">
SYSTEM
</div>

<div class="stat-value"
id="systemStatus">
ONLINE
</div>

</div>


<div class="stat">

<div class="stat-title">
TOTAL ITEMS
</div>

<div class="stat-value"
id="totalItems">
0
</div>

</div>


<div class="stat">

<div class="stat-title">
FILLED SLOTS
</div>

<div class="stat-value"
id="filledSlots">
0
</div>

</div>

</div>


<!-- MODE -->

<div class="card">

<h2>Fridge Mode</h2>

<div class="mode-buttons">

<button
class="loading-btn"
onclick="setMode('loading')">

LOADING MODE

</button>

<button
class="use-btn"
onclick="setMode('use')">

USE MODE

</button>

</div>

<div class="mode-status">

CURRENT MODE:
<span id="currentMode">
LOADING MODE
</span>

</div>

</div>


<!-- SENSOR -->

<div class="card">

<h2>Sensor Status</h2>

<div class="sensor-grid">


<div class="sensor">

<div class="sensor-title">
TEMPERATURE
</div>

<div class="sensor-value"
id="temperature">
-- C
</div>

</div>


<div class="sensor">

<div class="sensor-title">
HUMIDITY
</div>

<div class="sensor-value"
id="humidity">
-- %
</div>

</div>


<div class="sensor">

<div class="sensor-title">
DOOR
</div>

<div class="sensor-value"
id="door">
CLOSED
</div>

</div>


<div class="sensor">

<div class="sensor-title">
MQ-2
</div>

<div class="sensor-value"
id="gas">
NORMAL
</div>

</div>


<div class="sensor">

<div class="sensor-title">
FLAME
</div>

<div class="sensor-value"
id="flame">
NORMAL
</div>

</div>


<div class="sensor">

<div class="sensor-title">
FRIDGE STATUS
</div>

<div class="sensor-value"
id="fridgeStatus">
NORMAL
</div>

</div>


</div>

</div>


<!-- INVENTORY -->

<div class="card">

<h2>Inventory Slots</h2>

<div class="slot-grid">


<div class="slot">

<h3>Slot 1</h3>

<input
id="name1"
type="text"
placeholder="Enter item name"
>

<div class="quantity">

Quantity:
<span id="qty1">0</span>

</div>

<div class="slot-status"
id="status1">

EMPTY

</div>

<div class="slot-buttons">

<button
class="save-btn"
onclick="saveSingle(1)">

SAVE SLOT 1 NAME

</button>

<button
class="reset-btn"
onclick="resetSlot(1)">

RESET SLOT 1

</button>

</div>

</div>


<div class="slot">

<h3>Slot 2</h3>

<input
id="name2"
type="text"
placeholder="Enter item name"
>

<div class="quantity">

Quantity:
<span id="qty2">0</span>

</div>

<div class="slot-status"
id="status2">

EMPTY

</div>

<div class="slot-buttons">

<button
class="save-btn"
onclick="saveSingle(2)">

SAVE SLOT 2 NAME

</button>

<button
class="reset-btn"
onclick="resetSlot(2)">

RESET SLOT 2

</button>

</div>

</div>


<div class="slot">

<h3>Slot 3</h3>

<input
id="name3"
type="text"
placeholder="Enter item name"
>

<div class="quantity">

Quantity:
<span id="qty3">0</span>

</div>

<div class="slot-status"
id="status3">

EMPTY

</div>

<div class="slot-buttons">

<button
class="save-btn"
onclick="saveSingle(3)">

SAVE SLOT 3 NAME

</button>

<button
class="reset-btn"
onclick="resetSlot(3)">

RESET SLOT 3

</button>

</div>

</div>


</div>


<button
class="save-all"
onclick="saveAll()">

SAVE 3 SLOT NAMES

</button>

</div>


<!-- ALERTS -->

<div class="card">

<h2>Alerts</h2>

<div class="alert-box"
id="alerts">

System Normal

</div>

</div>


<!-- RECIPES -->

<div class="card">

<h2>Recipe Recommendations</h2>

<div class="recipe-grid">


<div class="recipe">

<div class="recipe-title">
Slot 1
</div>

<div id="recipe1">
No recipe
</div>

</div>


<div class="recipe">

<div class="recipe-title">
Slot 2
</div>

<div id="recipe2">
No recipe
</div>

</div>


<div class="recipe">

<div class="recipe-title">
Slot 3
</div>

<div id="recipe3">
No recipe
</div>

</div>


</div>

</div>


<div class="footer">
SJS Labs Smart Fridge
</div>

</div>


<script>

// =====================================================
// MODE
// =====================================================

function setMode(mode){

  // Change display immediately

  document.getElementById(
    "currentMode"
  ).innerText =
    mode === "loading"
    ? "LOADING MODE"
    : "USE MODE";


  // Send to ESP32

  fetch(
    "/setMode?mode=" + mode,
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.text();

  })
  .then(function(){

    updateData();

  });

}


// =====================================================
// SAVE SINGLE
// =====================================================

function saveSingle(slot){

  let name =
    document.getElementById(
      "name" + slot
    ).value;


  fetch(
    "/saveSingle?slot=" +
    slot +
    "&name=" +
    encodeURIComponent(name),
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.text();

  })
  .then(function(){

    alert(
      "Slot " +
      slot +
      " name saved"
    );

  });

}


// =====================================================
// SAVE ALL
// =====================================================

function saveAll(){

  let n1 =
    document.getElementById("name1").value;

  let n2 =
    document.getElementById("name2").value;

  let n3 =
    document.getElementById("name3").value;


  let url =
    "/saveNames?n1=" +
    encodeURIComponent(n1) +
    "&n2=" +
    encodeURIComponent(n2) +
    "&n3=" +
    encodeURIComponent(n3);


  fetch(
    url,
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.text();

  })
  .then(function(){

    alert(
      "All slot names saved"
    );

  });

}


// =====================================================
// RESET SLOT
// =====================================================

function resetSlot(slot){

  if(
    !confirm(
      "Reset Slot " +
      slot +
      "? Name and quantity will be cleared."
    )
  ){

    return;

  }


  fetch(
    "/resetSlot?slot=" + slot,
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.text();

  })
  .then(function(){

    document.getElementById(
      "name" + slot
    ).value = "";


    document.getElementById(
      "qty" + slot
    ).innerText = "0";


    updateData();

  });

}


// =====================================================
// LOAD NAMES
// =====================================================

function loadNames(){

  fetch(
    "/api/names",
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.json();

  })
  .then(function(data){

    document.getElementById(
      "name1"
    ).value = data.name1;


    document.getElementById(
      "name2"
    ).value = data.name2;


    document.getElementById(
      "name3"
    ).value = data.name3;

  });

}


// =====================================================
// UPDATE DATA
// =====================================================

function updateData(){

  fetch(
    "/api/data",
    {
      cache:"no-store"
    }
  )
  .then(function(response){

    return response.json();

  })
  .then(function(data){


    // QUANTITY

    document.getElementById(
      "qty1"
    ).innerText =
      data.qty1;


    document.getElementById(
      "qty2"
    ).innerText =
      data.qty2;


    document.getElementById(
      "qty3"
    ).innerText =
      data.qty3;


    // STATUS

    document.getElementById(
      "status1"
    ).innerText =
      data.status1;


    document.getElementById(
      "status2"
    ).innerText =
      data.status2;


    document.getElementById(
      "status3"
    ).innerText =
      data.status3;


    // TEMPERATURE

    document.getElementById(
      "temperature"
    ).innerText =
      data.temperature.toFixed(1) +
      " C";


    // HUMIDITY

    document.getElementById(
      "humidity"
    ).innerText =
      data.humidity.toFixed(1) +
      " %";


    // DOOR

    let door =
      document.getElementById("door");


    if(data.door){

      door.innerText =
        "OPEN";

      door.className =
        "sensor-value alert";

    }
    else{

      door.innerText =
        "CLOSED";

      door.className =
        "sensor-value normal";

    }


    // GAS

    let gas =
      document.getElementById("gas");


    if(data.gas){

      gas.innerText =
        "SMOKE-GAS";

      gas.className =
        "sensor-value alert";

    }
    else{

      gas.innerText =
        "NORMAL";

      gas.className =
        "sensor-value normal";

    }


    // FLAME

    let flame =
      document.getElementById("flame");


    if(data.flame){

      flame.innerText =
        "FIRE DETECTED";

      flame.className =
        "sensor-value alert";

    }
    else{

      flame.innerText =
        "NORMAL";

      flame.className =
        "sensor-value normal";

    }


    // FRIDGE STATUS

    let fridge =
      document.getElementById(
        "fridgeStatus"
      );


    if(data.alert){

      fridge.innerText =
        "ALERT";

      fridge.className =
        "sensor-value alert";

    }
    else{

      fridge.innerText =
        "NORMAL";

      fridge.className =
        "sensor-value normal";

    }


    // TOTAL

    document.getElementById(
      "totalItems"
    ).innerText =
      data.total;


    // FILLED

    document.getElementById(
      "filledSlots"
    ).innerText =
      data.filled;


    // MODE

    document.getElementById(
      "currentMode"
    ).innerText =
      data.loadingMode
      ? "LOADING MODE"
      : "USE MODE";


    // RECIPES

    document.getElementById(
      "recipe1"
    ).innerText =
      data.recipe1;


    document.getElementById(
      "recipe2"
    ).innerText =
      data.recipe2;


    document.getElementById(
      "recipe3"
    ).innerText =
      data.recipe3;


    // ALERTS

    let alertText = "";


    if(data.flame){

      alertText +=
        "FIRE DETECTED<br>";

    }


    if(data.gas){

      alertText +=
        "SMOKE/GAS DETECTED<br>";

    }


    if(data.doorAlarm){

      alertText +=
        "DOOR OPEN FOR MORE THAN 2 MINUTES<br>";

    }

    else if(data.door){

      alertText +=
        "DOOR IS OPEN<br>";

    }


    if(alertText === ""){

      alertText =
        "System Normal";

    }


    document.getElementById(
      "alerts"
    ).innerHTML =
      alertText;

  })
  .catch(function(){

    // Ignore temporary network errors

  });

}


// =====================================================
// START
// =====================================================

loadNames();

updateData();


// IMPORTANT:
// 500 ms gives good live response
// without flooding ESP32 with HTTP requests.

setInterval(
  updateData,
  500
);

</script>

</body>

</html>

)rawliteral";


// =====================================================
// RECIPE DATABASE
// =====================================================
String getRecipe(String name){

  name.toLowerCase();
  name.trim();


  // VEGETABLES

  if(name=="potato") return "Potato Fry";
  if(name=="sweet potato") return "Sweet Potato Fry";
  if(name=="tomato") return "Tomato Rice";
  if(name=="onion") return "Onion Curry";
  if(name=="red onion") return "Onion Curry";
  if(name=="shallot") return "Shallot Curry";
  if(name=="garlic") return "Garlic Fry";
  if(name=="ginger") return "Ginger Tea";
  if(name=="carrot") return "Carrot Fry";
  if(name=="beetroot") return "Beetroot Fry";
  if(name=="radish") return "Radish Curry";
  if(name=="turnip") return "Turnip Curry";
  if(name=="cucumber") return "Cucumber Salad";
  if(name=="capsicum") return "Capsicum Fry";
  if(name=="bell pepper") return "Capsicum Fry";
  if(name=="green chilli") return "Chilli Fry";
  if(name=="red chilli") return "Chilli Fry";
  if(name=="jalapeno") return "Jalapeno Fry";
  if(name=="brinjal") return "Brinjal Curry";
  if(name=="eggplant") return "Brinjal Curry";
  if(name=="okra") return "Bhindi Fry";
  if(name=="lady finger") return "Bhindi Fry";
  if(name=="bhindi") return "Bhindi Fry";
  if(name=="green beans") return "Beans Curry";
  if(name=="french beans") return "Beans Curry";
  if(name=="beans") return "Beans Curry";
  if(name=="cluster beans") return "Cluster Beans Fry";
  if(name=="broad beans") return "Broad Beans Curry";
  if(name=="lima beans") return "Lima Bean Curry";
  if(name=="green peas") return "Peas Masala";
  if(name=="peas") return "Peas Masala";
  if(name=="corn") return "Corn Masala";
  if(name=="sweet corn") return "Sweet Corn Fry";
  if(name=="baby corn") return "Baby Corn Fry";
  if(name=="cabbage") return "Cabbage Curry";
  if(name=="red cabbage") return "Red Cabbage Stir Fry";
  if(name=="cauliflower") return "Gobi Fry";
  if(name=="broccoli") return "Broccoli Fry";
  if(name=="pumpkin") return "Pumpkin Curry";
  if(name=="bottle gourd") return "Bottle Gourd Curry";
  if(name=="lauki") return "Lauki Curry";
  if(name=="ridge gourd") return "Ridge Gourd Curry";
  if(name=="snake gourd") return "Snake Gourd Curry";
  if(name=="bitter gourd") return "Bitter Gourd Fry";
  if(name=="ash gourd") return "Ash Gourd Curry";
  if(name=="sponge gourd") return "Sponge Gourd Curry";
  if(name=="pointed gourd") return "Parwal Curry";
  if(name=="parwal") return "Parwal Curry";
  if(name=="ivy gourd") return "Tindora Fry";
  if(name=="tindora") return "Tindora Fry";
  if(name=="chow chow") return "Chow Chow Curry";
  if(name=="chayote") return "Chow Chow Curry";
  if(name=="drumstick") return "Drumstick Curry";
  if(name=="raw banana") return "Raw Banana Fry";
  if(name=="raw papaya") return "Raw Papaya Curry";
  if(name=="yam") return "Yam Fry";
  if(name=="elephant foot yam") return "Yam Curry";
  if(name=="taro") return "Taro Fry";
  if(name=="colocasia") return "Taro Fry";
  if(name=="mushroom") return "Mushroom Curry";
  if(name=="zucchini") return "Zucchini Fry";
  if(name=="celery") return "Celery Soup";
  if(name=="leek") return "Leek Soup";
  if(name=="asparagus") return "Asparagus Fry";
  if(name=="artichoke") return "Artichoke Curry";
  if(name=="fennel") return "Fennel Curry";
  if(name=="kohlrabi") return "Kohlrabi Curry";
  if(name=="parsnip") return "Parsnip Fry";
  if(name=="brussels sprouts") return "Brussels Sprouts Fry";
  if(name=="tinda") return "Tinda Curry";
  if(name=="kakdi") return "Kakdi Salad";
  if(name=="lotus root") return "Lotus Root Fry";
  if(name=="raw jackfruit") return "Jackfruit Curry";
  if(name=="green garlic") return "Green Garlic Fry";
  if(name=="bamboo shoots") return "Bamboo Shoot Curry";
  if(name=="water chestnut") return "Water Chestnut Fry";
  if(name=="avarekalu") return "Avarekalu Curry";
  if(name=="double beans") return "Double Bean Curry";
  if(name=="green chickpeas") return "Chana Curry";


  // LEAFY

  if(name=="spinach") return "Palak Curry";
  if(name=="palak") return "Palak Paneer";
  if(name=="fenugreek") return "Methi Curry";
  if(name=="methi") return "Methi Paratha";
  if(name=="coriander") return "Coriander Chutney";
  if(name=="mint") return "Mint Chutney";
  if(name=="curry leaves") return "Curry Leaf Chutney";
  if(name=="amaranth") return "Amaranth Curry";
  if(name=="lettuce") return "Lettuce Salad";
  if(name=="kale") return "Kale Stir Fry";
  if(name=="mustard greens") return "Sarson Saag";
  if(name=="dill leaves") return "Dill Curry";
  if(name=="spring onion") return "Spring Onion Fry";
  if(name=="drumstick leaves") return "Drumstick Leaf Curry";
  if(name=="radish leaves") return "Radish Leaf Curry";
  if(name=="beetroot leaves") return "Beetroot Leaf Curry";
  if(name=="gongura") return "Gongura Curry";
  if(name=="sorrel leaves") return "Sorrel Leaf Curry";
  if(name=="bok choy") return "Bok Choy Stir Fry";
  if(name=="collard greens") return "Collard Greens Curry";
  if(name=="swiss chard") return "Swiss Chard Curry";
  if(name=="watercress") return "Watercress Salad";
  if(name=="banana flower") return "Banana Flower Curry";
  if(name=="banana stem") return "Banana Stem Curry";
  if(name=="colocasia leaves") return "Colocasia Leaf Curry";
  if(name=="moringa pods") return "Moringa Curry";
  if(name=="malabar spinach") return "Malabar Spinach Curry";


  // FRUITS

  if(name=="apple") return "Apple Smoothie";
  if(name=="banana") return "Banana Shake";
  if(name=="mango") return "Mango Shake";
  if(name=="orange") return "Orange Juice";
  if(name=="sweet lime") return "Mosambi Juice";
  if(name=="mosambi") return "Mosambi Juice";
  if(name=="lemon") return "Lemon Juice";
  if(name=="lime") return "Lime Juice";
  if(name=="grapes") return "Grape Juice";
  if(name=="watermelon") return "Watermelon Juice";
  if(name=="muskmelon") return "Muskmelon Juice";
  if(name=="cantaloupe") return "Cantaloupe Juice";
  if(name=="papaya") return "Papaya Smoothie";
  if(name=="pineapple") return "Pineapple Juice";
  if(name=="guava") return "Guava Juice";
  if(name=="pomegranate") return "Pomegranate Juice";
  if(name=="strawberry") return "Strawberry Shake";
  if(name=="blueberry") return "Blueberry Smoothie";
  if(name=="raspberry") return "Raspberry Smoothie";
  if(name=="blackberry") return "Blackberry Smoothie";
  if(name=="cherry") return "Cherry Smoothie";
  if(name=="peach") return "Peach Smoothie";
  if(name=="pear") return "Pear Smoothie";
  if(name=="plum") return "Plum Smoothie";
  if(name=="apricot") return "Apricot Smoothie";
  if(name=="kiwi") return "Kiwi Smoothie";
  if(name=="dragon fruit") return "Dragon Fruit Shake";
  if(name=="avocado") return "Avocado Smoothie";
  if(name=="coconut") return "Coconut Chutney";
  if(name=="custard apple") return "Custard Apple Shake";
  if(name=="chikoo") return "Chikoo Shake";
  if(name=="sapota") return "Sapota Shake";
  if(name=="jackfruit") return "Jackfruit Smoothie";
  if(name=="fig") return "Fig Smoothie";
  if(name=="anjeer") return "Anjeer Shake";
  if(name=="dates") return "Dates Shake";
  if(name=="lychee") return "Lychee Juice";
  if(name=="rambutan") return "Rambutan Juice";
  if(name=="passion fruit") return "Passion Fruit Juice";
  if(name=="star fruit") return "Star Fruit Juice";
  if(name=="carambola") return "Star Fruit Juice";
  if(name=="persimmon") return "Persimmon Smoothie";
  if(name=="cranberry") return "Cranberry Juice";
  if(name=="amla") return "Amla Juice";
  if(name=="gooseberry") return "Amla Juice";
  if(name=="mulberry") return "Mulberry Smoothie";
  if(name=="tamarind") return "Tamarind Chutney";
  if(name=="bael") return "Bael Juice";
  if(name=="wood apple") return "Wood Apple Juice";
  if(name=="pomelo") return "Pomelo Juice";
  if(name=="grapefruit") return "Grapefruit Juice";
  if(name=="mandarin") return "Mandarin Juice";
  if(name=="tangerine") return "Tangerine Juice";


  // GRAINS

  if(name=="rice") return "Vegetable Fried Rice";
  if(name=="basmati rice") return "Jeera Rice";
  if(name=="wheat") return "Wheat Roti";
  if(name=="oats") return "Oats Upma";
  if(name=="rava") return "Rava Upma";
  if(name=="semolina") return "Rava Upma";
  if(name=="poha") return "Poha";
  if(name=="cornflakes") return "Cornflakes Bowl";
  if(name=="quinoa") return "Quinoa Salad";
  if(name=="millet") return "Millet Upma";
  if(name=="ragi") return "Ragi Dosa";


  // PULSES

  if(name=="dal") return "Dal Tadka";
  if(name=="toor dal") return "Toor Dal";
  if(name=="moong dal") return "Moong Dal";
  if(name=="masoor dal") return "Masoor Dal";
  if(name=="chana") return "Chana Masala";
  if(name=="chickpeas") return "Chana Masala";
  if(name=="rajma") return "Rajma Curry";
  if(name=="urad dal") return "Dal Fry";
  if(name=="black gram") return "Dal Fry";
  if(name=="green gram") return "Green Gram Curry";
  if(name=="sprouts") return "Sprouts Salad";


  // DAIRY

  if(name=="milk") return "Milk Shake";
  if(name=="curd") return "Curd Rice";
  if(name=="yogurt") return "Fruit Yogurt";
  if(name=="butter") return "Butter Toast";
  if(name=="cheese") return "Cheese Toast";
  if(name=="paneer") return "Paneer Curry";
  if(name=="cream") return "Cream Pasta";
  if(name=="ghee") return "Ghee Rice";


  // VEGETARIAN PROTEIN

  if(name=="tofu") return "Tofu Fry";
  if(name=="soya") return "Soya Curry";
  if(name=="soya chunks") return "Soya Chunk Curry";
  if(name=="peanuts") return "Peanut Chaat";
  if(name=="almonds") return "Almond Milk";
  if(name=="cashews") return "Cashew Curry";
  if(name=="walnuts") return "Walnut Salad";


  // EGGS

  if(name=="egg") return "Egg Curry";
  if(name=="eggs") return "Egg Curry";


  // CHICKEN

  if(name=="chicken") return "Chicken Curry";
  if(name=="chicken breast") return "Grilled Chicken";
  if(name=="chicken wings") return "Chicken Wings";
  if(name=="chicken sausage") return "Chicken Sausage Fry";
  if(name=="chicken nuggets") return "Chicken Nuggets";


  // MEAT

  if(name=="mutton") return "Mutton Curry";
  if(name=="lamb") return "Lamb Curry";
  if(name=="beef") return "Beef Curry";
  if(name=="pork") return "Pork Curry";
  if(name=="bacon") return "Bacon Fry";
  if(name=="ham") return "Ham Sandwich";


  // FISH

  if(name=="fish") return "Fish Curry";
  if(name=="salmon") return "Grilled Salmon";
  if(name=="tuna") return "Tuna Sandwich";
  if(name=="prawns") return "Prawn Curry";
  if(name=="shrimp") return "Prawn Curry";
  if(name=="crab") return "Crab Curry";
  if(name=="squid") return "Squid Fry";
  if(name=="fish fillet") return "Fish Fry";


  // BAKERY

  if(name=="bread") return "Bread Toast";
  if(name=="brown bread") return "Veg Sandwich";
  if(name=="white bread") return "Bread Toast";
  if(name=="bun") return "Bun Toast";
  if(name=="pav") return "Pav Bhaji";
  if(name=="chapati") return "Chapati Roll";
  if(name=="roti") return "Roti Roll";
  if(name=="paratha") return "Paratha";
  if(name=="naan") return "Naan Roll";
  if(name=="pizza base") return "Vegetable Pizza";


  // PACKAGED

  if(name=="lays") return "Lays - Ready to Eat";
  if(name=="lays chips") return "Lays - Ready to Eat";
  if(name=="kurkure") return "Kurkure - Ready to Eat";
  if(name=="bingo") return "Bingo - Ready to Eat";
  if(name=="uncle chipps") return "Uncle Chipps - Ready";
  if(name=="doritos") return "Doritos - Ready to Eat";
  if(name=="pringles") return "Pringles - Ready to Eat";
  if(name=="chips") return "Chips - Ready to Eat";
  if(name=="potato chips") return "Potato Chips";

  if(name=="biscuits") return "Biscuits - Ready to Eat";
  if(name=="biscuit") return "Biscuit - Ready to Eat";
  if(name=="oreo") return "Oreo - Ready to Eat";
  if(name=="good day") return "Good Day - Ready to Eat";
  if(name=="marie") return "Marie Biscuit - Ready";
  if(name=="parle-g") return "Parle-G - Ready to Eat";
  if(name=="parle g") return "Parle-G - Ready to Eat";
  if(name=="bourbon") return "Bourbon - Ready to Eat";
  if(name=="hide and seek") return "Hide & Seek - Ready";
  if(name=="hide & seek") return "Hide & Seek - Ready";
  if(name=="cookies") return "Cookies - Ready to Eat";
  if(name=="cookie") return "Cookie - Ready to Eat";
  if(name=="namkeen") return "Namkeen - Ready to Eat";
  if(name=="mixture") return "Mixture - Ready to Eat";
  if(name=="popcorn") return "Popcorn";
  if(name=="nachos") return "Nachos - Ready to Eat";


  // CHOCOLATE

  if(name=="chocolate") return "Chocolate - Ready";
  if(name=="dairy milk") return "Dairy Milk - Ready";
  if(name=="kitkat") return "KitKat - Ready to Eat";
  if(name=="5 star") return "5 Star - Ready to Eat";
  if(name=="five star") return "5 Star - Ready to Eat";
  if(name=="perk") return "Perk - Ready to Eat";
  if(name=="munch") return "Munch - Ready to Eat";


  // NOODLES / PASTA

  if(name=="noodles") return "Masala Noodles";
  if(name=="maggi") return "Masala Maggi";
  if(name=="pasta") return "Veg Pasta";
  if(name=="macaroni") return "Macaroni Pasta";


  // FROZEN

  if(name=="frozen peas") return "Peas Masala";
  if(name=="frozen corn") return "Corn Fry";
  if(name=="frozen chicken") return "Chicken Curry";
  if(name=="frozen paratha") return "Paratha";
  if(name=="frozen samosa") return "Samosa";
  if(name=="frozen fries") return "French Fries";
  if(name=="frozen nuggets") return "Chicken Nuggets";
  if(name=="ice cream") return "Ice Cream - Ready";


  // OTHER

  if(name=="jam") return "Jam Toast";
  if(name=="peanut butter") return "Peanut Butter Toast";
  if(name=="honey") return "Honey Toast";
  if(name=="ketchup") return "Ketchup - Ready";
  if(name=="tomato sauce") return "Tomato Sauce - Ready";
  if(name=="mayonnaise") return "Mayonnaise - Ready";
  if(name=="ready meal") return "Ready Meal - Heat";
  if(name=="ready to eat") return "Ready to Eat";


  if(name.length()==0)
    return "No recipe";


  return "Dish using " + name;

}


// =====================================================
// READ IR
// ACTIVE LOW
// =====================================================
bool readIR(int pin){

  return digitalRead(pin) == LOW;

}


// =====================================================
// REARM IR
// =====================================================
void rearmIR(int index){

  int pin;


  if(index == 0){

    pin = IR1_PIN;

  }

  else if(index == 1){

    pin = IR2_PIN;

  }

  else{

    pin = IR3_PIN;

  }


  bool current =
    readIR(pin);


  irStableState[index] =
    current;


  irLastReading[index] =
    current;


  irChangeTime[index] =
    millis();

}


// =====================================================
// REARM ALL IR
// =====================================================
void rearmAllIR(){

  rearmIR(0);
  rearmIR(1);
  rearmIR(2);

}


// =====================================================
// FAST IR PROCESS
// =====================================================
void processIR(int index){

  int pin;


  if(index == 0){

    pin = IR1_PIN;

  }

  else if(index == 1){

    pin = IR2_PIN;

  }

  else{

    pin = IR3_PIN;

  }


  bool current =
    readIR(pin);


  // RAW CHANGE

  if(
    current !=
    irLastReading[index]
  ){

    irLastReading[index] =
      current;

    irChangeTime[index] =
      millis();

  }


  // STABLE CHANGE

  if(
    current !=
    irStableState[index]
  ){

    if(
      millis() -
      irChangeTime[index] >=
      IR_STABLE_TIME
    ){

      bool previous =
        irStableState[index];


      irStableState[index] =
        current;


      // COMPLETE PASSAGE
      //
      // BLOCKED -> CLEAR

      if(
        previous &&
        !current
      ){

        if(loadingMode){

          quantity[index]++;

        }

        else{

          if(quantity[index] > 0){

            quantity[index]--;

          }

        }

      }

    }

  }

}


// =====================================================
// DHT
// =====================================================
void readDHT(){

  unsigned long now =
    millis();


  if(
    now -
    lastDHTRead <
    2000
  ){

    return;

  }


  lastDHTRead =
    now;


  float h =
    dht.readHumidity();


  float t =
    dht.readTemperature();


  if(!isnan(h)){

    humidity =
      h;

  }


  if(!isnan(t)){

    temperature =
      t;

  }

}


// =====================================================
// MQ2
// ACTIVE LOW
// =====================================================
void checkMQ2(){

  bool newGasDetected =
    digitalRead(MQ2_PIN) == LOW;


  // NEW GAS

  if(
    newGasDetected &&
    !gasPrevious
  ){

    gasStartTime =
      millis();

    gasAlarmDone =
      false;

  }


  // GAS CLEARED

  if(!newGasDetected){

    gasAlarmDone =
      false;

  }


  gasPrevious =
    newGasDetected;


  gasDetected =
    newGasDetected;

}


// =====================================================
// DOOR
// CONTACT = OPEN
// =====================================================
void checkDoor(){

  bool newDoorOpen =
    digitalRead(DOOR_PIN) == LOW;


  // OPEN

  if(
    newDoorOpen &&
    !doorOpen
  ){

    doorOpen =
      true;

    doorOpenTime =
      millis();

  }


  // CLOSE

  if(
    !newDoorOpen &&
    doorOpen
  ){

    doorOpen =
      false;

    doorOpenTime =
      0;

  }


  if(doorOpen){

    digitalWrite(
      LED_PIN,
      HIGH
    );

  }

  else{

    digitalWrite(
      LED_PIN,
      LOW
    );

  }

}


// =====================================================
// FLAME
// ACTIVE LOW
// =====================================================
void checkFlame(){

  flameDetected =
    digitalRead(
      FLAME_PIN
    ) == LOW;

}


// =====================================================
// DOOR ALARM
// =====================================================
bool doorAlarmActive(){

  if(!doorOpen)
    return false;


  return (
    millis() -
    doorOpenTime >=
    DOOR_ALARM_TIME
  );

}


// =====================================================
// BUZZER
// =====================================================
void updateBuzzer(){

  // FIRE

  if(flameDetected){

    digitalWrite(
      BUZZER_PIN,
      HIGH
    );

    return;

  }


  // GAS

  if(gasDetected){

    if(
      !gasAlarmDone &&
      millis() -
      gasStartTime <
      GAS_BUZZER_TIME
    ){

      digitalWrite(
        BUZZER_PIN,
        HIGH
      );

    }

    else{

      digitalWrite(
        BUZZER_PIN,
        LOW
      );

      gasAlarmDone =
        true;

    }

    return;

  }


  // DOOR

  if(doorAlarmActive()){

    digitalWrite(
      BUZZER_PIN,
      HIGH
    );

    return;

  }


  // NORMAL

  digitalWrite(
    BUZZER_PIN,
    LOW
  );

}


// =====================================================
// LCD FIT
// =====================================================
String fitLCD(String text){

  if(
    text.length() >
    16
  ){

    return text.substring(
      0,
      16
    );

  }


  while(
    text.length() <
    16
  ){

    text += " ";

  }


  return text;

}


// =====================================================
// LCD SHOW
// =====================================================
void showLCD(
  String line1,
  String line2
){

  line1 =
    fitLCD(line1);

  line2 =
    fitLCD(line2);


  if(
    line1 ==
    lastLCDLine1 &&
    line2 ==
    lastLCDLine2
  ){

    return;

  }


  lcd.setCursor(
    0,
    0
  );

  lcd.print(line1);


  lcd.setCursor(
    0,
    1
  );

  lcd.print(line2);


  lastLCDLine1 =
    line1;

  lastLCDLine2 =
    line2;

}


// =====================================================
// DATE
// =====================================================
String getDate(){

  struct tm timeinfo;


  if(
    !getLocalTime(
      &timeinfo
    )
  ){

    return "--/--/----";

  }


  char buffer[20];


  strftime(
    buffer,
    sizeof(buffer),
    "%d/%m/%Y",
    &timeinfo
  );


  return String(buffer);

}


// =====================================================
// TIME
// =====================================================
String getTime12Hour(){

  struct tm timeinfo;


  if(
    !getLocalTime(
      &timeinfo
    )
  ){

    return "--:--:--";

  }


  char buffer[20];


  strftime(
    buffer,
    sizeof(buffer),
    "%I:%M:%S %p",
    &timeinfo
  );


  return String(buffer);

}


// =====================================================
// LCD UPDATE
// =====================================================
void updateLCD(){

  // FIRE

  if(flameDetected){

    showLCD(
      "FIRE ALERT",
      "CHECK FRIDGE"
    );

    return;

  }


  // GAS

  if(gasDetected){

    showLCD(
      "SMOKE/GAS ALERT",
      "CHECK FRIDGE"
    );

    return;

  }


  // DOOR ALARM

  if(doorAlarmActive()){

    showLCD(
      "DOOR ALERT",
      "CLOSE DOOR"
    );

    return;

  }


  // DOOR OPEN

  if(doorOpen){

    showLCD(
      "DOOR OPEN",
      "PLEASE CLOSE"
    );

    return;

  }


  // NORMAL LCD

  if(
    millis() -
    lastLCDPageChange >=
    LCD_PAGE_TIME
  ){

    lastLCDPageChange =
      millis();


    lcdPage++;


    if(lcdPage > 3){

      lcdPage = 0;

    }

  }


  if(lcdPage == 0){

    showLCD(
      getDate(),
      getTime12Hour()
    );

  }

  else if(lcdPage == 1){

    showLCD(
      "S1 " + itemName[0],
      "QTY: " +
      String(quantity[0])
    );

  }

  else if(lcdPage == 2){

    showLCD(
      "S2 " + itemName[1],
      "QTY: " +
      String(quantity[1])
    );

  }

  else{

    showLCD(
      "S3 " + itemName[2],
      "QTY: " +
      String(quantity[2])
    );

  }

}


// =====================================================
// SAVE NAMES
// =====================================================
void saveNames(){

  preferences.begin(
    "fridge",
    false
  );


  preferences.putString(
    "name1",
    itemName[0]
  );


  preferences.putString(
    "name2",
    itemName[1]
  );


  preferences.putString(
    "name3",
    itemName[2]
  );


  preferences.end();

}


// =====================================================
// LOAD NAMES
// =====================================================
void loadNames(){

  preferences.begin(
    "fridge",
    true
  );


  itemName[0] =
    preferences.getString(
      "name1",
      ""
    );


  itemName[1] =
    preferences.getString(
      "name2",
      ""
    );


  itemName[2] =
    preferences.getString(
      "name3",
      ""
    );


  preferences.end();

}


// =====================================================
// ROOT
// =====================================================
void handleRoot(){

  server.send(
    200,
    "text/html",
    MAIN_PAGE
  );

}


// =====================================================
// DATA API
// =====================================================
void handleData(){

  int total =
    quantity[0] +
    quantity[1] +
    quantity[2];


  int filled = 0;


  for(int i=0;i<3;i++){

    if(quantity[i] > 0){

      filled++;

    }

  }


  bool alert =
    doorOpen ||
    gasDetected ||
    flameDetected;


  String json;

  json.reserve(700);


  json = "{";


  json +=
    "\"qty1\":" +
    String(quantity[0]) +
    ",";


  json +=
    "\"qty2\":" +
    String(quantity[1]) +
    ",";


  json +=
    "\"qty3\":" +
    String(quantity[2]) +
    ",";


  json +=
    "\"status1\":\"" +
    String(
      quantity[0] > 0
      ? "FILLED"
      : "EMPTY"
    ) +
    "\",";


  json +=
    "\"status2\":\"" +
    String(
      quantity[1] > 0
      ? "FILLED"
      : "EMPTY"
    ) +
    "\",";


  json +=
    "\"status3\":\"" +
    String(
      quantity[2] > 0
      ? "FILLED"
      : "EMPTY"
    ) +
    "\",";


  json +=
    "\"temperature\":" +
    String(
      temperature,
      1
    ) +
    ",";


  json +=
    "\"humidity\":" +
    String(
      humidity,
      1
    ) +
    ",";


  json +=
    "\"door\":" +
    String(
      doorOpen
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"doorAlarm\":" +
    String(
      doorAlarmActive()
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"gas\":" +
    String(
      gasDetected
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"flame\":" +
    String(
      flameDetected
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"alert\":" +
    String(
      alert
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"total\":" +
    String(total) +
    ",";


  json +=
    "\"filled\":" +
    String(filled) +
    ",";


  json +=
    "\"loadingMode\":" +
    String(
      loadingMode
      ? "true"
      : "false"
    ) +
    ",";


  json +=
    "\"recipe1\":\"" +
    getRecipe(itemName[0]) +
    "\",";


  json +=
    "\"recipe2\":\"" +
    getRecipe(itemName[1]) +
    "\",";


  json +=
    "\"recipe3\":\"" +
    getRecipe(itemName[2]) +
    "\"";


  json += "}";


  server.send(
    200,
    "application/json",
    json
  );

}


// =====================================================
// NAMES API
// =====================================================
void handleNames(){

  String json;

  json.reserve(200);


  json = "{";


  json +=
    "\"name1\":\"" +
    itemName[0] +
    "\",";


  json +=
    "\"name2\":\"" +
    itemName[1] +
    "\",";


  json +=
    "\"name3\":\"" +
    itemName[2] +
    "\"";


  json += "}";


  server.send(
    200,
    "application/json",
    json
  );

}


// =====================================================
// SAVE ALL NAMES
// =====================================================
void handleSaveNames(){

  if(server.hasArg("n1")){

    itemName[0] =
      server.arg("n1");

  }


  if(server.hasArg("n2")){

    itemName[1] =
      server.arg("n2");

  }


  if(server.hasArg("n3")){

    itemName[2] =
      server.arg("n3");

  }


  saveNames();


  server.send(
    200,
    "text/plain",
    "Names saved"
  );

}


// =====================================================
// SAVE SINGLE
// =====================================================
void handleSaveSingle(){

  if(
    !server.hasArg("slot") ||
    !server.hasArg("name")
  ){

    server.send(
      400,
      "text/plain",
      "Missing arguments"
    );

    return;

  }


  int slot =
    server.arg(
      "slot"
    ).toInt();


  if(
    slot < 1 ||
    slot > 3
  ){

    server.send(
      400,
      "text/plain",
      "Invalid slot"
    );

    return;

  }


  itemName[slot - 1] =
    server.arg("name");


  saveNames();


  server.send(
    200,
    "text/plain",
    "Slot name saved"
  );

}


// =====================================================
// RESET SLOT
// =====================================================
void handleResetSlot(){

  if(
    !server.hasArg("slot")
  ){

    server.send(
      400,
      "text/plain",
      "Missing slot"
    );

    return;

  }


  int slot =
    server.arg(
      "slot"
    ).toInt();


  if(
    slot < 1 ||
    slot > 3
  ){

    server.send(
      400,
      "text/plain",
      "Invalid slot"
    );

    return;

  }


  int index =
    slot - 1;


  // CLEAR NAME

  itemName[index] =
    "";


  // CLEAR QUANTITY

  quantity[index] =
    0;


  // REARM SENSOR

  rearmIR(index);


  // SAVE NAME

  saveNames();


  server.send(
    200,
    "text/plain",
    "Slot reset"
  );

}


// =====================================================
// MODE
// =====================================================
void handleSetMode(){

  if(
    !server.hasArg("mode")
  ){

    server.send(
      400,
      "text/plain",
      "Missing mode"
    );

    return;

  }


  String mode =
    server.arg("mode");


  mode.toLowerCase();


  if(mode == "loading"){

    loadingMode =
      true;

  }

  else if(mode == "use"){

    loadingMode =
      false;

  }

  else{

    server.send(
      400,
      "text/plain",
      "Invalid mode"
    );

    return;

  }


  // Re-arm all sensors

  rearmAllIR();


  server.send(
    200,
    "text/plain",
    loadingMode
    ? "LOADING MODE"
    : "USE MODE"
  );

}


// =====================================================
// SETUP
// =====================================================
void setup(){

  Serial.begin(
    115200
  );


  // IR

  pinMode(
    IR1_PIN,
    INPUT
  );

  pinMode(
    IR2_PIN,
    INPUT
  );

  pinMode(
    IR3_PIN,
    INPUT
  );


  // MQ2

  pinMode(
    MQ2_PIN,
    INPUT
  );


  // FLAME

  pinMode(
    FLAME_PIN,
    INPUT
  );


  // DOOR

  pinMode(
    DOOR_PIN,
    INPUT_PULLUP
  );


  // OUTPUTS

  pinMode(
    LED_PIN,
    OUTPUT
  );

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );


  digitalWrite(
    LED_PIN,
    LOW
  );


  digitalWrite(
    BUZZER_PIN,
    LOW
  );


  // DHT

  dht.begin();


  // LCD

  Wire.begin(
    LCD_SDA,
    LCD_SCL
  );


  lcd.init();

  lcd.backlight();

  lcd.noCursor();

  lcd.noBlink();


  lcd.clear();


  showLCD(
    "SMART FRIDGE",
    "STARTING..."
  );


  delay(1000);


  // NAMES

  loadNames();


  // IR

  rearmAllIR();


  // WIFI

  WiFi.mode(
    WIFI_STA
  );


  WiFi.begin(
    ssid,
    password
  );


  Serial.println();

  Serial.print(
    "Connecting to WiFi"
  );


  unsigned long wifiStart =
    millis();


  while(
    WiFi.status() !=
    WL_CONNECTED &&
    millis() -
    wifiStart < 20000
  ){

    delay(250);

    Serial.print(".");

  }


  Serial.println();


  if(
    WiFi.status() ==
    WL_CONNECTED
  ){

    Serial.println(
      "WiFi CONNECTED"
    );


    Serial.print(
      "IP address: "
    );


    Serial.println(
      WiFi.localIP()
    );

  }

  else{

    Serial.println(
      "WiFi CONNECTION FAILED"
    );

  }


  // TIME

  configTime(
    19800,
    0,
    "pool.ntp.org",
    "time.nist.gov"
  );


  // SERVER

  server.on(
    "/",
    handleRoot
  );


  server.on(
    "/api/data",
    handleData
  );


  server.on(
    "/api/names",
    handleNames
  );


  server.on(
    "/saveNames",
    handleSaveNames
  );


  server.on(
    "/saveSingle",
    handleSaveSingle
  );


  server.on(
    "/resetSlot",
    handleResetSlot
  );


  server.on(
    "/setMode",
    handleSetMode
  );


  server.begin();


  Serial.println(
    "Web server started"
  );

}


// =====================================================
// LOOP
// NO DELAY
// =====================================================
void loop(){

  // WEB SERVER
  server.handleClient();


  // FAST SENSOR PROCESSING

  checkMQ2();

  checkFlame();

  checkDoor();


  // IR MUST RUN CONTINUOUSLY

  processIR(0);

  processIR(1);

  processIR(2);


  // DHT ONLY EVERY 2 SEC

  readDHT();


  // ALARM

  updateBuzzer();


  // LCD

  updateLCD();

}