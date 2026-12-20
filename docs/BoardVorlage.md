# Axiom – Board-Vorlage

Für die Offline-Nutzung liegt das importierbare [Kanri-Board](kanri/Axiom-Engine.json) bereit. Es enthält 27 vorgeschlagene Karten aus der Engine-Roadmap. Die erste Karte steht unter Bereit, die übrigen im Backlog.

## Import in Kanri

1. Falls nötig [Kanri installieren](https://www.kanriapp.com/download/).
2. In Kanri Import/Export öffnen und unter dem teilweisen Import den Import aus Kanri wählen.
3. Die Datei `docs/kanri/Axiom-Engine.json` auswählen.

Das Board wird als lokale Kopie importiert. Spätere Änderungen in Kanri werden nicht automatisch in diese Datei geschrieben. Für einen aktuellen Stand das einzelne Board aus Kanri exportieren und die Datei bei Bedarf im Repository ersetzen.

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
