# Axiom – Engine-Roadmap

## Ziel und Ausgangspunkt

Axiom soll eine modulare C++-Engine werden, mit der sich Szenen im Editor bearbeiten und als eigenständiges Spiel ausliefern lassen. Ein kleines 2D-Spiel dient als erster vollständiger Durchlauf. Die Engine bleibt dabei für 3D und weitere Plattformen erweiterbar.

Vorhanden sind unter anderem Vulkan-Rendering, flecs-ECS, ein ImGui-Testbed, Input, Asset- und VFS-Grundlagen, Reflection, Lunaris/Luau und die native Modulbasis. Für diese Bereiche gibt es bereits Tests. Die folgenden Aufgaben unterscheiden bewusst zwischen vorhandener Grundlage, Ausbau und noch zu prüfendem Verhalten. Der [Arbeitsplan](PLAN.md) enthält ältere Detailnotizen, deren Status vor der Umsetzung zu prüfen ist.

## 1. Grundlagen stabilisieren

**Ziel** Eine reproduzierbare Entwicklungsbasis schaffen, damit neue Systeme auf verlässlichen Schnittstellen aufbauen.

- Debug- und Release-Build sowie CTest regelmäßig ausführen. Bestehende Smoke-Tests für Assets, Eingabe, Renderer, Reflection, Skripte und Module als Ausgangspunkt nutzen.
- Eine Testszene mit mehreren Quads, Kreisen und Kameras verwenden. Änderungen im ECS müssen im nächsten Renderdurchlauf sichtbar sein. Layer und Zeichenreihenfolge prüfen.
- Fenstergröße, Minimieren und ausgedockte Editorfenster unter Vulkan manuell durchgehen. Verbleibende Validierungsmeldungen mit reproduzierbaren Schritten festhalten.
- Registrierung, Szenenwechsel und das Entfernen von Komponenten in den vorhandenen Reflection- und Skripttests abdecken.

**Abschluss** Build und automatisierte Tests laufen durch. Für den Grafiktest existieren feste Prüfschritte und dokumentierte offene Fehler.

## 2. Szenen, Identität und Assets

**Ziel** Szenen unabhängig von der laufenden Editor-Sitzung speichern und wiederherstellen.

- Entitäts-UUIDs beim Erstellen vergeben und beim Laden erhalten. Lookup und Referenzen auf UUIDs umstellen. Fehlende und doppelte IDs testen.
- Szenen mit Komponenten und Asset-Referenzen serialisieren. Dateiversion mitführen und bei unbekannten Versionen verständlich reagieren.
- Szenen, Skripte und Assets über das VFS auflösen. Bestehende Asset-Tests um fehlende Dateien und erneutes Laden ergänzen.
- Prefab-Instanzen mit eigener Identität, Verweis auf die Vorlage und lokalen Änderungen abbilden. Beim Neuladen unveränderte Komponenten aktualisieren und Overrides erhalten.
- Einen Rundlauf mit zwei Prefab-Instanzen und einer lokalen Änderung testen.

**Abschluss** Eine Szene lässt sich speichern und laden. Referenzen bleiben gültig und eine geänderte Prefab-Vorlage überschreibt keine lokalen Änderungen.

## 3. Editor

**Ziel** Eine Szene ohne Änderungen am C++-Quellcode gestalten können.

- Hierarchy und Inspector wieder anbinden. Auswahl, Erstellen, Löschen und Hinzufügen von Komponenten unterstützen.
- Vorhandene Reflection-Attribute für Sichtbarkeit, Anzeigenamen und Wertebereiche nutzen. Transform-Bearbeitung mit stabilen Euler-Werten und Gizmos ergänzen.
- Asset-Browser mit VFS und Asset-Metadaten verbinden. Zunächst Navigation und Auswahl von Szenen, Texturen und Skripten unterstützen.
- Änderungen als Befehle abbilden, damit Undo/Redo für Transform, Komponenten und Entitäten möglich ist.
- Play/Stop mit getrenntem Laufzeitzustand umsetzen. Beim Stop die Bearbeitungsszene erhalten.

**Abschluss** Eine Szene kann im Editor erstellt, gespeichert, abgespielt und nach Stop weiterbearbeitet werden. Eine Änderung lässt sich rückgängig machen.

## 4. 2D-Rendering und Physik

**Ziel** Bewegte Spielobjekte mit Kollisionen und passenden Grafiken darstellen.

- Quad- und Kreis-Passes weiterverwenden. Sprite-Komponente, Texturzuordnung und Materialpfad ergänzen. Batching und Zeichenreihenfolge mit überlappenden Sprites prüfen.
- Box2D pro laufender Szene verwalten. Rigidbody- und Collider-Komponenten mit statischen, dynamischen und kinematischen Körpern anbieten.
- Einen festen Physik-Zeitschritt einführen. Festlegen, wann Transform-Daten zur Physik und wann zurück übertragen werden.
- Kollisionsereignisse an ECS und Skripte weitergeben. Erstellen und Entfernen von Körpern während des Spielbetriebs testen.
- Input-Aktionen für Bewegung und Sprung verwenden. Den Sammelmodus um eine Plattform und einen Neustart erweitern.

**Abschluss** Eine Figur bewegt sich durch eine gespeicherte Szene, springt auf Plattformen und sammelt Objekte. Kollisionen funktionieren bei unterschiedlichen Bildraten.

