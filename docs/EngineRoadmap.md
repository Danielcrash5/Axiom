# Axiom – Engine-Roadmap

Ziel ist eine modulare C++-Engine mit einem durchgängigen Weg vom Editor zum eigenständig startbaren Spiel. Die erste Auslieferung soll ein kleines 2D-Spiel sein. Der Sammelmodus dient als erster Integrationstest. Die folgenden Meilensteine priorisieren Arbeiten nach ihren Abhängigkeiten. Größere Erweiterungen bleiben als eigene Vorhaben sichtbar.

## 1. Grundlagen stabilisieren

- ECS und Renderer über repräsentative Szenen testen, darunter mehrere Entitäten, Kameras, Kreise und Quads.
- RenderGraph, Ressourcenlebensdauer und Fenstergrößenänderungen prüfen. Insbesondere das Verhalten bei schnellem Resize ausgedockter Fenster unter Vulkan validieren.
- Reflection, Inspector-Attribute und Luau-/C++-Skripte mit Tests für Registrierung und Lebenszyklus absichern.

**Fertig, wenn** die Testszene reproduzierbar läuft und die automatisierten Basistests erfolgreich sind. Offene Grafikfehler sind dokumentiert und reproduzierbar.

## 2. Szenen und Assets

- Stabile UUIDs für Entitäten beim Speichern, Laden und Nachschlagen verwenden.
- Szenen und referenzierte Assets über das VFS laden. Fehler mit nachvollziehbarem Dateipfad melden.
- Prefab-Instanzen, Overrides und Neuladen implementieren und testen.

**Fertig, wenn** eine Szene mit mehreren Entitäten und Prefab-Instanzen gespeichert, erneut geladen und mit erhaltenen Referenzen bearbeitet werden kann.

## 3. Editor als Arbeitsumgebung

- Hierarchy, Inspector und Asset-Browser an die Szenen- und Asset-APIs anbinden.
- Entitäten und Komponenten bearbeiten, Transform-Gizmos sowie Undo/Redo ergänzen.
- Play/Stop mit getrenntem Laufzeitzustand umsetzen. Tool-Skripte erhalten bei Bedarf einen eigenen Luau-State.

**Fertig, wenn** eine Szene im Editor erstellt, gespeichert, abgespielt und nach Stop unverändert weiterbearbeitet werden kann.

## 4. 2D-Spielbetrieb

- Box2D mit Physik-Welt, Körpern, Kollidern, Ereignissen und Transform-Synchronisierung integrieren.
- Sprites, Texturen, Materialverwaltung und Batching für typische 2D-Szenen vervollständigen.
- Eingabe für Bewegung und Sprung nutzen. Den Sammelmodus um Plattformen, Ziele und Neustart erweitern.
- Audioausgabe mit miniaudio sowie einfache Soundquellen und Lautstärkeregelung ergänzen. Ein eigenes Laufzeit-UI für HUD und Menüs entwickeln.

**Fertig, wenn** eine kleine spielbare Szene Kollisionen, Audio und einen sichtbaren Spielstand nutzt.

## 5. Skripte und Module vervollständigen

- Die bestehende Reflection-Registry als gemeinsame Grundlage für Inspector, Skripte und Module verwenden.
- Luau- und C++-Skriptlebenszyklus sowie VFS-Laden in einer Spielszene testen.
- Modul-API mit klarer Zuständigkeit für Registrierung, Handles und Entladen festigen. Zustandserhaltung beim Neuladen, Schema-Migration und Luau-Bindings für Plugin-Typen prüfen und ergänzen.

**Fertig, wenn** ein Modul Komponenten registrieren kann und ein Skript sie über die Entity-Komponenten-API verwendet. Laden und Entladen werden getestet.

## 6. Erstes Spiel ausliefern

- Build- und Paketierungsweg für eine eigenständige Laufzeit schaffen.
- Szenen, Skripte, Shader, Texturen und Audio mit ihren Referenzen paketieren.
- Ein kleines Spiel mit Startmenü, mindestens einem Level, Ziel und Neustart fertigstellen.

**Fertig, wenn** das Paket außerhalb des Editors aus einem sauberen Verzeichnis startet und ohne Entwicklungsdateien spielbar ist.

## 7. Weitere Engine-Ziele

- **3D:** Mesh-Rendering, Beleuchtung und Materialpipeline ausbauen. Jolt für 3D-Physik prüfen und integrieren.
- **Netzwerk:** Client/Server-Betrieb mit Replikation planen und zunächst mit einer kleinen kooperativen Szene testen.
- **Plattformen:** Linux, Web, Android und VR nach Bedarf bewerten. Plattformabhängigkeiten und Build-Aufwand vor der Umsetzung erfassen.
- **Parallelisierung:** WorkerPool zunächst für Asset-Laden nutzen. Weitere Jobs und parallele Renderer- oder ECS-Arbeit anhand von Messungen planen.

Die Detailaufgaben bleiben im [Arbeitsplan](PLAN.md). Technische Grundlagen sind in [Reflection](Reflection.md), [Scripting](Scripting.md), [Plugins](Plugins.md) und [Rendererdesign](RendererDesign.md) beschrieben.
