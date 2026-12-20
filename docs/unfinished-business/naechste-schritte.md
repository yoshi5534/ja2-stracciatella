# Nächste Schritte

Stand: 20. Dezember 2026. Etappe 3b ist fertig, aber noch nicht gepusht.

Die iPad-Version (`ios-port`) und Unfinished Business bleiben komplett getrennt: kein Merge in
eine der beiden Richtungen.

## Überblick

| # | Schritt | Wer | Stand |
|---|---|---|---|
| 1 | iPad-Version testen (Branch `ios-port`, getrennt von UB) | yoshi5534 | läuft |
| 2 | UB unter Linux ausprobieren, Sichtprüfung aus dem [README](README.md) | yoshi5534 | jederzeit |
| 3 | Etappe 3: Hauptquest (3a und 3b fertig, weiter mit 3c) | Claude | 3c noch kein Plan |
| 4 | Pull Requests im Original | Maintainer | neun offen, siehe unten |

**Bisher:** Etappe 1 (Aktivierung, Daten, neues Spiel), Etappe 2a (Welt ohne Arulco,
[Plan](../superpowers/plans/2026-12-14-unfinished-business-stage-2a.md)) und Etappe 2b
(Gegenangriffe und Gegnerstärke, [Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-2b.md),
ef7d8af9d..150eeb510 und dem Korrekturcommit danach) sind fertig. Was dabei entschieden wurde und welche Grenzen bleiben,
steht in [progress.md](progress.md). Etappe 3a (Kraftwerk und Ventilator,
[Plan](../superpowers/plans/2026-12-19-unfinished-business-stage-3a.md), c7dbd7583..a86b311ce und
dem Dokumentationscommit danach) und Etappe 3b (Tunnel, Komplex und Angriffe im Untergrund,
[Plan](../superpowers/plans/2026-12-20-unfinished-business-stage-3b.md), 66654390b..951341580 und
dem Dokumentationscommit danach) sind ebenfalls fertig.

## 1. iPad-Test

Der Test der iPad-Version läuft getrennt auf dem Branch `ios-port` weiter. Er wird nicht in UB
gemergt.

## 2. UB unter Linux ausprobieren

Die Sichtprüfung steht im [README](README.md). Sie ist jederzeit möglich.

## 3. Etappe 3: Hauptquest

Nach dem [Entwurf](../superpowers/specs/2026-12-13-unfinished-business-design.md) die Hauptquest
von UB: das Kraftwerk mit Lüfter und elektrischem Zaun, der Tunnel, der Komplex, die Raketen
(`QUEST_DESTROY_MISSLES`), das Ende und die Videos, die dafür umgewandelt und abgespielt werden
müssen. Fertig ist die Etappe, wenn sich die Hauptquest von H7 bis zum Abspann ohne Cheats
abschließen lässt. Dazu gehören die Angriffe der Gegner im Untergrund (K15-1, K15-2, L15-2) und
ihr Verhalten in Tunnel und Komplex, die Etappe 2b ausgelassen hat. Die betroffenen Patches
stehen in [progress.md](progress.md) mit „Etappe 3“.

### Etappe 3b: erledigt, weiter mit 3c

Aufteilung der Etappe: 3a Kraftwerk und Ventilator, 3b Tunnel, Komplex und Angriffe im Untergrund,
3c Raketenschalter und Ende, 3d Videos. Fertig sind in 3b der Weg von J14-1 durch das Tor bis
L15-3, der Lärm am Tor, die befestigte Tür mit dem Schalter in K15, die Gegner in K15-1 nach dem
Lärm, „je befreit“ und die Angriffe der Gegner im Untergrund. Die vier Stolperfallen aus Etappe 2b
für Angriffe im Untergrund sind behoben. Was dabei entschieden wurde, steht in
[progress.md](progress.md) unter „Etappe 3b“.

Für 3c:

- **Raketenschalter:** Aktion 29 in L15-3 auf Feld 15071, Schalter auf Feld 15231 mit Frequenz 52
  (siehe [kartendaten.md](kartendaten.md)). Dieselbe Frequenz öffnet die Aufzugtüren. Aktion 29 in
  J13 heißt dagegen „Ventilator gesehen“ und ist nur ein Zitat.
- **Schaltpult in L15-3**, hinter dem der Schalter liegt (`HandleOpenControlPanelToRevealSwitchInMorrisArea`,
  auch beim Laden eines Spielstands).
