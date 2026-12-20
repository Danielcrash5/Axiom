# Axiom – Board-Vorlage

Empfehlung ist ein GitHub Project für das Axiom-Repository. Issues und Pull Requests lassen sich direkt im Board verfolgen. Die [GitHub-Anleitung](https://docs.github.com/en/issues/planning-and-tracking-with-projects/learning-about-projects/quickstart-for-projects) beschreibt die Einrichtung. Trello ist ebenfalls geeignet, wenn ein unabhängiges, einfaches Kartenboard bevorzugt wird. Links zu Issues und Commits dann auf den Karten pflegen.

## Aufbau

| Spalte | Bedeutung |
| --- | --- |
| Backlog | Ideen und spätere Aufgaben ohne feste Zusage |
| Bereit | Kleine, beschriebene Aufgaben für die nächste Arbeit |
| In Arbeit | Aktuell bearbeitete Aufgaben |
| Prüfung | Implementierung fertig, Tests und Sichtprüfung offen |
| Erledigt | Abschlusskriterien erfüllt und Änderungen übernommen |

Als zusätzliche Felder eignen sich Meilenstein, Bereich und Priorität. Bereiche können Renderer, ECS, Editor, Assets, Scripting, Plugins, Physik und Audio sein. Für Priorität reichen Hoch, Normal und Später. Bei Einzelarbeit möglichst nur eine Karte gleichzeitig in Arbeit halten.

## Karteninhalt

- **Ergebnis** Was funktioniert nach Abschluss?
- **Umfang** Welche Änderungen gehören dazu?
- **Prüfung** Welcher Test oder welche manuelle Prüfung belegt das Ergebnis?
- **Abhängigkeiten** Welche anderen Karten müssen vorher fertig sein?
- **Links** Relevante Dokumentation, Issue und gegebenenfalls Pull Request.

## Erste Karten

Diese Karten sind Vorschläge für das Backlog. Vor dem Verschieben nach Bereit den aktuellen Code prüfen.

### 1. Basistests und Grafikprüfung erfassen

- Debug und Release bauen, CTest ausführen und Ergebnisse festhalten.
- Eine Szene mit mehreren Entitäten und Kameras prüfen.
- Prüfschritte für Resize, Minimieren und ausgedockte Fenster dokumentieren.
- Ergebnis ist eine wiederholbare Prüfliste mit verlinkten offenen Fehlern.

### 2. UUID-Lookup und Szenen-Rundlauf prüfen und vervollständigen

- Vorhandene ID- und Serialisierungspfade prüfen und fehlende Verknüpfungen ergänzen.
- Szene speichern und laden. IDs und Referenzen vergleichen.
- Abhängigkeit ist die Prüfung der Grundlagen aus Karte 1.

### 3. Prefab-Overrides beim Neuladen erhalten

- Zwei Instanzen derselben Vorlage erzeugen und eine lokal ändern.
- Vorlage neu laden und lokale Änderung per Test nachweisen.
- Abhängigkeit ist stabiler Szenen-Rundlauf aus Karte 2.

### 4. Editor-Play/Stop prüfen und vervollständigen

- Bearbeitungsszene und Laufzeitszene trennen.
- Nach Stop prüfen, dass Änderungen aus dem Spielbetrieb die Bearbeitungsszene nicht verändern.
- Vorhandene Hierarchy- und Inspector-Funktionen dabei testen.

### 5. Physik-Grundlage für den Sammelmodus

- Box2D-Lebenszyklus und festen Zeitschritt einplanen.
- Einen dynamischen Körper mit einem statischen Boden kollidieren lassen.
- Synchronisierung und Entfernen der Körper testen.

## Pflege

Die Roadmap beschreibt die Richtung. Das Board enthält die konkreten Aufgaben. Nach einem Meilenstein die nächsten Karten zuschneiden und erledigte Karten abschließen. Für reine Ideen genügt zunächst ein Eintrag im Backlog.
