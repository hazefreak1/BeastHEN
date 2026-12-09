# Beast HEN – Entwicklungsplan

## Ziel

Beast HEN wird ausschließlich für die PS5 entwickelt. Die Oberfläche soll Updates, Medien und ein frei gestaltbares Beast-HEN-Design an einem Ort bündeln. Profile sollen auf der Konsole liegen, damit alle verbundenen WebUI-Browser dasselbe Design verwenden. GPLv3 und die Herkunftshinweise der übernommenen MaxHEN-Komponenten bleiben erhalten.

## Bereits umgesetzt

- Der lokale Build- und Release-Pfad ist auf PS5 beschränkt; der PS4-Release-Workflow wurde entfernt. Der Build erzeugt `BeastHEN.elf`.
- Der Updater prüft Releases des Beast-HEN-Forks. Er lädt den SHA-256-Wert aus `payloads.json`, prüft Hash und ELF-Kopf und legt eine gültige Datei im Staging-Bereich ab.
- Das WebUI kann beim Öffnen automatisch nach einer neuen Beast-HEN-Version suchen und sie nach erfolgreicher Prüfung vormerken. Das automatische Anwenden mit Neustart bleibt eine bewusste Aktion.
- Die Theme-Auswahl wurde um einen Editor ergänzt: Farben, Schrift, Hintergrundstil, Dichte, Rundungen, UI-Skalierung und Inhaltsbreite lassen sich konfigurieren. Profile können gespeichert, importiert, exportiert und gelöscht werden; „Save as new theme“ kann auch eine angepasste Kopie anlegen.
- Die WebUI legt Theme-Profile und die aktive Auswahl auf der Konsole ab. Weitere Browser, die dieselbe PS5-WebUI öffnen, können diese Einstellungen übernehmen.
- Die native ShellUI hat einen Theme Manager. Er listet gespeicherte WebUI-Profile und übernimmt deren Farben für das Beast-HEN-Performance-Overlay; die Sony-Systemoberfläche wird nicht verändert.
- `kraken-mount.elf` wird im internen Payload-Ordner standardmäßig nach dem Beast-HEN-Start geladen und vor anderen User-Payload-Autostarts eingeordnet. Für USB-Kopien muss Autostart eingeschaltet werden; der Toolbox-Schalter kann den internen Standard dauerhaft deaktivieren.
- Der Performance-Modus bündelt HFR/VRR, 120-Hz-Ausgabe und die dynamische Lüfterkurve. Voraussetzung sind kompatible Hardware, ein erfolgreicher HEN-Patch und eine unterstützte Lüfterregelung.

## Bekannte Grenzen

- Die automatische Update-Prüfung läuft beim Öffnen der WebUI und die Voreinstellung wird pro Browser gespeichert. Sie arbeitet nicht im Hintergrund, wenn die WebUI geschlossen ist.
- Der Update-Hash kommt über HTTPS aus demselben GitHub-Release. Eine kryptografische Manifest-Signatur, zusätzliche Payload-Kataloge, Firmware-Kompatibilitätsregeln und Rollback fehlen noch. Der aktuelle automatische Download aktualisiert Beast HEN selbst; er verwaltet noch keine beliebigen Fremd-Payloads.
- Theme-Profile beeinflussen die Farbpalette des HEN-Overlays. Farben der übrigen nativen Sony-Systemseiten können nicht durch diesen Manager geändert werden.
- kstuff-ng wird nicht eingebettet oder von Beast HEN gestartet. Es muss vor Beast HEN geladen sein; der Bootstrapper erkennt aktive kstuff-Funktionalität, prüft aber keine konkrete kstuff-ng-Version. Kraken Mount wird anschließend durch den vorhandenen ELF-Loader gestartet.
- Captures und Remote-Musik sind bereits vorhanden. Videos lassen sich in der WebUI auf dem verbundenen Browser abspielen. Die Wiedergabe über einen nativen PS5-TV-Mediapfad fehlt noch.
- Interne Namen und Datenpfade aus MaxHEN bleiben teilweise erhalten, damit bestehende Konfigurations- und Nutzerdaten nicht unbemerkt verloren gehen.

## Nächste Schritte

1. Update-Katalog um Signaturprüfung, Firmware-Metadaten, explizite Payload-Abos, sicheren Austausch und Rückfall auf die letzte Version erweitern.
2. Medienbereich für Fotos, Captures, Musik und Videos vereinheitlichen. Als erste Quellen dienen PS5-Captures und Dateien aus dem vorhandenen Dateibrowser; USB-/Netzwerkquellen können danach folgen.
3. Einen unterstützten Weg für native Videowiedergabe auf dem PS5-Fernseher umsetzen. Browser-Wiedergabe auf Handy/PC und TV-Ausgabe werden als getrennte Ziele behandelt.
4. Nutzerdaten, Übersetzungen, Release-Namen und Dokumentation vollständig auf Beast HEN umstellen, ohne Legacy-Pfade voreilig zu löschen.

## Abnahmekriterien

- CI und Release veröffentlichen ausschließlich den PS5-Build `BeastHEN.elf`.
- Ungültige, unvollständige oder abweichende ELF-Downloads werden nicht gestaged.
- Ein gespeichertes Theme bleibt nach erneutem Öffnen der WebUI und in weiteren Browsern derselben PS5 verfügbar.
- Die native ShellUI listet gespeicherte WebUI-Profile und übernimmt die gewählte Palette auf das Beast-HEN-Overlay.
- Der Nutzer kann ein Profil visuell anpassen und als JSON sichern oder wieder importieren.
- Video kann später sowohl im WebUI-Browser als auch über einen stabilen PS5-TV-Wiedergabepfad gestartet werden.