## 5. Skripting und Module

**Ziel** Gameplay in Luau und C++ über dieselben ECS-Konzepte entwickeln.

- Skripte aus dem VFS laden und Start, Update, Stop sowie Fehler beim Szenenwechsel testen.
- Reflection als Quelle für Inspector, Skript-Bindings und Typdeklarationen nutzen. Komponenten über die Entity-API beziehen.
- Modul-Lebenszyklus und Zuständigkeit für registrierte Typen dokumentieren. Bestehendes Neuladen mit Zustandserhaltung durch Tests absichern.
- Für geänderte Komponentenschemata eine Migrationsstrategie festlegen. Luau-Bindings für registrierte Plugin-Typen ergänzen.
- Tool-Scripting erst ergänzen, wenn ein konkreter Editor-Anwendungsfall vorliegt. Dafür einen getrennten Luau-State vorsehen.

**Abschluss** Ein Beispielmodul stellt eine Komponente bereit, ein Luau-Skript liest und ändert sie. Laden, Neuladen und Entladen sind getestet.

## 6. Audio und Spiel-UI

**Ziel** Ein Spiel kann Rückmeldung geben und über Menüs bedient werden.

- miniaudio für Ausgabe und Gerätelebenszyklus integrieren. Soundquellen mit Start, Stop, Lautstärke und Wiederholung anbieten.
- Audio-Assets über das bestehende Asset-System laden. Verhalten bei Szenenwechsel und fehlenden Dateien prüfen.
- Eigenes Laufzeit-UI für Text, Bild und Schaltfläche aufbauen. Layout und Eingabe zunächst für HUD und Startmenü auslegen.
- Den Sammelstand im HUD anzeigen und nach Spielende einen Neustart anbieten.

**Abschluss** Die Testszene spielt beim Sammeln einen Ton ab und zeigt den Fortschritt im HUD. Ein Menü kann die Runde starten.

## 7. Build und Auslieferung

**Ziel** Eine eigenständige Laufzeit aus dem Editor-Projekt erzeugen.

- Eine schlanke Spielanwendung mit Szenenstart, Input, Rendering, Physik und Skripten bereitstellen.
- Ein Build-Profil für das Spiel und eine Asset-Liste definieren. Szenen, Skripte, Shader, Texturen und Audio samt Abhängigkeiten paketieren.
- Das VFS für gepackte Daten verwenden. Einen Release-Build aus einem separaten Verzeichnis starten.
- Fehlende Assets und ungültige Startszene beim Build oder Start verständlich melden.
- Ein kleines 2D-Spiel mit Start, Level, Ziel und Neustart fertigstellen.

**Abschluss** Das Spiel startet außerhalb des Testbeds ohne Zugriff auf die Projektdateien und ist vollständig spielbar.

## 8. Weitere Engine-Ziele

Diese Vorhaben nach Bedarf einzeln planen. Die Reihenfolge hängt vom nächsten Spiel und von gemessenen Engpässen ab.

### 3D

- Vorhandene RenderGraph- und RHI-Grundlagen für Meshes, Tiefentest und Beleuchtung ausbauen.
- Mesh- und Material-Assets sowie Kamera und Sichtbarkeitsprüfung integrieren.
- Jolt für 3D-Physik bewerten und mit ECS-Komponenten sowie Kollisionsevents anbinden.
- Eine kleine 3D-Szene als Integrationstest verwenden.

### Netzwerk

- Für ein kooperatives Spiel zuerst Zuständigkeiten von Server und Clients festlegen.
- Entitätsidentität, Replikation und Eingaben definieren. Verbindungsabbrüche und unterschiedliche Latenzen testen.
- Eine kleine lokale Koop-Szene als ersten Meilenstein nutzen.

### Plattformen und Werkzeuge

- Windows als bestehendes Ziel stabil halten. Linux als nächsten Build-Kandidaten prüfen.
- Für Web, Android und VR jeweils Abhängigkeiten, Grafikpfad und Eingabe separat bewerten.
- Build- und Testanweisungen pro unterstützter Plattform pflegen.

### Leistung und Parallelisierung

- CPU- und GPU-Zeiten in repräsentativen Szenen messen.
- WorkerPool beim Asset-Laden nutzen. Weitere Jobs nur für nachgewiesene Engpässe ergänzen.
- Bei paralleler ECS- oder Render-Verarbeitung Datenzugriffe und Ressourcenlebensdauer explizit festlegen.

## Arbeitsweise

Pro Arbeitspaket ein überprüfbares Ergebnis und passende Tests festlegen. Eine kleine durchgängige Szene nach jedem Meilenstein erneut prüfen. Neue Abhängigkeiten und Architekturentscheidungen in der jeweiligen Systemdokumentation festhalten.

Für die tägliche Arbeit eignet sich ein Board mit GitHub Issues. Die [Board-Vorlage](BoardVorlage.md) enthält Spalten, Felder und erste Karten. Der [Spielplan](GameRoadmap.md) bleibt als ergänzender Integrationstest erhalten.

## Technische Dokumentation

[Reflection](Reflection.md), [Scripting](Scripting.md), [Plugins](Plugins.md), [ECS-Rendering](ECSRendering.md), [Input](InputSystem.md) und [Rendererdesign](RendererDesign.md).
