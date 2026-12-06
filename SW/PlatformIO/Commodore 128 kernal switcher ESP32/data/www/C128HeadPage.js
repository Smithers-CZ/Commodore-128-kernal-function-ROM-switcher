/* inicializace websocketu*/

var gateway = `ws://${window.location.hostname}/ws`;
var websocket;
// Při načítání stránky inicializovat webový soket
window.addEventListener('load', onload);

function onload(event) {
    initWebSocket();
    }

function Strana() {
    var data = {
        ID: 2
    };

    // Serializace JSON a odeslání
    console.log(data);
    websocket.send(JSON.stringify(data));
    console.log('Pozadavek na nova data');
}

function initWebSocket() {
    console.log('Pokus o otevreni pripojeni WebSocket...');
    websocket = new WebSocket(gateway);
    websocket.onopen = onOpen;
    websocket.onclose = onClose;
    websocket.onmessage = onMessage;
}

// Když je vytvořen websocket, zavolejte funkci Strana2Data().
function onOpen(event) {
    console.log('Spojeni vytvoreno');
    Strana();
   
}

function onClose(event) {
    console.log('Spojeni ukonceno');
    setTimeout(initWebSocket, 2000);
}

// Funkce, která přijímá zprávu z ESP32 s hodnotami
function onMessage(event) {
    console.log(event.data);
    var myObj = JSON.parse(event.data);
         var keys = Object.keys(myObj);
        //console.log('Tesne pred FOR');
        for (var i = 0; i < keys.length; i++) {
            var key = keys[i];
            document.getElementById(key).innerHTML = myObj[key];
        }
    }


function send() {
    var U32 = document.querySelector('input[name="2"]:checked').value;
    var U35 = document.querySelector('input[name="5"]:checked').value;
    var U36 = document.querySelector('input[name="6"]:checked').value;

    var data = {
        ID: 3,
		SELECT_U32: U32,
        SELECT_U35: U35,
        SELECT_U36: U36
        };
    // Serializace JSON a odeslání
    console.log('Posilam nastaveni');
    console.log(data);
    websocket.send(JSON.stringify(data));
}

