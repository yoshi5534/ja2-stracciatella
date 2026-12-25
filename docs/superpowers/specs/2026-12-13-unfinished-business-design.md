# Unfinished Business in JA2 Stracciatella – Design

Stand: 2026-12-13, Branch `feature/unfinished-business` (Basis: `ios-port`)

Kennzeichnung: **[Vorgabe]** = von yoshi5534 entschieden, **[Vorschlag]** = Entscheidung des
Autors, mit der Freigabe dieses Dokuments angenommen.

## Absicht

Die Kampagne „Jagged Alliance 2: Unfinished Business“ (UB) soll in diesem Fork von Anfang bis
Ende spielbar sein: zuerst im Linux-Desktop-Build, danach auf dem iPad. **[Vorgabe]**

Angenommenes Warum: yoshi5534 will UB selbst auf dem iPad durchspielen. Maßstab ist das
Spielerlebnis der Originalkampagne, nicht Bit-Gleichheit mit `JA2UB.exe`. **[Vorschlag]**

## Ziele

1. Neues Spiel in UB starten, alle 23 UB-Sektoren (oberirdisch und Untergrund) erreichen, die
   Hauptquest (Raketenbasis zerstören) abschließen und das UB-Ende sehen. **[Vorgabe]** Die
   Daten enthalten 24 Kartendateien. `I10A.DAT` ist eine zweite Fassung von I10, die der
   UB-Code nach bisherigem Stand nie lädt.
2. Die erste durchspielbare Version enthält bereits die UB-Söldner, -Waffen und -Gegenstände,
   -Händler, -Dialoge, -Begleiter und -Nebenquests. **[Vorgabe]**
3. Ohne eingeschaltetes UB verhält sich JA2 exakt wie vorher, alte Spielstände laden weiter.
   **[Vorschlag]**
4. Die Lösung bleibt so gebaut, dass sie später upstream-fähig werden kann. Ein
   Upstream-PR ist derzeit nicht vorgesehen. **[Vorgabe]**

## Nicht-Ziele

- Priorität 3 bis 5 der Patch-Tabelle: reine Politur, UB-Karteneditor, eigene UB-Kampagnen von
  Dritten, Import von JA2-Spielständen, Kompatibilität mit Original-UB-Spielständen.
  Ausnahme: Ein Eintrag wird vorgezogen, wenn ohne ihn etwas aus den Zielen nicht
  funktioniert. **[Vorschlag]**
- Andere Sprachen als Englisch. Die vorhandenen UB- und JA2-Daten sind englisch.
  **[Vorschlag]**
- ~~Android und Windows werden nicht getestet, dürfen aber nicht absichtlich kaputtgehen.~~
  **[Vorschlag]** Ersetzt durch Etappe 7: Ziel des Nutzers ist, das komplette Spiel auf allen
  Plattformen zu spielen.

## Was es nicht werden darf

- Ein zweites Spiel neben JA2 (`#ifdef`-Build, eigene App).
- Eine Version, die startet, aber an einer Stelle der Hauptquest steckenbleibt, ohne dass das
  bekannt ist. Jede bekannte Lücke steht in der Fortschrittsliste.
- UB-Originaldateien im Repository, in der IPA oder in Testdaten. Sie sind urheberrechtlich
  geschützt und kommen immer aus dem Besitz des Spielers.

## Ausgangslage

**Daten**
- UB, Englisch, Version 1.00: `/pfad/zu/UB/data`
- JA2 Classic, Englisch:
  `/pfad/zu/JA2`
- UB ist nicht vollständig. Es fehlen gegenüber JA2 unter anderem 26 Ladebildschirme (auch
  `ja2logo.sti`), 388 Kampfgeräusche und viele Gesichter. Deshalb braucht UB immer JA2 als
  Grundlage.
- Die 24 UB-Karten liegen im Archiv unter `campaigns/unfinished business/` (z. B. `h7.dat`,
  `j13_b1.dat`, `l15_b3.dat`), Kartenformat 5.0/26. Der Lader akzeptiert diese Versionsnummer.
  Dass jede Karte fehlerfrei lädt, ist noch nicht geprüft.

- Die vier UB-Videos (`INTRO.SLF`: `INTRO.BIK` 54 s, `MISSILEENDING.BIK` 18 s, `SPLASHSCREEN.BIK`,
  `IPLYLOGO.BIK`) sind Bink-Dateien. Stracciatella spielt nur Smacker ab.

**Quellcode**
- Vorlage: https://github.com/ja2-derek/ja2-ub-comparison, lokal
  `/pfad/zu/arbeitsdateien/ub/ja2-ub-comparison` mit vollständiger Historie. Ein Feature steht in
  den Commits `PATCHxxx`.
