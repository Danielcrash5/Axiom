# Axiom

Axiom ist eine in C++ entwickelte Spiele-Engine mit einem Vulkan-Renderer, einem Entity-Component-System auf Basis von flecs und einem integrierten ImGui-Editor. Die Testanwendung dient dazu, Engine-Funktionen und Rendering zu erproben.

## Projektaufbau

| Verzeichnis | Inhalt |
| --- | --- |
| [axiom](axiom/) | Engine-Quellcode, öffentliche Header und Engine-Assets |
| [testbed](testbed/) | Testanwendung und deren Assets |
| [tests](tests/) | Automatisierte Tests mit GoogleTest |
| [docs](docs/) | Architektur, Systemdokumentation und Arbeitsplan |
| [scripts](scripts/) | Hilfsskripte für die Entwicklung |
| [thirdparty](thirdparty/) | Lokal eingebundene Bibliotheken und Versionsangaben |

## Voraussetzungen

Der Build unterstützt derzeit Windows x64. Er benötigt WinLibs mit GCC, CMake ab 3.25, Ninja und das Vulkan SDK. Die WinLibs-Installation muss `gcc`, `g++`, `cmake` und `ninja` bereitstellen. Für das Einrichtungsskript wird außerdem Python benötigt.

Die Bibliotheken unter `thirdparty/` liegen im Repository. Slang ist als vorgefertigte Windows-x64-Bibliothek eingebunden.

## Einrichtung und Build

Den WinLibs-`bin`-Ordner zu `PATH` hinzufügen und anschließend im Projektverzeichnis ausführen

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install-windows-dependencies.ps1
```

Das Skript prüft die Werkzeuge, speichert den WinLibs-Pfad in `AXIOM_WINLIBS_BIN` und installiert bei Bedarf Python und das Vulkan SDK über winget. Danach ein neues Terminal öffnen.

Debug konfigurieren und bauen

```powershell
& "$env:AXIOM_WINLIBS_BIN\cmake.exe" --preset x64-Debug
& "$env:AXIOM_WINLIBS_BIN\cmake.exe" --build --preset x64-Debug-Build
```

Für den Release-Build die Presets `x64-Release` und `x64-Release-Build` verwenden. Die Build-Verzeichnisse liegen unter `out/build/`.

## Testanwendung und Tests

Nach einem Debug-Build die Testanwendung starten

```powershell
.\out\build\x64-Debug\testbed\testbed.exe
```

Die automatisierten Tests mit CTest ausführen

```powershell
& "$env:AXIOM_WINLIBS_BIN\ctest.exe" --test-dir out/build/x64-Debug --output-on-failure
```

## Dokumentation

- [Arbeitsplan](docs/PLAN.md) für offene Aufgaben und die geplante Reihenfolge
- [Engine-Roadmap](docs/EngineRoadmap.md) für Meilensteine und Abschlusskriterien
- [Board-Vorlage](docs/BoardVorlage.md) für die tägliche Aufgabenplanung
- [Rendererdesign](docs/RendererDesign.md) für Architektur und Entwurfsentscheidungen
- [Input-System](docs/InputSystem.md) für Eingaben, Aktionen und Achsen
- [Drittanbieterbibliotheken](thirdparty/VERSIONS.md) für Herkunft, Versionen und Aktualisierung
