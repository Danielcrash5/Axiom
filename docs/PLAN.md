# Axiom – Arbeitsplan

Dieser Plan enthält offene Aufgaben und geplante Erweiterungen. Er unterscheidet den nächsten Arbeitsabschnitt von längerfristigen Vorhaben. Die Reihenfolge und der Umfang der späteren Vorhaben bleiben zur weiteren Abstimmung offen.

## Nächste Schritte

1. **Reflection vorbereiten.** Den im Testprojekt erprobten C++26-Reflection-Code (GCC 16.1, P2996 und P3394) in das Hauptprojekt übernehmen. Namen, Annotationen, selektive Freigabe von Membern und Funktionen, Memberzeiger, Basisklassen und Zugriffskontexte berücksichtigen.
2. **Luau-Kernbibliothek entwickeln.** Einen von Axiom unabhängigen Wrapper für State, Table, Function, Userdata, Fehlerbehandlung, Compiler und Bytecode sowie Module erstellen.
3. **Reflection mit Luau verbinden.** Bindings und `.d.luau`-Typdefinitionen aus den Typbeschreibungen erzeugen.
4. **Editor weiterentwickeln.** Für Tool-Scripting einen eigenen Luau-State ohne Threading-Bibliothek vorsehen. Deshalb den Luau-Kern vor dem minimalen Editor bearbeiten.

### Reflection

- Ein Attributsystem über Annotationen ausarbeiten. Annotationen enthalten keine Zeiger, Text wird als `char[N]` als Wert gespeichert.
- Eine Laufzeit-Registry für die zur Compile-Zeit erzeugten Typbeschreibungen entwickeln. Typen beim Laden einer DLL registrieren und vor dem Entladen entfernen. Keine STL-Container über DLL-Grenzen reichen.
- Die Nutzung für Plugins und Mods berücksichtigen. Falls die Sprach-Reflection nicht ausreicht, eine Builder-API nach dem Vorbild von RTTR prüfen.

## Prefabs

- `SceneEntity::prefabInstance` auf `std::optional<PrefabInstanceData>` umstellen und `ToJson` sowie `FromJson` anpassen.
- Einen AddressSanitizer-Test für wiederholte Kopien und Reallokationen von `std::vector<SceneEntity>` ergänzen.
- `SceneManager::InstantiatePrefab` mit der zur flecs-Integration passenden Schnittstelle implementieren.
- `SceneManager::ReloadPrefab` implementieren. Instanzen finden, Daten neu laden und nur Komponenten ohne Override aktualisieren.
- Reload mit zwei Instanzen und einem Override testen.

## Offene Arbeiten und Fehlerbehebung

- UUID-Lookup und Serialisierung ergänzen. `Scene::GetEntityByUUID` fehlt, `IDComponent::ID` wird bisher nicht für Lookup oder Serialisierung verwendet. `UUIDSerialization.h` schreibt bereits 128 Bit und muss eingebunden werden.
- Im Inspector zuletzt bearbeitete Euler-Winkel pro Entity anhand von `IDComponent::ID` speichern, um Winkelsprünge durch die laufende Quaternion-Konvertierung zu vermeiden.
- `Asset.h` und `AssetMetaData.h` bei Bedarf anbinden. Bis dahin bleiben die Dateien bewusst erhalten.
- ImGuizmo über CMake einbinden und linken.
- Multi-Viewport-Verhalten bei minimiertem Hauptfenster testen.
- Die Vulkan-Validierungsmeldung `UNASSIGNED-non-acquired-swapchain-image-used` bei schnellem Resize ausgedockter ImGui-Fenster untersuchen. Die vermutete Ursache im Backend ist ungeklärt.
- Slang-Kompilierung bei Bedarf in eine separate Editor- oder Tool-Bibliothek verschieben.

## Weitere Vorhaben

### Skripting und Module

- `SharedTable` und `SharedTableRegistry` als eigenständige Bibliothek vorsehen.
- Actor, Future und Scheduler nach der Reflection-Integration entwickeln, sobald Bedarf besteht.
- Eine Skript-Komponente für Luau und C++ ergänzen.
- C++-Gameplay- und Plugin-DLLs mit State-Erhaltung neu laden. Nur Werte übertragen. Typ-IDs aus Plugin-Name und Typname ableiten und Kollisionen sowie doppelte Plugin-Namen prüfen.
- Callbacks pro Plugin-Instanz beziehungsweise Luau-State markieren und vor dem Entladen entfernen. Referenzen auf DLL-Objekte über Handles oder IDs verwalten.

### Editor und Gameplay

- Szenen serialisieren und deserialisieren, Entitäten und Komponenten bearbeiten sowie Play/Stop unterstützen.
- Box2D integrieren mit Physik-Welt, Rigidbody2D, Collider2D, Kollisionsevents und Transform-Synchronisierung.
- Einen vollständigen 2D-Platformer mit Bewegung, Sprungmechanik, Kollisionen, Kameraführung und Audio erstellen.
- miniaudio für die Audio-Geräteanbindung und Ausgabe einsetzen. Mixer, Soundquellen und Wiedergabesteuerung selbst in Axiom implementieren.
- Editor um Asset-Browser, Prefabs, Undo/Redo und Szenenwerkzeuge erweitern.

### Netzwerk und Benutzeroberfläche

- Eine Client/Server-Architektur mit Asio, Entitätssynchronisierung und Basis-Replikation planen. UPnP-Unterstützung ist ebenfalls vorgesehen.
- Spiel-HUD und Menüs mit RmlUI ergänzen.
- Einen 2D-Multiplayer-Dungeon-Crawler mit Koop-Gameplay, Gegner-KI und Leveln entwickeln.

### Rendering und 3D

- RenderGraph und Command-List-Ausführung um die noch benötigten Ressourcenabhängigkeiten und Pass-Funktionen erweitern. Siehe [Rendererdesign](RendererDesign.md).
- 3D-Mesh-Rendering, Kamera, Tiefentest und Beleuchtung ausbauen.
- 3D-Physik mit Jolt, Rigidbody3D und Collider3D ergänzen.

### Export und Plattformen

- Dynamische Module und Plugin-Erweiterbarkeit ausbauen.
- Build-Pipeline und Spielpaketierung entwickeln.
- Weitere Plattformziele für Web, Linux, Android und VR prüfen.

### Parallelisierung

Die weitere Parallelisierung bleibt bis zu einem konkreten Bedarf zurückgestellt. Der vorhandene WorkerPool dient vorerst dem asynchronen Laden von Assets.

- Bei Bedarf thread-sichere Command-Buffer und den Umgang mit globalen Renderer-Zuständen prüfen.
- Job-System, Thread-Pool beziehungsweise Fibers und parallele ECS- oder Renderer-Verarbeitung anhand konkreter Anforderungen planen.
