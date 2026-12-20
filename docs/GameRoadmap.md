# Vom Testbed zum kleinen 2D-Spiel

1. **Spielkern:** Eine Figur bewegt sich im Raum und sammelt drei Objekte.
   Nach dem letzten Objekt wird die Figur grün. Mit R startet eine neue Runde.
   Im Testbed startet `--collect-demo` diese Variante. Bewegung erfolgt mit WASD.
2. **Level:** Eine kleine Plattformkarte erstellen. Box2D für Boden, Bewegung,
   Sprung und Kollisionen integrieren.
3. **Spielablauf:** Start, Ziel, Neustart und einen zweiten Level ergänzen.
   Ein einfaches HUD zeigt Sammelstand und Erfolg.
4. **Inhalte:** Szenen speichern und laden, Sprites und Audio einbauen.
5. **Auslieferung:** Spiel ohne Testbed starten und Assets mit paketieren.

Der Sammelmodus verwendet vorerst einfache Positionsabstände. Die spätere
Plattformbewegung erhält eigene Physik und Kollisionsregeln.
