# Unfinished Business spielen

Mit der Mod `unfinished-business` startet Stracciatella die Kampagne „Jagged Alliance 2:
Unfinished Business“ (UB). Ohne die Mod bleibt JA2 unverändert.

**Stand: Etappe 2a von 6.** Ein neues Spiel startet, der angeheuerte Trupp landet in H7, und man
kann speichern und laden. Die Strategiekarte zeigt die Welt von UB: 15 Sektoren an der Oberfläche
und acht im Untergrund. In jedem stehen die Gegner aus dem UB-Code, und kein Ereignis aus Arulco
tritt mehr auf. Einkommen, Miliz, Loyalität, Bobby Ray's, Versicherung und Skyrider gibt es nicht.
Die Kampagne ist noch nicht spielbar: Gegenangriffe, Quests, Söldner und Gegenstände von UB fehlen.
Was fehlt und welche Grenzen bekannt sind, steht in [progress.md](progress.md). Wie es weitergeht,
steht in [naechste-schritte.md](naechste-schritte.md).

## Benötigte Daten

UB braucht beide Spiele, jeweils in der englischen Fassung. Die Originaldateien gehören nicht in
dieses Repository.

| Daten | Beispielpfad, bitte anpassen |
|---|---|
| JA2, Ordner mit `Data` | `/pfad/zu/JA2` |
| UB, Ordner mit `MAPS.SLF` | `/pfad/zu/UB/data` |

## Einrichten

Das Spiel liest seine Einstellungen aus `$HOME/.ja2/ja2.json` und speichert Spielstände in
`$HOME/.ja2/SavedGames`. UB bekommt hier ein eigenes `HOME`. So bleiben die vorhandenen
Einstellungen und Spielstände von JA2 unberührt.

1. Ordner anlegen:

   ```sh
   mkdir -p /pfad/zu/ja2-ub/.ja2
   ```

2. Diesen Inhalt als `/pfad/zu/ja2-ub/.ja2/ja2.json` speichern:

   ```json
   {
     "game_dir": "/pfad/zu/JA2",
     "unfinished_business_dir": "/pfad/zu/UB/data",
     "mods": ["unfinished-business"],
     "resversion": "ENGLISH",
     "res": "1024x768",
     "scaling": "PERFECT",
     "brightness": -1.0,
     "fullscreen": false,
     "debug": false,
     "nosound": false
   }
   ```

Ohne `unfinished_business_dir` sucht das Spiel die UB-Dateien im Ordner `Data-UB` neben `Data`.
Findet es dort keine, bricht der Start mit einer Meldung ab, die den geprüften Ordner nennt.

## Starten

```sh
HOME=/pfad/zu/ja2-ub /pfad/zum/build/ja2
```

Nach Änderungen am Quellcode vorher neu bauen:

```sh
export PATH=$HOME/.cargo/bin:$PATH
cmake --build /pfad/zum/build -j$(nproc)
```

## Sichtprüfung

Zu Fuß erreichbar sind die Sektoren H7 bis H11, I9 bis I13 und J11 bis J13. Von H7 aus geht es nur
nach Osten, nach H8. Alle anderen Sektoren lassen sich auf der Karte nicht auswählen. Tunnel und
Komplex (J14, K14, K15, L15) sind von J13 aus noch nicht erreichbar, das kommt mit Etappe 3.

- [ ] Ein neues Spiel beginnt ohne das Arulco-Intro.
- [ ] Söldner lassen sich anheuern, eine medizinische Kaution verlangt niemand.
- [ ] Zeit laufen lassen: Der Trupp steht neben dem Wrack in H7.
- [ ] Die Karte zeigt nur die UB-Sektoren mit ihren Namen, Varrez als einzige Stadt und keine Minen.
- [ ] Der Trupp kann nach H8 gehen und trifft dort auf Gegner.
- [ ] Ohne Gegner geht der Trupp von H7 über H8, H9, I9, I10, I11, I12 und J12 nach J13.
- [ ] Der Milizknopf auf der Karte ist abgeschaltet. Bobby Ray's und die Versicherung zeigen im
  Laptop die Seite „nicht gefunden“.
- [ ] Die Landezone lässt sich nur in einen Sektor legen, der dem Spieler gehört.
- [ ] Eine Woche warten: keine Zwischensequenz, keine E-Mail von Enrico, keine Gegnertrupps
  unterwegs.
- [ ] Speichern und Laden klappt, danach steht der Trupp wie vorher da.

Schnellladen tut nichts, bis einmal ein Ladebildschirm offen war. Das ist ein Fehler, den JA2 auch
ohne UB hat.

## Selbsttest

`tools/selftest.sh` startet das Spiel ohne Fenster und Ton mit den Originaldaten und eigenem,
temporärem `HOME`. Der Build braucht `WITH_UNITTESTS=ON`. Ohne das Skript laufen die Tests nicht,
denn sie überschreiben Spielstände.

