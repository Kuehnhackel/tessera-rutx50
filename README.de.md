# RUTX50-Router

> **Voraussetzung:** In Home Assistant muss die Integration [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha)
> von BetaHydri installiert und mit deinem Router verbunden sein. Von ihr kommen alle Werte, Listen und Tasten. Ohne
> sie bleiben die Kacheln leer.

Ein Tessera-Plugin für den Router im Wohnmobil: die Seite „WLAN & Steuerung“ aus Home Assistant als vier aufgeräumte
Kacheln auf dem Display. Gemacht für einen Teltonika RUTX50 auf einem 10-Zoll-Display mit ESP32-P4.

| Kachel | Was sie zeigt und kann |
|---|---|
| **Verbindung** | Aktiver Uplink, Internet, verbundenes WLAN, WLAN-Signal, Hotspot-Anmeldung, Internet über WLAN und über Mobilfunk, verbundene Geräte. Priorität wählen, Hotspot-Anmeldung starten. |
| **WLAN** | Ein neues Netz in vier Schritten: suchen, aus der Liste mit Band, Schloss und Signalstärke wählen, Passwort auf der Display-Tastatur tippen, hinzufügen. Gespeicherte Netze verbinden oder entfernen. |
| **Mobilfunk** | Betreiber, Netz, Band, RSRP und SINR (mit grünem, gelbem oder rotem Punkt), Verbrauch heute und im Monat, genutztes Datenlimit, Roaming aktiv. SIM-Slot wählen, Roaming schalten. |
| **Zugriff von außen** | HTTP, HTTPS und SSH aus dem Internet erlauben oder sperren, Router neu starten. |

Roaming, der Zugriff von außen, das Entfernen eines Netzes und der Neustart fragen vorher nach.

![WLAN-Seite](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/wlan.png)

![Mobilfunk-Seite](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/mobilfunk.png)

| Netz wählen | Rückfrage | Tastatur |
|---|---|---|
| ![Netz wählen](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/netz-waehlen.png) | ![Rückfrage](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/rueckfrage.png) | ![Tastatur](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/tastatur.png) |

Die Bilder sind nach den Regeln des Plugins gezeichnet, in den Maßen eines CrowPanel 10.1.

## Einrichten

1. **Home Assistant:** Installiere zuerst [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha): in HACS als
   benutzerdefiniertes Repository (Typ Integration) hinzufügen, installieren, Home Assistant neu starten. Dann unter
   Einstellungen › Geräte & Dienste › Integration hinzufügen den Router verbinden.
2. **Tessera:** Füge das Plugin deinem Bildschirm hinzu, unter Plugins über den Link zu diesem GitHub-Repository. Der
   Bildschirm wird einmal neu gebaut.
3. Lege zwei Seiten an (Raster 5 × 5, Querformat):

   | Seite | Links | Rechts |
   |---|---|---|
   | WLAN | **Verbindung**, 2 × 5 | **WLAN**, 3 × 5 |
   | Mobilfunk | **Mobilfunk**, 3 × 5 | **Zugriff von außen**, 2 × 5 |

4. Heißt dein Router in Home Assistant „Router RUTX50“, ist alles schon ausgefüllt. Sonst wähle im Inspektor jeder
   Kachel die Entitäten oder nimm **Von einem Gerät füllen**. Was du leer lässt, fällt weg.
5. Erlaube dem Bildschirm in Home Assistant, Aktionen auszuführen (ESPHome › Gerät › Konfigurieren), falls das noch
   nicht eingeschaltet ist.

## Wie groß die Kacheln sein sollten

Breite × Höhe auf einem 10-Zoll-Display mit Raster 5 × 5:

| Kachel | Am besten | Mindestens, damit nichts fehlt |
|---|---|---|
| **Verbindung** | 2 × 5 | 2 × 4 |
| **WLAN** | 3 × 5 | 3 × 3 oder 2 × 4 |
| **Mobilfunk** | 3 × 5 | 3 × 3 oder 2 × 4 |
| **Zugriff von außen** | 2 × 5 | 2 × 2 |

Ab 3 Spalten stehen die zwei Abschnitte von WLAN und Mobilfunk nebeneinander, sonst untereinander. Ist eine Kachel
kleiner als nötig, fallen zuerst Überschriften weg, dann rücken kurze Tasten nebeneinander, dann fallen Werte weg und
zuletzt Tasten. WLAN mit 2 Reihen braucht mindestens 3 Spalten, sonst fehlen Tasten. Auf kleineren Displays brauchen die Kacheln mehr Felder, am besten die ganze Seite.

## Gut zu wissen

- **Ausprobiert auf:** CrowPanel Advanced 10.1" (ESP32-P4) mit den Kacheln WLAN und Mobilfunk. Guition 4 Zoll und CYD
  sind nur auf dem Prüfstand von Tessera geprüft, nicht am Gerät.
- **Datenlimit:** Es erscheint, wenn am Router ein Datenlimit eingeschaltet ist, sonst steht dort „Kein Limit“. Ab 80 %
  wird der Punkt gelb, ab 95 % rot.
- **Internet über WLAN und über Mobilfunk** kommen aus der Failover-Funktion des Routers. Ohne sie steht dort „–“.
- **Verbundene Geräte** zählt alle Geräte mit einer Adresse vom Router, auch die am Kabel. Nur die im WLAN: Wähle an der
  Kachel stattdessen den Sensor „WLAN-Clients“ und als zweiten den des anderen Bands.
- **Hotspot-Anmeldung starten** öffnet den Router für 10 Minuten. Die Dauer (bis 30 Minuten) stellst du an der Kachel
  **Verbindung** ein.
- **Passwort:** Die Kachel zeigt nur, ob eins gesetzt ist, nie welches. Was du tippst, erscheint als Punkte; das Auge
  zeigt es. Beim Schließen vergisst das Display die Eingabe. Teltonika Control hält das Passwort nur im Arbeitsspeicher
  und zeigt in Home Assistant eine Maske, es landet also nicht im Verlauf.
- **Offenes Netz:** Lass das Passwort leer. Ist noch eins gesetzt, öffne die Tastatur und tippe leer auf
  **Übernehmen**.
- **Fehlende Tasten:** Der Router-Benutzer der Integration braucht die passenden Schreibrechte. Welche, steht in der
  Anleitung von [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha#router-user-and-permissions).

## Über dieses Plugin

Ich mache dieses Plugin in meiner Freizeit und teile es kostenlos unter der [MIT-Lizenz](LICENSE). Es gibt keine
Gewährleistung, keine Haftung und keinen zugesagten Support. Es gehört nicht zu Teltonika
und nicht zu Teltonika Control.
