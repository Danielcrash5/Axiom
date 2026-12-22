# Input-System

Das Input-System verarbeitet SDL3-Ereignisse einmal pro Frame. Gameplay fragt
anschließend den gerouteten Zustand über `InputSystem` ab. Der EventBus liefert
diskrete Änderungen während `InputSystem::update()`.

## Aktionen und Achsen

```cpp
auto context = std::make_shared<axiom::InputContext>("Gameplay");
auto &bindings = context->getActionMap();
bindings.bindButton("Jump", {axiom::InputSource::keyboard, axiom::key::space});
bindings.bindButton("Jump", {axiom::InputSource::gamepad, axiom::gamepad::a});
bindings.bindAxis("MoveX", {{axiom::InputSource::keyboard, axiom::key::d}});
bindings.bindAxis("MoveX", {{axiom::InputSource::keyboard, axiom::key::a}, -1.0f});
bindings.bindAxis("MoveY", {{axiom::InputSource::keyboard, axiom::key::w}});
bindings.bindAxis("MoveY", {{axiom::InputSource::keyboard, axiom::key::s}, -1.0f});
bindings.bindAxis2D("Move", "MoveX", "MoveY");
bindings.bindAxis("Throttle", {{axiom::InputSource::joystick, 0, std::nullopt, true},
                              1.0f, 0.1f});
getInputSystem().registerContext(context);
getInputSystem().pushContext("Gameplay");
```

```cpp
const auto &input = getInputSystem();
if (input.wasActionPressed("Jump")) {
    // Sprung starten
}
const glm::vec2 movement = input.getAxis2D("Move");
const float throttle = input.getAxis("Throttle");
```

`isActionPressed` liefert den aktuellen Zustand. `wasActionPressed` und
`wasActionReleased` merken sich alle Übergänge im Frame. Beide können für
denselben Frame wahr sein. Achsen summieren ihre Bindings. Joystick-Achsen
liegen in [-1, 1], Gamepad-Trigger in [0, 1]. Mausachsen sind Frame-Deltas und
können außerhalb dieses Bereichs liegen. Eine fehlende Geräte-ID wählt alle
Geräte dieser Quelle. Für Gamepads und Joysticks werden SDL-Codes verwendet.
Ein Joystick-Hat verwendet `hatIndex * 256 + SDL_HAT_*` als Code.

Der oberste Kontext ist aktiv. Mit `pushContext` und `popContext` lassen sich
Menüs und Spielmodi wechseln. Änderungen werden beim nächsten Update
ausgewertet.

## Events

```cpp
const auto subscription = getEventBus().subscribe<axiom::ActionPressedEvent>(
    [](axiom::ActionPressedEvent &event) {
        if (event.action == "Jump") {
            // Auf den Sprung reagieren
        }
        return false;
    });
// Beim Abbau des Empfängers abmelden.
getEventBus().unsubscribe<axiom::ActionPressedEvent>(subscription);
```

Weitere Ereignisse sind `ActionReleasedEvent`, `KeyPressedEvent`,
`KeyReleasedEvent`, `MouseButtonPressedEvent`, `MouseButtonReleasedEvent`,
`TextInputEvent`, die vier Touch-Ereignisse und
`InputDeviceConnectedEvent` / `InputDeviceDisconnectedEvent`. Geräteereignisse
werden beim Öffnen und Schließen veröffentlicht. Text enthält UTF-8. SDL muss
für das betreffende Fenster Texteingabe aktiviert haben.

## ImGui und Kamera

Die Anwendung übernimmt ImGuis Capture-Flags automatisch vor dem
Eingabe-Update. Bei aktivem Capture werden die entsprechenden Gameplay-Werte
neutralisiert. Währenddessen gehaltene Tasten werden bis zum Loslassen
gesperrt. Aktive Touch-Kontakte werden abgebrochen. Die UI erhält weiterhin
die nativen SDL-Ereignisse.

Der Testbed-Kameracode verwendet den gerouteten Zustand. Direkte SDL-Abfragen
umgehen diese Verarbeitung. Auch die ältere `Input`-Polling-API berücksichtigt
Keyboard- und Maus-Capture für die bisherige Geräteabfrage.

Liegt die Szene selbst in einem ImGui-Fenster, kann die Anwendung mit
`setInputCaptureOverride` die Zuständigkeit gezielt festlegen. Dabei müssen
die Capture-Werte für alle Quellen gesetzt werden. Mit `std::nullopt` wird die
automatische Steuerung wiederhergestellt. ImGui bietet kein eigenes
Gamepad-Capture-Flag. Für UI-Navigation kann die Anwendung Gamepad-Capture
explizit setzen.

## Geräte und optionale Funktionen

```cpp
for (auto *device : getInputSystem().getDevices()) {
    if (auto *led = device->getLedDevice(); led && led->supportsRgb()) {
        led->setLedColor(0, 100, 255);
    }
    if (auto *rumble = device->getRumbleDevice()) {
        rumble->rumble(0.5f, 0.8f, std::chrono::milliseconds{250});
    }
}
```

Gerätezeiger gelten bis zur Trennung des Geräts. `getTouchInput` liefert
Controller-Touchpads, `getMotionSensor` Gyroskop und Beschleunigungssensor,
`getForceFeedbackDevice` unterstützt konstante Kraft bei geeigneten
Joystick-Haptikgeräten. Jede Funktion kann fehlen. Rückgabewerte der
Ausgabefunktionen prüfen. SDL und der jeweilige Treiber bestimmen die
tatsächliche Verfügbarkeit.

Die Joystick- und Gamepad-Sichten desselben Controllers können gleichzeitig
erscheinen. Für standardisierte Controller-Belegungen die Gamepad-Sicht
verwenden, für HOTAS und andere frei belegbare Geräte die Joystick-Sicht.
Adaptive Trigger haben eine Erweiterungsschnittstelle. Das SDL-Backend
stellt diese derzeit für kein Gerät bereit. Trigger als Eingabe und
Trigger-Vibration sind separat verfügbar.

Touchscreens liefern mehrere Kontakte mit Geräte- und Finger-ID sowie
fensterrelative, normalisierte Koordinaten und gemeldeten Druck. Die
Koordinaten können außerhalb von [0, 1] liegen. Synthetische Maus- und
Touch-Ereignisse werden im neuen SDL-Backend ausgefiltert. SDL3 ermöglicht
Touch auf Windows und Android, sofern Plattform und Treiber es bereitstellen.
Die Android-Integration und echte Geräte müssen auf den jeweiligen Zielgeräten
geprüft werden.