- Patch-Tabelle: lokal `/pfad/zu/arbeitsdateien/ub/patches.csv` (Export der Tabelle aus Issue
  #254). 263 Einträge, davon Priorität 1: 31 (24 offen), Priorität 2: 102 (92 offen).
- UB-eigener Code: `Ja25 Strategic Ai.c` (2.783 Zeilen) und `Ja25_Tactical.c` (1.709 Zeilen).
- Außerhalb des Editors sind noch rund 15 Dateien nicht in Patches zerlegt (Utils, `GameSettings`,
  `SaveLoadGame`, `MainMenuScreen` u. a.). Vor Abschluss einer Etappe werden die zugehörigen
  Restunterschiede zwischen `src_ub` und `src_ja2` durchgesehen.

**Stracciatella bietet bereits**
- UB-Tilesets (automatisch erkannt an der Zahl der Tilesets in `ja2set.dat`)
- Mods mit eigenem `data/`-Ordner einschließlich SLF-Archiven, JSON-Patches (`*.patch.json`)
  und Lua-Skripten
- Startsektor, Bewegungskosten, Städte, SAMs, Händlerinventar und mehr als JSON
- UB-Auswahl der IMP-Fähigkeiten (`imp.pick_skills_directly`)
- freie Schlüssel/Wert-Zustände im Spielstand (`g_gameStates`), dazu eine Warnung, wenn ein
  Spielstand mit anderen Mods entstanden ist

## Ansätze

| | Ansatz | Vorteil | Nachteil |
|---|---|---|---|
| 1 | **C++-Modul plus Mod** | UB-Logik fast direkt übertragbar, JA2 unverändert | Upstream hätte den C++-Teil lieber in Lua |
| 2 | Alles in Lua/JSON | am ehesten upstream-fähig | Lua-Schnittstellen für Gegnerbewegung, Dialoge und Söldnersteuerung fehlen, sehr spät spielbar |
| 3 | Eigener UB-Build (`#ifdef`) | anfangs am schnellsten | zwei Apps, dauernde Konflikte, upstream ausgeschlossen |

Gewählt: **Ansatz 1 [Vorgabe]**, weil UB damit am frühesten vollständig spielbar wird, ohne JA2
zu verändern. Einzelne Teile können später nach Lua wandern.

## Aufbau

### 1. Aktivierung und Daten **[Vorschlag]**

- UB ist aktiv, wenn die Mod `unfinished-business` eingeschaltet ist. Abgefragt wird das nur
  über eine zentrale Funktion, nicht über verstreute Vergleiche der Mod-ID.
- Die Mod liegt im Repo (`assets/mods/unfinished-business`) und enthält nur selbst
  geschriebene JSON- und Lua-Dateien.
- Die UB-Originaldateien liegen in einem eigenen Ordner. Standard ist `Data-UB` neben dem
  normalen `Data`. Auf dem Desktop kann `ja2.json` mit dem neuen Schlüssel
  `unfinished_business_dir` einen anderen Ort nennen, damit `/pfad/zu/UB/data` ohne
  Kopieren nutzbar ist.
- Reihenfolge der Datenebenen, wichtigste zuerst: eigener Datenordner, Mods,
  mitgelieferte JSON-Daten, **UB-Originaldateien**, JA2-Originaldateien.
- Ist die Mod an, aber der Ordner fehlt oder enthält kein UB, bricht der Start mit einer
  verständlichen Meldung ab (Deutsch/Englisch wie bei den fehlenden JA2-Daten auf iOS).
- Kartenpfade: Bei aktivem UB wird zuerst unter `campaigns/unfinished business/` gesucht. Für
  Sektoren ohne UB-Karte darf **nicht** still die JA2-Karte aus Arulco geladen werden. Diese
  Sektoren sind über die Bewegungskosten unpassierbar, und ein Ladeversuch ist ein Fehler.

### 2. Werte als JSON in der Mod **[Vorschlag]**

Gegenstände, Waffen, Munition, Söldner und ihre Preise, Händler, Städte, Bewegungskosten,
Untergrundsektoren, Ladebildschirme und Startwerte.

- UB belegt die Nummern von JA2-Gegenständen neu: Kreaturenwaffen, Flammenwerfer und freie Plätze
  werden z. B. zu Barrett, Calico, PSG1 und VAL Silent. Code, der diese JA2-Konstanten direkt
  benutzt, muss bei aktivem UB geprüft und wo nötig abgefragt werden.
- Auch die UB-Figuren benutzen vorhandene Profilnummern. Vor der ersten Änderung an Söldnern
  entsteht eine Zuordnungstabelle UB-Figur → Profilnummer aus dem UB-Quellcode und `prof.dat`.
  Dasselbe gilt für Quests und Fakten.

### 3. Schalter in `game.json` **[Vorschlag]**

Was UB nur abschaltet, wird ein allgemeiner Schalter mit JA2-Verhalten als Standard, den die Mod
setzt: Strategie-KI der Königin, Zwischensequenzen („Meanwhiles“), Versicherung und medizinische
Kaution, Vertragsverlängerung, Bobby Ray, Terroristen, Blutkatzen-Überfälle, Flughafen,
Mine-Einkommen und Ähnliches. Ein Schalter pro Funktion, kein Sammelschalter „ist UB“.

### 4. UB-Modul in C++ **[Vorschlag]**

Ein eigener Ordner `src/game/UnfinishedBusiness/` mit klar getrennten Teilen:

| Teil | Aufgabe |
|---|---|
| Kampagne | Spielstart mit Hubschrauberabsturz in H7, Fortschritt, Endsequenz |
| Strategie | UB-Gegner je Sektor und Gegenangriffe („Strategic AI 2.5“) |
| Sektoren | Kraftwerk mit Ventilator, Tunnel und Tor, Komplex, Raketensteuerung |
| Figuren | Regeln für Jerry, Morris, Manuel, Tex, Biggens, John Kulba und weitere |
| Zustand | alle UB-Werte, die im Spielstand stehen |

Der restliche Code ruft das Modul nur an wenigen benannten Stellen auf (neues Spiel, Sektor
betreten/verlassen, Kampfende, Zeittakt, Tod, Dialog, Laden/Speichern). Ist UB nicht aktiv, tun
diese Aufrufe nichts. Wo ein vorhandenes Ereignis (Observable) passt, wird es benutzt.

### 5. Spielstände **[Vorschlag]**

- Das Dateiformat bleibt unverändert. UB-Zustand liegt mit dem Präfix `ub.` in `g_gameStates`,
  zusammen mit einer eigenen Versionsnummer.
- Das Laden eines UB-Spielstands ohne UB und umgekehrt wird verhindert, nicht nur gewarnt. Die
  Daten passen nicht zusammen, und der Spielstand würde beschädigt.
- Zwischen den Etappen dürfen UB-Spielstände unbrauchbar werden. Ab Etappe 5 bleiben sie
  lesbar.

### 6. Videos

- Die UB-Videos werden einmalig außerhalb des Spiels umgewandelt, statt Bink im Spiel zu
  dekodieren. **[Vorgabe, „erstmal“: Bink direkt abspielen bleibt als spätere Option offen]**
- Ein Skript im Repo holt die Videos aus `INTRO.SLF`, wandelt sie mit `ffmpeg` um und legt sie in
  `Data-UB` ab. Es läuft unter Linux. Die Ergebnisse kommen nie ins Repo. **[Vorschlag]**
- Das Spiel bekommt einen kleinen Abspieler mit freier Lizenz, der ohne weitere Bibliothek für
  Linux und iOS baut (z. B. MPEG-1 mit `pl_mpeg`). Die Smacker-Wiedergabe für JA2 bleibt
  unverändert. **[Vorschlag]**
- Ein fehlendes oder defektes Video wird übersprungen und ins Log geschrieben. Es blockiert nie den
  Spielstart oder das Ende der Kampagne. **[Vorschlag]**

### 7. iPad **[Vorschlag]**

- Der Spieler kopiert die UB-Dateien samt umgewandelter Videos als `Data-UB` neben `Data` in den
  App-Ordner.
- Auf iOS gibt es keinen Launcher. Ist `Data-UB` vorhanden, fragt die App beim Start „Jagged
  Alliance 2“ oder „Unfinished Business“. Ohne `Data-UB` ändert sich nichts.
- UB braucht keine eigene Touch-Bedienung. Geprüft werden nur UB-eigene Bildschirme.

## Etappen

Jede Etappe bekommt einen eigenen Plan und endet mit einem prüfbaren Ergebnis.

| # | Inhalt | Fertig, wenn |
|---|---|---|
| 1 | Aktivierung, Datenebene, Kartenpfade, neues Spiel | Unter Linux ein neues UB-Spiel startet und der Trupp in H7 steht. Alle 24 Karten laden in einem automatischen Test ohne Fehler. |
| 2 | Sektoren, UB-Gegner, Gegenangriffe, Schalter aus Abschnitt 3 | Alle Sektoren erreichbar sind, mit den Gegnerzahlen aus dem UB-Code, und Gegenangriffe stattfinden. Kein Arulco-Ereignis tritt auf. |
| 3 | Hauptquest: Kraftwerk, Tunnel, Komplex, Raketen, Ende, dazu Umwandlung und Wiedergabe der Videos | Die Hauptquest von H7 bis zum Abspann ohne Cheats abschließbar ist. Vorläufige Ausrüstung ist erlaubt. |
| 4 | Söldner, Anheuern, Waffen, Gegenstände, Händler | Alles UB-Inventar verfügbar ist und die UB-Regeln fürs Anheuern gelten. |
| 5 | Dialoge, Begleiter, Nebenquests, offene Priorität-2-Einträge | Ziele 1 und 2 erfüllt sind und yoshi5534 die Kampagne unter Linux durchgespielt hat. |
| 6 | iPad | UB auf dem iPad startet, ein Neustart mit geladenem Spielstand klappt und JA2 daneben weiter funktioniert. |
| 7 | Alle Plattformen: Linux, Windows, macOS (Desktop), Android, iOS | Auf dem Desktop und auf Android lässt sich UB im Launcher wählen, ohne `ja2.json` von Hand zu ändern; die CI des UB-Branchs baut und testet Linux, Windows (mingw64) und Android, macOS auf Anfrage; jede Plattform hat eine Anleitung und ist so weit geprüft, wie es ohne das Gerät geht. |

Etappe 1 umfasst nur das Nötigste vom Absturz: Die Söldner stehen spielbar in H7. Jerry und die
vollständige Absturzszene gehören zu Etappe 5.

## Arbeitsweise

- Patches sind Vorlage, nicht Einfügetext: Stracciatella ist C++ und stark umgebaut.
- Priorität 0 (68 Einträge, Engine und Fehlerkorrekturen) wird nur übernommen, wo UB es braucht,
  z. B. PATCH041/042 für die Darstellung am Ventilator. JA2 ändert sich dadurch nicht.
  **[Vorschlag]**
- `docs/unfinished-business/progress.md` führt jeden Eintrag der Prioritäten 1 und 2 und jeden
  übernommenen der Priorität 0 mit Status
  (offen, erledigt mit Commit, schon vorhanden, bewusst weggelassen mit Grund). **[Vorschlag]**
- Commits als `yoshi5534 <yoshi5534@users.noreply.github.com>`, nur im Fork. **[Vorgabe]**
- `ios-port` wird regelmäßig in den Branch gemerged. Erst zu Etappe 6 geht UB nach `ios-port`,
  weil dessen Workflow die IPA baut. Bis dahin starten Pushes auf den UB-Branch keinen
  iOS-Build. **[Vorschlag]**

## Tests

- Nach jedem Schritt Build und Unit-Tests (`./ja2 -unittests`). **[Vorgabe]** Das vorhandene
  Build-Verzeichnis hat Unit-Tests abgeschaltet, deshalb bekommt UB ein eigenes unter
  `/pfad/zum/build`.
- Reine Logik (Gegnerzahlen, Angriffsregeln, Zustand speichern/laden, Pfadwahl) bekommt
  Unit-Tests ohne Originaldaten.
- Tests mit Originaldaten (Karten laden, neues Spiel bis H7, Speichern und Laden) laufen nur
  lokal, ohne Fenster. Fehlen die Daten, werden sie übersprungen.
- JA2-Gegenprobe nach jeder Etappe: neues JA2-Spiel und ein vorhandener JA2-Spielstand.
- Echtes Durchspielen übernimmt yoshi5534 am Ende jeder Etappe ab 2.

## Risiken

- **Umfang:** über 100 offene Einträge. Die Etappen begrenzen das. Nach jeder kann pausiert werden.
- **JA2-Annahmen im Code:** Feste Sektoren (Omerta, Drassen, Meduna), Profile und Quests können
  in UB Arulco-Ereignisse auslösen. Jeder Treffer wird ein Schalter oder eine Abfrage.
- **Neu belegte Nummern** (Gegenstände, Figuren, Quests) führen zu schwer sichtbaren Fehlern.
  Deshalb stehen die Zuordnungstabellen vor den Änderungen.
- **Patch-Vorlage unvollständig:** siehe Restunterschiede oben.

## Dem Umsetzenden überlassen

Videoformat und Abspieler (im Rahmen von Abschnitt 6), Klassen- und Dateizuschnitt im Modul, Namen der Schalter, JSON-Patch oder ganze Datei je
Datensatz, Reihenfolge der Patches innerhalb einer Etappe, Form der automatischen Ladetests.
