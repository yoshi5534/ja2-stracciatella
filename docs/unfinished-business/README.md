# Unfinished Business spielen

Mit der Mod `unfinished-business` startet Stracciatella die Kampagne „Jagged Alliance 2:
Unfinished Business“ (UB). Ohne die Mod bleibt JA2 unverändert.

**Stand: Etappe 1 von 6.** Ein neues Spiel startet, der angeheuerte Trupp landet in H7, und man
kann speichern und laden. Alle 24 UB-Karten laden im Selbsttest. Die Kampagne ist noch nicht
spielbar: Gegner, Quests, Söldner und Gegenstände von UB fehlen. Was fehlt und welche Grenzen
bekannt sind, steht in [progress.md](progress.md).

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

- [ ] Ein neues Spiel beginnt ohne das Arulco-Intro.
- [ ] Söldner lassen sich anheuern.
- [ ] Zeit laufen lassen: Der Trupp steht neben dem Wrack in H7.
- [ ] Der Trupp lässt sich bewegen.
- [ ] Speichern und Laden klappt, danach steht der Trupp wie vorher in H7.

Schnellladen tut nichts, bis einmal ein Ladebildschirm offen war. Das ist ein Fehler, den JA2 auch
ohne UB hat.

## Selbsttest

`tools/selftest.sh` startet das Spiel ohne Fenster und Ton mit den Originaldaten und eigenem,
temporärem `HOME`. Der Build braucht `WITH_UNITTESTS=ON`.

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

# Gegenprobe mit reinem JA2
tools/selftest.sh $BUILD $JA2 - newgame
tools/selftest.sh $BUILD $JA2 - load $SAVE
tools/selftest.sh $BUILD $JA2 - saveload-prelanding
```

| Test | Prüft |
|---|---|
| `maps` | Alle 24 UB-Karten laden. |
| `newgame` | Acht Söldner anheuern, Zeit laufen lassen, Ankunft prüfen. |
| `saveload` | Nach der Landung speichern und laden. Ein JA2-Spielstand wird abgelehnt, und das laufende Spiel bleibt erhalten. |
| `saveload-prelanding` | Vor der Landung speichern, laden und weiter anheuern. |
| `load` | Ein vorhandener JA2-Spielstand lädt noch. |

`SAVE` ist ein beliebiger JA2-Spielstand. Exit-Code 0 heißt bestanden, 1 fehlgeschlagen, 77
Daten fehlen.