```sh
BUILD=/pfad/zum/build
JA2=/pfad/zu/JA2
UB=/pfad/zu/UB/data
SAVE=/pfad/zu/SavedGames/Auto01.sav

# Mit UB
tools/selftest.sh $BUILD $JA2 $UB maps
tools/selftest.sh $BUILD $JA2 $UB newgame
tools/selftest.sh $BUILD $JA2 $UB saveload $SAVE
tools/selftest.sh $BUILD $JA2 $UB saveload-prelanding
tools/selftest.sh $BUILD $JA2 $UB ubsave
tools/selftest.sh $BUILD $JA2 $UB mercleaves
tools/selftest.sh $BUILD $JA2 $UB firstbattle
tools/selftest.sh $BUILD $JA2 $UB world
tools/selftest.sh $BUILD $JA2 $UB takesector
tools/selftest.sh $BUILD $JA2 $UB quietweek
tools/selftest.sh $BUILD $JA2 $UB alldown
tools/selftest.sh $BUILD $JA2 $UB economy
tools/selftest.sh $BUILD $JA2 $UB sectors
tools/selftest.sh $BUILD $JA2 $UB sectors-hard
tools/selftest.sh $BUILD $JA2 $UB march

# Erst UB, dann JA2 mit dem Spielstand von UB
tools/selftest.sh $BUILD $JA2 $UB ubsave-refused

# Gegenprobe mit reinem JA2
tools/selftest.sh $BUILD $JA2 - newgame
tools/selftest.sh $BUILD $JA2 - load $SAVE
tools/selftest.sh $BUILD $JA2 - saveload-prelanding
tools/selftest.sh $BUILD $JA2 - mercleaves
tools/selftest.sh $BUILD $JA2 - firstbattle
tools/selftest.sh $BUILD $JA2 - world
tools/selftest.sh $BUILD $JA2 - quietweek
tools/selftest.sh $BUILD $JA2 - alldown
tools/selftest.sh $BUILD $JA2 - economy
```

| Test | Prüft |
|---|---|
| `maps` | Alle 24 UB-Karten laden. |
| `newgame` | Acht Söldner anheuern, Zeit laufen lassen, Ankunft prüfen. |
| `saveload` | Nach der Landung speichern und laden. Ein JA2-Spielstand wird abgelehnt, und das laufende Spiel bleibt erhalten. |
| `saveload-prelanding` | Vor der Landung speichern, laden und weiter anheuern. |
| `ubsave` | Spielstände älterer und neuerer UB-Versionen werden abgelehnt. |
| `mercleaves` | Ein Söldner verlässt außerhalb des Startsektors das Team. Mit UB bleibt seine Ausrüstung dort liegen, ohne Frage nach dem Ort. |
| `firstbattle` | Nach dem ersten Kampf plant JA2 eine Zwischensequenz. Mit UB kommt keine. |
| `world` | Die Strategiekarte zeigt die Welt der Kampagne: Bewegung, Auswahl, Städte, Ladebildschirme, Radar und die Gegner auf allen drei Schwierigkeitsstufen. |
| `takesector` | Der Trupp nimmt H8 ein. Besitz und Fortschritt bleiben über Speichern und Laden erhalten. Nur mit UB. |
| `quietweek` | Mit UB vergehen acht Tage ohne ein Ereignis aus Arulco, ohne UB beginnt Arulco innerhalb von zwei Tagen. |
| `alldown` | Zwei Söldner gehen zu Boden. Mit UB gibt es keine Aufgabe und keine Gefangennahme. |
| `economy` | Mit UB keine Kaution, kein Einkommen, keine Miliz, keine Loyalität, kein Bobby Ray's, keine Versicherung, kein Skyrider. Die Landezone geht nur in eigene Sektoren. |
| `sectors` | Der Trupp betritt auf leicht alle 23 Sektoren in der taktischen Ansicht. Dort stehen so viele Gegner wie auf der Strategiekarte. Nur mit UB. |
| `sectors-hard` | Dasselbe auf schwer. Nur mit UB. |
| `march` | Der Trupp geht mit Reisebefehlen auf der Karte von H7 bis J13. Nur mit UB. |
| `ubsave-refused` | JA2 lehnt einen Spielstand von UB ab, und das laufende Spiel bleibt erhalten. |
| `load` | Ein vorhandener JA2-Spielstand lädt noch. |

`SAVE` ist ein beliebiger JA2-Spielstand. Exit-Code 0 heißt bestanden, 1 fehlgeschlagen, 77
Daten fehlen. Jeder Test darf höchstens 300 Sekunden laufen. `sectors` und `sectors-hard` brauchen
je etwa anderthalb Minuten.