- **Morris und seine Notiz:** Morris steht per Profil 75 in L15-3. Im Fork ist Profil 75 Deidranna,
  bis Etappe 4 die Profile von UB liest. Die Platzierung trägt weder Schlüssel 32 noch die Notiz
  (Gegenstand 336), auch das Profil nicht. Die Notiz muss das Spiel erzeugen, und Gegenstand 336
  gibt es erst mit Etappe 4.
- **Ende:** `QUEST_DESTROY_MISSLES` abschließen (PATCH096, PATCH140), Endsequenz (PATCH134) und
  der Wechsel von der Strategiekarte zum Intro-Bildschirm (PATCH058 5e74e99a). Die Videos folgen in
  3d.

Offene Punkte aus 3a und 3b:

- Kein Selbsttest für die Sprengung des Ventilators, während Söldner in K14-1 stehen. Dafür braucht
  es einen auf zwei Sektoren geteilten Trupp.
- Sichtprüfung des angehaltenen Ventilators (Untertyp 7) und Abstimmung der Zeichenreihenfolge,
  siehe [progress.md](progress.md).
- Detail-Platzierungen in zurückeroberten Sektoren werden nicht entfernt (Entscheidung 7 von 3b,
  `Ja25 Strategic Ai.c:2609-2622`).
- Pausensperre auf der Kartenansicht, einmal nach Söldner-Zitaten in einem Selbsttest gesehen. Beim
  nächsten Auftreten den Grund der Sperre ins Log schreiben.
- Die Prüfung der Angriffe würfelt die Zufallszahl (bis 120 Minuten) vor dem Test der
  Mindestwahrscheinlichkeit, wie in Etappe 2b. Betrifft nur UB, ändert aber die Zufallsfolge.
- Kein Selbsttest ohne UB für den neuen Zweig in `SetCurrentWorldSector` (Gegnergruppen im
  Untergrund kommen in den schon geladenen Sektor). JA2 hat dort nie Gruppen.
- `attack-l15-2` stellt den Sektorwechsel nur mit dem Merker `gfTacticalTraversal` nach.
- In `ApproachOf` (`UB_StrategicAI.cc`) fehlt ein Kommentar, dass der Rückfall nie erreicht wird.
- Die Hilfsfunktionen der Selbsttests (Betreten, Laden, Speichern, Gegner töten) stehen doppelt in
  mehreren Dateien. `SelfTest_Attacks.cc`, `SelfTest_Complex.cc` und
  `SelfTest_UndergroundAttacks.cc` sind groß geworden.

## Zurückgestellt, nicht dringend

- Selbsttest `world` prüft nur „passierbar/gesperrt“, nicht die Geländeart, und Blutkatzen nur auf
  leicht.
- `quietweek` prüft Gegnergruppen nur am Ende und hält die Angriffe von UB zurück. Für Etappe 3
  und 4 anpassen, dann gibt es Quests und Figuren.
- Kein Test für die Gefangennahme bei automatisch berechneten Gefechten.
- Kein Test für einen verlorenen Kampf im angegriffenen Sektor.
- Söldner-Zitate, die in einem feindlichen Sektor beginnen, endeten in den Selbsttests ohne Bildschirm
  nicht auf der Kartenansicht (der Test `sectors` wartet darauf). Nicht untersucht.
- Kehrt der Trupp nach H9 zurück, ersetzt UB einen der 20 Elitesoldaten durch einen neuen (siehe
  [progress.md](progress.md)). Nicht untersucht.
- Etappe 2b benutzt eine eigene Strategie-KI, der Schalter `queen_ai` bleibt aus. Wird er je
  eingeschaltet, gilt: Der Schalter `town_loyalty` lässt `CheckIfEntireTownHasBeenLiberated` vor
  `UpdateLastDayOfPlayerActivity` zurückkehren (Buchführung der Strategie-KI von JA2), und
  `EvolveQueenPriorityPhase` fragt beim Laden den Fortschritt ab, bevor der Zustand gelesen ist.

## 4. Original-Projekt

- Offene Pull Requests: #2597 bis #2605. Bei #2598 (CI) sind die Wünsche des Maintainers umgesetzt.
- Guter Kandidat für später: `958625ac9` auf `ios-port`, Schnellladen tut vor dem ersten Öffnen eines
  Speicher- oder Ladebildschirms nichts.
- Für UB selbst gibt es keinen Pull Request.

## Touch-Eingaben ohne iPad testen

Der Branch `wip/touch-selftest` enthält einen Selbsttest mit künstlichen Fingertipps. Damit wurden die
Fehler beim wiederholten Schießen nachgestellt. Für das Original ist er nicht gedacht.
