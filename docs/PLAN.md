# Axiom – Arbeitsplan

Dieser Plan enthält offene Aufgaben und geplante Erweiterungen. Er unterscheidet den nächsten Arbeitsabschnitt von längerfristigen Vorhaben. Die Reihenfolge und der Umfang der späteren Vorhaben bleiben zur weiteren Abstimmung offen.

Für den Weg zu einem spielbaren Ergebnis siehe [Spiel-Roadmap](GameRoadmap.md).

## Nächste Schritte

1. **Reflection vorbereiten.** Die Grundlage für öffentliche, annotierte Member, Memberzeiger, Basisklassen und die Typ-Registry ist vorhanden. Transform, Quad, Kreis und Kamera sind registrierbar. Siehe [Reflection](Reflection.md).
2. **Lunaris 1.0 einbinden.** Die Bibliothek ist eingebunden. Siehe [Scripting](Scripting.md).
3. **Reflection mit Lunaris verbinden.** Komponentenfelder und Typdeklarationen werden erzeugt. Die Testbed-Demo bearbeitet eine ECS-Komponente aus Luau.
4. **Editor weiterentwickeln.** Der Testbed-Inspector nutzt `InspectorVisible`, `DisplayName` und `Range`. Die wiederverwendbare Skript-Komponente für Luau und C++ ist vorhanden. Für Tool-Scripting einen eigenen Luau-State vorsehen.

### Reflection

- Das Attributsystem mit `ScriptVisible`, `InspectorVisible`, `DisplayName` und `Range` ist vorhanden. Weitere Attribute bei konkretem Bedarf ergänzen.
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
- Die Skript-Komponente für Luau und C++ ist vorhanden. Siehe [Scripting](Scripting.md).
- Die C++-Plugin-Basis unterstützt ECS-Zugriff, reflektierte Felder und automatisches Neuladen mit Zustandserhaltung. Schema-Migration und Luau-Bindings für Plugin-Typen stehen noch aus. Siehe [Plugins](Plugins.md).
- Callbacks pro Plugin-Instanz beziehungsweise Luau-State markieren und vor dem Entladen entfernen. Referenzen auf DLL-Objekte über Handles oder IDs verwalten.

### Editor und Gameplay

- Szenen serialisieren und deserialisieren, Entitäten und Komponenten bearbeiten sowie Play/Stop unterstützen.
- Box2D integrieren mit Physik-Welt, Rigidbody2D, Collider2D, Kollisionsevents und Transform-Synchronisierung.
- Einen vollständigen 2D-Platformer mit Bewegung, Sprungmechanik, Kollisionen, Kameraführung und Audio erstellen.
- miniaudio für die Audio-Geräteanbindung und Ausgabe einsetzen. Mixer, Soundquellen und Wiedergabesteuerung selbst in Axiom implementieren.
- Editor um Asset-Browser, Prefabs, Undo/Redo und Szenenwerkzeuge erweitern.

### Netzwerk und Benutzeroberfläche

- Eine Client/Server-Architektur mit Asio, Entitätssynchronisierung und Basis-Replikation planen. UPnP-Unterstützung ist ebenfalls vorgesehen.
- Ein eigenes UI-System für Spiel-HUD und Menüs entwickeln.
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
