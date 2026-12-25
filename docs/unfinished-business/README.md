# Unfinished Business spielen

Mit der Mod `unfinished-business` startet Stracciatella die Kampagne „Jagged Alliance 2:
Unfinished Business“ (UB). Ohne die Mod bleibt JA2 unverändert.

**Stand: Etappe 5 fertig (Etappen 3 und 4, dazu 5a bis 5g: Grundlagen für Dialoge, Absturz mit
Jerry und kaputtem Laptop, Betty, Raul, Quests 24 bis 26, Quest-Mails, Manuel, Biggens und Tex,
Söldner-Zitate und Morris, Abschied und Laptop am Ende, die letzten Regeln von UB). Jede Zeile der
Patch-Tabelle ist erledigt oder mit Grund weggelassen. Etappe 6 (iPad) ist umgesetzt und unter Linux
abgenommen: Die iPad-Version des UB-Branchs fragt mit `Data-UB` neben `Data` beim Start, ob JA2 oder
UB laufen soll, ein Neustart mit geladenem Spielstand klappt in beiden Spielen, und die UB-eigenen
Bildschirme sind in den Selbsttests allein per Tipp geprüft (siehe [Auf dem iPad](#auf-dem-ipad)).
Die IPA baut die CI, sobald ein macOS-Runner frei ist. Etappe 7 (alle Plattformen) ist umgesetzt:
Im Launcher wählt man auf Linux, Windows und macOS „Game: Unfinished Business“ und den UB-Ordner,
auf Android im Android-Launcher ebenso, ohne `ja2.json` von Hand zu ändern. Die CI des UB-Branchs
baut Linux, Windows (mingw64, Tests unter wine) und Android (Debug-APK, JUnit-Tests); macOS und iOS
warten auf einen macOS-Runner (siehe [Plattformen](#plattformen)). Weiter geht es mit dem
Durchspielen (5h) und der Prüfung auf den Geräten durch den Nutzer.**
Ein neues Spiel startet, der angeheuerte Trupp landet in H7, und man kann speichern und laden. Die
Strategiekarte zeigt die Welt von UB: 15 Sektoren an der Oberfläche und acht im Untergrund. In jedem
stehen die Gegner aus dem UB-Code, und kein Ereignis aus Arulco tritt mehr auf. Einkommen, Miliz,
Loyalität, Bobby Ray's, Versicherung und Skyrider gibt es nicht. Die Gegner greifen an wie in UB: am
ersten Morgen um 7:10 Uhr die Absturzstelle, danach den am weitesten vorgerückten Sektor des
Spielers, auch im Untergrund. Sie sind so stark wie in UB. Die Hauptquest „Raketen zerstören“ läuft
von Spielbeginn an. Im Kraftwerk J13 lässt sich der Ventilator im Kampf anhalten oder sprengen,
danach führt ein Durchgang in den Tunnel J14-1, wo Gegner warten. Durch den Tunnel und das Tor in
K14-1 kommt der Trupp in den Komplex (K15-1, K15-2, L15-2) bis L15-3. Lärm am Tor warnt die Gegner
im Komplex, der Schalter in K15 öffnet die befestigte Tür in K15-1, und die Gegner greifen auch im
Untergrund an. In L15-3 trägt Morris seine Notiz. Wer sie aufhebt, öffnet das Schaltpult, der
Schalter dahinter zerstört die Raketen, und das Spiel endet über K16 mit dem Abspann von UB. Sind
die Videos umgewandelt (Einrichten, Schritt 3), spielt vor der Ankunft in H7 der Absturz des
Hubschraubers und am Ende das Video der Raketen. Die Hauptquest lässt sich also von H7 bis zum
Abspann spielen. Seit Etappe 4a und 4b kommen die Figuren aus den UB-Profilen (Manuel, Biggens,
Betty, Raul, Morris, Jerry, Rudy stehen in ihren Sektoren), und alle Gegenstände und Waffen von UB
sind da. Seit 4c gelten die Regeln fürs Anheuern von UB: A.I.M. und M.E.R.C. kosten einmalig mit
Ausrüstung, ohne Kaution und Vertragsende, M.E.R.C. hat ab Tag 1 alle Söldner mit Gaston und
Stogie, und ab Spalte 14 lässt sich niemand mehr entlassen. Seit 4d erstellt I.M.P. Söldner der
Stufe 4 mit Calico 950, Fähigkeiten statt Fragebogen und einer vierten Männerstimme. Seit 4e handeln
Raul und Betty mit dem Angebot und den Regeln von UB. Seit 4f liest der Laptop die E-Mails von UB
(Enricos Hilferuf, I.M.P., Erstattungen), und Speck spricht seine Sprüche von UB. Seit 5b stürzt
der Hubschrauber in H7 ab, und der Laptop ist kaputt, bis Bettys Sender ihn repariert. Seit 5c
folgen darauf die Mails von Enrico, Miguel, A.I.M. und M.E.R.C. und die Geschenke von A.I.M. und
M.E.R.C., Bettys Blutkatzen-Quest und Rauls Muskete laufen, und Raul kann sich in die Luft sprengen.
Seit 5d lassen sich Manuel (H10 oder I9), Tex (aus Bettys Toilette in I10, getarnt) und Biggens (für
eine einmalige Gebühr, sonst sprengt er den Mineneingang in I13) anwerben, und die Söldner von UB
kommentieren es. Seit 5e sprechen die Söldner ihre Zitate und Hinweise, Morris spricht den Trupp an.
Seit 5f verabschieden sich die Söldner am Ende, und der Laptop zeigt Enricos Mail. Seit 5g gelten
die letzten Regeln von UB: Moral, Tarnung, Moral der KI, Steine werfende Zivilisten, Zivilisten ohne
Kinder und mit ihren Zitaten von UB, der Abgang ohne Fenster, der Ton des Ventilators, Hauptmenü,
Symbol des Kraftwerks und Ladebilder der Treppen. Was fehlt und welche Grenzen bekannt sind, steht in [progress.md](progress.md). Wie es weitergeht, steht in
[naechste-schritte.md](naechste-schritte.md).

## Plattformen

| Plattform | Anleitung | Stand |
|---|---|---|
| Linux | [Einrichten](#einrichten), [Starten](#starten) | vollständig bis auf die Bedienung des Launchers (nur `-help` geprüft); Unit-, Rust- und Selbsttests mit den Originaldaten laufen ohne Fenster |
| Windows | [Unter Windows](#unter-windows) | ZIP aus der CI (mingw64); `ja2.exe -unittests` (363 von 363) und `cargo test` grün unter wine; auf echtem Windows nicht gespielt, MSVC nicht gebaut |
| macOS | [Unter macOS](#unter-macos) | vorbereitet (Job `mac`, Prüfung des Bundles), nie gelaufen: GitHub gibt dem Fork seit dem 23. Dezember 2026 keinen macOS-Runner |
| Android | [Auf Android](#auf-android) | Debug-APK aus der CI, JUnit-Tests des Launchers grün, Wahl JA2/UB im Launcher; die Oberfläche lief noch auf keinem Gerät |
| iPad (iOS) | [Auf dem iPad](#auf-dem-ipad) | Etappe 6 fertig, Startfrage JA2/UB beim ersten Start, Wechsel in der Einstellungen-App; nie auf einem Gerät, die IPA wartet wie macOS auf einen Runner |

Selbsttests mit den Originaldaten laufen nur unter Linux. Auf den anderen Plattformen prüft die
Liste am Ende ihres Abschnitts, was nur auf dem Gerät geht.

## Benötigte Daten

UB braucht beide Spiele, jeweils in der englischen Fassung. Die Originaldateien gehören nicht in
dieses Repository.

| Daten | Beispielpfad, bitte anpassen |
|---|---|
| JA2, Ordner mit `Data` | `/pfad/zu/JA2` |
| UB, Ordner mit `MAPS.SLF` | `/pfad/zu/UB/data` |

## Einrichten

### Mit dem Launcher (Linux, Windows, macOS)

Der Launcher `ja2-launcher` schreibt `ja2.json`, ohne dass sie von Hand geändert werden muss:

1. Reiter „Data“: unter „JA2 Game Directory“ den JA2-Ordner (der mit `Data`) wählen. Das Feld
   „Unfinished Business Directory“ bleibt leer, wenn die UB-Dateien als `Data-UB` neben `Data`
   liegen; sonst den UB-Ordner mit `MAPS.SLF` wählen.
2. Reiter „Play“: „Game: Unfinished Business“ wählen und „Play JA2 Stracciatella“ drücken.
   „Game: Jagged Alliance 2“ startet wieder JA2; andere Mods in der Liste bleiben dabei erhalten.

Findet der Launcher den UB-Ordner oder darin `MAPS.SLF` nicht, warnt er vor dem Start und nennt
den geprüften Ordner („Stop“ bricht ab, „Continue“ startet trotzdem). Die Videos wandelt Schritt 3
unten um. Der Launcher benutzt dieselbe `ja2.json` wie JA2; wer unter Linux die Einstellungen und
Spielstände von JA2 getrennt halten will, startet ihn wie das Spiel mit eigenem `HOME` (siehe
unten).

### Über `ja2.json` (ohne Launcher)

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

3. Videos umwandeln (einmalig, braucht `ffmpeg` mit Bink-Decoder und `python3`). UB speichert
   seine Videos im Bink-Format, das das Spiel nicht abspielt. Das Skript liest `INTRO.BIK`
   (Hubschrauberabsturz) und `MISSILEENDING.BIK` (Raketen am Ende) direkt aus `INTRO.SLF` und
   schreibt `intro/intro.mpg` und `intro/missileending.mpg` (MPEG-1, zusammen etwa 21 MB):

   ```sh
   tools/ub-convert-videos.sh /pfad/zu/UB/data
   ```

   Liegt das passende ffmpeg nicht im `PATH` oder heißt es anders, nennt die Umgebungsvariable
   `FFMPEG` das Programm: `FFMPEG=/pfad/zu/ffmpeg tools/ub-convert-videos.sh …`.

   Standardmäßig landen die Videos im UB-Datenordner, so kommen sie beim Kopieren dieses Ordners
   (etwa aufs iPad) mit. Darf dieser Ordner nicht verändert werden, schreibt
   `--out /pfad/zu/ja2-ub/.ja2/data` sie in den Datenordner des eigenen `HOME`; dort findet das
   Spiel sie ebenso. Vorhandene Videos überschreibt das Skript nur mit `--force`, und einen Ordner
   innerhalb dieses Repositorys lehnt es ab. Fehlen die Videos, läuft das Spiel ohne sie.

   Für das iPad: Dort gibt es kein ffmpeg. Die Videos also vorher am Rechner umwandeln und den
   UB-Datenordner samt `intro` kopieren, siehe [Auf dem iPad](#auf-dem-ipad).

## Starten

```sh
HOME=/pfad/zu/ja2-ub /pfad/zum/build/ja2
```

Nach Änderungen am Quellcode vorher neu bauen:

```sh
export PATH=$HOME/.cargo/bin:$PATH
cmake --build /pfad/zum/build -j$(nproc)
```

## Unter Windows

Die Windows-Version baut die CI des UB-Branchs mit mingw64 (siehe [CI](#ci)); MSVC wird für den
UB-Branch nicht gebaut. Unit-Tests und Rust-Tests laufen dort unter wine; gespielt ist die
Windows-Version damit noch nicht, das prüft die Liste am Ende dieses Abschnitts.

1. **ZIP holen:** Auf GitHub unter Actions → UB CI den letzten grünen Lauf von
   `feature/unfinished-business` öffnen und unten das Artefakt „ub artifacts Linux mingw64“
   herunterladen, oder so:

   ```sh
   gh run download <run-id> --name "ub artifacts Linux mingw64"
   ```

   Darin liegt `ja2-stracciatella_…_win-mingw64-cross.zip`. Das ZIP an einem eigenen Ort entpacken
   (nicht in den JA2- oder UB-Ordner); es enthält einen Ordner gleichen Namens mit `ja2.exe`,
   `ja2-launcher.exe`, den DLLs und dem Ordner `mods` mit `unfinished-business`.
2. **Daten:** Der JA2-Ordner (mit `Data`) und der UB-Ordner (mit `MAPS.SLF`) wie unter
   [Benötigte Daten](#benötigte-daten). Am einfachsten liegt der UB-Ordner als `Data-UB` neben
   `Data`; die Schreibung ist unter Windows egal. Pfade mit Leerzeichen, etwa
   `C:\Games\Unfinished Business\Data`, sind in Ordnung.
3. **Launcher:** `ja2-launcher.exe` starten und wie unter
   [Mit dem Launcher](#mit-dem-launcher-linux-windows-macos) einrichten: Reiter „Data“ mit dem
   JA2-Ordner und, wenn nicht `Data-UB` neben `Data`, dem UB-Ordner; Reiter „Play“ mit „Game:
   Unfinished Business“. Weil die Windows-Version ohne Konsole läuft, ist die Warnung des Launchers
   vor fehlenden UB-Daten der sichtbare Hinweis; startet das Spiel trotzdem nicht, steht der Grund
   in `ja2.log` (siehe Schritt 5).
4. **Videos (einmalig):** `tools/ub-convert-videos.sh` ist ein Bash-Skript und braucht `ffmpeg` mit
   Bink-Decoder und `python3`. Unter Windows gibt es drei Wege:
   - **WSL:** in einer WSL-Konsole (etwa Ubuntu) `ffmpeg` und `python3` installieren und das
     Skript aus einem Checkout dieses Repositorys mit dem Windows-Pfad unter `/mnt` aufrufen:

     ```sh
     tools/ub-convert-videos.sh "/mnt/c/Games/Unfinished Business/Data"
     ```

   - **Git for Windows (Git Bash, nicht ausprobiert):** `ffmpeg` mit Bink-Decoder und `python3`
     installieren und in den `PATH` legen, dann in der Git Bash
     `tools/ub-convert-videos.sh "/c/Games/Unfinished Business/Data"`. ffmpeg.org selbst bietet für
     Windows keine Programme an, sondern verweist auf Builds Dritter (etwa gyan.dev oder BtbN). Ob
     ein Build Bink liest, zeigt `ffmpeg -decoders`; das Skript prüft es selbst und bricht sonst
     mit einer Meldung ab. Liegt ffmpeg nicht im `PATH`, nennt
     `FFMPEG=/c/pfad/zu/ffmpeg.exe` das Programm. Das Skript ruft `python3` auf; der Installer von
     python.org legt nur `python.exe` und den Starter `py` an. Ein `python3` gibt es dann etwa mit
     einer Datei `python3` im `PATH`, die `exec py -3 "$@"` aufruft (`alias` reicht nicht, das Skript
     läuft in einer eigenen Bash). Wer das vermeiden will, nimmt WSL.
   - **Anderer Rechner:** Den UB-Ordner (oder nur `INTRO.SLF`) an einen Linux- oder Mac-Rechner
     kopieren, dort mit `--out /pfad/zu/ausgabe` umwandeln und den Ordner `intro` mit
     `intro.mpg` und `missileending.mpg` zurück in den UB-Datenordner kopieren.

   Die Videos spielt das Spiel aus dem Speicher (`pl_mpeg`), Windows braucht dafür nichts
   Zusätzliches. Fehlen sie, läuft das Spiel ohne sie.
5. **Einstellungen, Spielstände, Log:** `ja2.json` und `SavedGames` liegen im Ordner `JA2` unter
   `%APPDATA%` (ältere Installationen: `JA2` unter Dokumente, wird weiter benutzt, wenn nur dieser
   existiert). JA2 und UB teilen sich diese `ja2.json`; den Wechsel macht der Launcher. `ja2.log`
   schreibt das Spiel in den Temp-Ordner (`%TEMP%\ja2.log`, das vorige Log als
   `ja2.previous.log`).
6. **Windows Defender / SmartScreen:** `ja2.exe` und `ja2-launcher.exe` sind nicht signiert.
   SmartScreen warnt deshalb beim ersten Start („Weitere Informationen“ → „Trotzdem ausführen“).

Prüfliste auf dem Windows-Rechner (nur dort möglich, die CI hat keine Spieldaten):

- [ ] Launcher startet, Reiter „Play“ zeigt „Game:“, Reiter „Data“ den UB-Ordner.
- [ ] Ohne UB-Ordner bzw. ohne `MAPS.SLF` warnt der Launcher mit „Stop“/„Continue“.
- [ ] Neues UB-Spiel, der Trupp landet in H7; mit umgewandelten Videos läuft vorher der Absturz.
- [ ] Speichern und Laden.
- [ ] „Game: Jagged Alliance 2“ startet wieder JA2, andere Mods bleiben in der Liste.

## Unter macOS

Die macOS-Version ist dasselbe Spiel mit demselben Launcher (FLTK); es gibt keinen mac-eigenen
Code. Die CI des UB-Branchs baut sie nur auf Anfrage (Job `mac`, siehe [CI](#ci)), weil der Fork
seit Dezember 2026 keine macOS-Runner bekommt. **Bisher hat kein Lauf mit macOS gebaut: Ein
Bundle gibt es erst nach einem Lauf mit macOS.** Lokal ersetzt eine Syntaxprüfung mit clang 22
(`-Werror=narrowing`, `-Wshorten-64-to-32`) den fehlenden Mac.

1. **Bundle bauen und holen:** Auf GitHub unter Actions → UB CI → „Run workflow“ den Branch
   `feature/unfinished-business` wählen, „Build macOS too“ anhaken und den Runner wählen
   (`macos-15` baut für Apple-Silicon-Macs, `macos-15-intel` für Intel-Macs), oder so:

   ```sh
   gh workflow run ub-ci.yml --ref feature/unfinished-business -f macos=true -f mac_runner=macos-15
   gh run download <run-id> --name "ub artifacts macOS macos-15"
   ```

   Darin liegt `ja2-stracciatella_…_arm64.dmg` (bzw. `…_x86_64.dmg`). Der Schritt „Check bundle“
   des Laufs hat das `.dmg` schon eingehängt und geprüft: `JA2 Stracciatella.app` mit `ja2`,
   `ja2-launcher` und der Mod `unfinished-business` unter `Contents/Resources`, keine Originaldaten.
   Braucht ein Programm eine Bibliothek außerhalb von macOS und dem Bundle (etwa FLTK aus
   Homebrew), steht dort eine Warnung; dann startet der Launcher nur auf einem Mac mit derselben
   Bibliothek (`brew install fltk@1.3`).
2. **Installieren:** Das `.dmg` öffnen und `JA2 Stracciatella.app` in „Programme“ ziehen (nicht
   in den JA2- oder UB-Ordner).
3. **Gatekeeper:** Die App ist nicht signiert und nicht notariell beglaubigt. Beim ersten Start
   Rechtsklick auf die App → „Öffnen“ → „Öffnen“. Ab macOS 15 geht das nicht mehr: erst normal
   öffnen, die Meldung schließen, dann Systemeinstellungen → Datenschutz & Sicherheit → „Dennoch
   öffnen“. Ist die App als „beschädigt“ gemeldet (Quarantäne aus dem Download), hilft
   `xattr -dr com.apple.quarantine "/Applications/JA2 Stracciatella.app"`.
4. **Daten und Launcher:** Die App startet den Launcher. Einrichten wie unter
   [Mit dem Launcher](#mit-dem-launcher-linux-windows-macos): Reiter „Data“ mit dem JA2-Ordner
   (mit `Data`) und, wenn der UB-Ordner nicht als `Data-UB` neben `Data` liegt, dem UB-Ordner mit
   `MAPS.SLF`; Reiter „Play“ mit „Game: Unfinished Business“. Die Schreibung der Ordnernamen ist
   auf dem üblichen Dateisystem von macOS (APFS ohne Groß-/Kleinschreibung) egal.
5. **Videos (einmalig):** wie unter Linux mit `tools/ub-convert-videos.sh` aus einem Checkout
   dieses Repositorys; `ffmpeg` und `python3` kommen aus Homebrew (`brew install ffmpeg python`).
   Das ffmpeg von Homebrew liest Bink.
6. **Einstellungen, Spielstände, Log:** `ja2.json` und `SavedGames` liegen in `~/.ja2` (wie unter
   Linux; JA2 und UB teilen sich diese `ja2.json`, den Wechsel macht der Launcher). `ja2.log`
   schreibt das Spiel in den Temp-Ordner des Benutzers (`$TMPDIR/ja2.log`, im Terminal mit
   `open "$TMPDIR"` zu finden).

Prüfliste auf dem Mac (nur dort möglich):

- [ ] Die App startet nach dem Gatekeeper-Schritt den Launcher.
- [ ] Reiter „Play“ zeigt „Game:“, Reiter „Data“ den UB-Ordner; die Dateiauswahl des UB-Ordners
  öffnet sich.
- [ ] Ohne UB-Ordner bzw. ohne `MAPS.SLF` warnt der Launcher mit „Stop“/„Continue“.
- [ ] Neues UB-Spiel, der Trupp landet in H7; mit umgewandelten Videos läuft vorher der Absturz.
- [ ] Speichern und Laden.
- [ ] „Game: Jagged Alliance 2“ startet wieder JA2, andere Mods bleiben in der Liste.

## Auf Android

Die Android-Version baut die CI des UB-Branchs (siehe [CI](#ci)) als Debug-APK für vier ABIs; im
Fork fehlt der Schlüssel für ein Release-APK. Die JUnit-Tests des Launchers laufen in der CI,
gespielt ist die Android-Version damit noch nicht, das prüft die Liste am Ende dieses Abschnitts.

1. **APK holen:** Auf GitHub unter Actions → UB CI den letzten grünen Lauf von
   `feature/unfinished-business` öffnen und das Artefakt „ub artifacts Android“ herunterladen, oder
   so:

   ```sh
   gh run download <run-id> --name "ub artifacts Android"
   ```

   Darin liegt `ja2-stracciatella_…_android.apk`. Installieren mit `adb install -r <apk>` oder die
   Datei aufs Gerät kopieren und dort öffnen (Installation aus unbekannten Quellen erlauben). Ein
   Debug-APK ersetzt kein Release-APK aus einem anderen Kanal (andere Signatur): das vorher
   deinstallieren, Einstellungen und Spielstände im App-Ordner gehen dabei verloren.
2. **Daten:** Den JA2-Ordner (mit `Data`) aufs Gerät kopieren und den UB-Datenordner (mit
   `MAPS.SLF`) samt umgewandelter Videos (`intro/intro.mpg`, `intro/missileending.mpg`, am Rechner
   wie unter [Einrichten](#über-ja2json-ohne-launcher), Schritt 3, umgewandelt; Android hat kein
   ffmpeg) als `Data-UB` in denselben Spielordner, neben `Data`. Die Schreibung ist egal. Die Mod
   `unfinished-business` ist im APK, sie muss nicht kopiert werden.
3. **Launcher:** Reiter „Data“, unter „Original Jagged Alliance 2 Game Directory“ den Spielordner
   wählen. Darunter steht dann der Abschnitt „Unfinished Business“ mit dem UB-Ordner: „Data-UB in
   the game directory“, oder „Choose“ wählt einen Ordner anderswo („Use Data-UB“ nimmt die Wahl
   zurück). Findet der Launcher die UB-Daten (oder steht die Mod schon in `ja2.json`), erscheint
   dort die Auswahl des Spiels; „Unfinished Business“ wählen. Solange UB gewählt ist, bleibt die
   Auswahl sichtbar, „Jagged Alliance 2“ führt zurück. Ohne UB-Daten startet der Launcher wie bei
   JA2.
4. **Start:** „Start the game“. Fehlt der UB-Ordner oder `MAPS.SLF` darin, warnt der Launcher
   und nennt den geprüften Ordner („Cancel“ bricht ab, „Continue“ startet trotzdem). Bricht das Spiel mit einer Meldung ab,
   zeigt der Launcher sie danach in einem Dialog, der Reiter „Logs“ das ganze Log.
5. **Bedienung:** per Touch wie auf dem iPad (Tippen statt Klicken, Touch-Leiste in der Taktikansicht, siehe [Auf dem iPad](#auf-dem-ipad)).
   Fehlen die Videos, überspringt das Spiel sie. Das Spiel fragt auf Android nicht nach dem Spiel,
   die Wahl des Launchers steht in `ja2.json` (im App-Ordner) und gilt bis zur nächsten Änderung.
   Andere Einstellungen in `ja2.json`, die der Launcher nicht kennt, bleiben beim Speichern
   erhalten.

Prüfliste auf dem Android-Gerät (nur dort möglich, die CI hat keine Spieldaten und kein Gerät):

- [ ] APK installiert, Launcher startet; ohne UB-Daten zeigt der Abschnitt „Unfinished Business“
      nur den Ordner, keine Auswahl des Spiels.
- [ ] Mit `Data-UB` im Spielordner (oder einem mit „Choose“ gewählten UB-Ordner) erscheint die
      Auswahl; „Unfinished Business“ wählen. „Use Data-UB“ nimmt einen gewählten Ordner zurück.
- [ ] Ohne UB-Ordner bzw. ohne `MAPS.SLF` (anderen Ordner wählen) warnt der Launcher mit
      „Cancel“/„Continue“.
- [ ] Neues UB-Spiel, der Trupp landet in H7; mit umgewandelten Videos läuft vorher der Absturz.
- [ ] Touch-Leiste: Speichern und Laden.
- [ ] „Jagged Alliance 2“ wählen, einen JA2-Spielstand laden.

## Auf dem iPad

Die iPad-Version des UB-Branchs enthält JA2 und UB in einer App. Die Spieldaten sind nicht in der
App, sie kommen wie bei der iPad-Version ohne UB über die Dateien-App dazu.

1. **IPA holen:** Der Workflow `iOS` (`.github/workflows/ios.yml`) baut die unsignierte IPA nur auf
   Anfrage, weil macOS-Minuten teuer sind: auf GitHub unter Actions → iOS → „Run workflow“ mit dem
   Branch `feature/unfinished-business`, oder so:

   ```sh
   gh workflow run ios.yml --ref feature/unfinished-business
   ```

   Das Artefakt heißt `JA2-Stracciatella-iOS` und bleibt 7 Tage liegen. Ein Tag `ios-*` baut
   ebenfalls. Im Formular bzw. mit `-f runner=macos-15-intel` lässt sich der Runner
   wählen, falls einer der beiden gerade nicht verfügbar ist. Die IPA enthält außer dem Spiel nur
   freie Dateien von Stracciatella und des Forks (`externalized`, `mods` samt der Mod
   `unfinished-business` aus JSON und Lua, `unittests`), keine Daten von JA2 oder UB.

2. **Installieren** wie die iPad-Version ohne UB: Die IPA muss vor der Installation signiert werden,
   etwa mit Impactor, SideStore oder AltStore und einer kostenlosen Apple-ID (dann alle 7 Tage neu
   signieren) oder mit einem bezahlten Entwicklerkonto.

3. **Videos am Rechner umwandeln** (auf dem iPad gibt es kein ffmpeg): wie unter Einrichten,
   Schritt 3, mit `tools/ub-convert-videos.sh /pfad/zu/UB/data`. Danach liegen
   `intro/intro.mpg` und `intro/missileending.mpg` im UB-Datenordner. Wer mit `--out` umgewandelt
   hat, legt den Ordner `intro` von dort in den UB-Datenordner (bzw. in dessen Kopie).

4. **Daten kopieren:** In der Dateien-App unter „Auf meinem iPad“ → „JA2 Stracciatella“ (der Ordner
   der App) liegt wie bisher der Ordner `Data` von JA2. Den UB-Datenordner (der mit `MAPS.SLF`)
   samt `intro` daneben kopieren und in `Data-UB` umbenennen:

   ```text
   JA2 Stracciatella/
     Data/          JA2, wie bisher
     Data-UB/       UB, Inhalt des Ordners mit MAPS.SLF
       intro/
         intro.mpg
         missileending.mpg
       MAPS.SLF
       …
     Stracciatella/ Einstellungen und Spielstände, legt die App an
   ```

   Groß- und Kleinschreibung von `Data-UB` ist egal. Ein `ja2.json` braucht es dafür nicht.

5. **Starten:** Liegt `Data-UB` im Ordner der App, fragt die App beim ersten Start „Which game do
   you want to play? / Welches Spiel möchtest du spielen?“ mit den Knöpfen „Jagged Alliance 2“ und
   „Unfinished Business“. Dieselbe Frage kommt, wenn `unfinished_business_dir` in
   `Stracciatella/ja2.json` einen vorhandenen Ordner nennt; dann gilt dieser statt `Data-UB`. Die
   App merkt sich die Antwort und startet danach ohne Frage dieses Spiel. Ohne `Data-UB` kommt keine
   Frage, und JA2 startet wie bisher; die gemerkte Wahl bleibt dabei erhalten und gilt wieder,
   sobald `Data-UB` zurück ist. Steht die Mod `unfinished-business` in `Stracciatella/ja2.json`,
   startet UB ohne Frage, was auch immer gemerkt ist.

6. **Spiel wechseln:** In der Einstellungen-App des iPads unter „JA2 Stracciatella“ → „Spiel“
   (englisch „Game“) „Jagged Alliance 2“, „Unfinished Business“ oder „Beim nächsten Start fragen“
   wählen. Das gilt ab dem nächsten Start der App: läuft sie noch im Hintergrund, vorher im
   App-Umschalter nach oben wischen. „Beim nächsten Start fragen“ bringt die Frage einmal zurück,
   die neue Antwort merkt sich die App wieder. Die Einstellung steht nicht in `ja2.json`, sondern in
   den Einstellungen der App (iOS). Sie zeigt „Beim nächsten Start fragen“, solange die App noch
   nichts gemerkt hat.

**Wenn etwas fehlt:**

- Fehlen die Videos (kein `intro` in `Data-UB`), läuft UB ohne sie: kein Video beim Absturz und am
  Ende, sonst alles gleich.
- Liegt in `Data-UB` nicht der richtige Ordner (etwa der Ordner darüber statt des Ordners mit
  `MAPS.SLF`) oder ist er leer, kommt nach der Wahl „Unfinished Business“ eine Fehlermeldung, die
  „Unfinished Business data not found …“ und, nach einer Leerzeile, „Keine Daten von Unfinished
  Business …“ enthält, jeweils mit dem geprüften Ordner. Danach endet die App (mit einem
  Absturzbericht, wie bei jedem schweren Fehler). Weil die App sich „Unfinished Business“ gemerkt
  hat, kommt die Meldung bei jedem Start wieder: den Ordner richtig kopieren oder in der
  Einstellungen-App (Schritt 6) „Jagged Alliance 2“ wählen.
- Erscheint die Startfrage nicht und bleibt die App hängen, den Ordner `Data-UB` in der Dateien-App
  umbenennen (etwa in `Data-UB-aus`): Dann startet JA2 ohne Frage. Die Datei `Stracciatella/ja2.log`
  im Ordner der App aufheben, sie zeigt, wo der Start stehen blieb.

**Spielstände:** JA2 und UB speichern im selben Ordner `Stracciatella/SavedGames`. Schnell- und
Autospeicher sind getrennt (UB schreibt `UBQuickSave` und `UBAuto…`, JA2 `QuickSave` und `Auto…`),
die gewöhnlichen Plätze teilen sich beide Spiele. Die Liste zeigt die Spielstände beider Spiele
ohne Kennzeichnung; lädt man einen des anderen Spiels, lehnt das Spiel ihn mit einer Meldung ab,
und man bleibt im Ladebildschirm. Die Optionen (`Ja2.set`, etwa Lautstärken) gelten für beide
Spiele.

**Bedienung:** UB hat keine eigene Touch-Bedienung, es nutzt die der iPad-Version (Tippen statt
Klicken, die Touch-Leiste in der Taktikansicht). Die UB-eigenen Bildschirme sind in den
Selbsttests allein per Tipp geprüft (siehe [Touch-Modus](#touch-modus)):

| Bildschirm | Per Tipp |
|---|---|
| Hauptmenü von UB | „New Game“ |
| Absturzvideo | Tipp beendet das Video |
| Absturz, Aufstehen | Tipps ins Sichtfeld und auf Speichern/Laden der Touch-Leiste bewirken nichts, solange jemand liegt |
| Jerrys Meldung (Antenne) | OK |
| Jerry auf der Karte, kaputter Laptop, Sender bei Betty | OK, Laptop über den Ausschalter verlassen |
| Gebühr, „kann nicht zahlen“ (Biggens) | Ja/Nein/OK, Gesprächsmenü |
| Tex, Manuel | Gesprächsmenü |
| „Jemand anderes im Sektor“ | OK |
| Morris' Notiz | OK |
| Schaltpult, Raketenschalter | Ja |
| Abschied, Laptop am Ende, Abspann | Gesicht, Mail-Hinweis, Ausschalter, Abspann |
| Ablehnung eines fremden Spielstands | Platz, Laden, OK |

Die Sichtprüfung auf dem Gerät selbst steht noch aus:

- [ ] Frage beim ersten Start mit `Data-UB`, keine Frage ohne `Data-UB`
- [ ] Nach der Antwort startet die App ohne Frage das gewählte Spiel; die Einstellungen-App zeigt
      unter „JA2 Stracciatella“ → „Spiel“ die Wahl (Texte deutsch und englisch je nach Sprache des
      iPads), ein Wechsel dort gilt nach dem Beenden der App beim nächsten Start
- [ ] „Jagged Alliance 2“: JA2 wie ohne `Data-UB`, JA2-Spielstände laden
- [ ] „Unfinished Business“: Hauptmenü von UB, neues Spiel, Absturzvideo, Landung in H7
- [ ] falscher oder leerer `Data-UB` bei gemerktem UB: Meldung bei jedem Start, bis in der
  Einstellungen-App unter „JA2 Stracciatella“ → „Spiel“ JA2 gewählt oder `Data-UB` umbenannt ist
- [ ] Speichern und Schnellspeichern in beiden Spielen, fremder Spielstand wird abgelehnt
- [ ] die Bildschirme aus der Tabelle oben per Finger

## Sichtprüfung

Zu Fuß erreichbar sind die Sektoren H7 bis H11, I9 bis I13 und J11 bis J13. Von H7 aus geht es nur
nach Osten, nach H8. Alle anderen Sektoren lassen sich auf der Karte nicht auswählen. Tunnel und
Komplex (J14, K14, K15, L15) sind von J13 aus nur durch den Ventilator erreichbar (siehe unten),
dann geht es in der taktischen Ansicht weiter.

- [ ] Ein neues Spiel beginnt ohne das Arulco-Intro.
- [ ] Söldner lassen sich anheuern, eine medizinische Kaution verlangt niemand.
- [ ] A.I.M., Seite eines Söldners: Statt der Preise für einen Tag, eine und zwei Wochen steht ein
  Preis da, statt des Preises für die Ausrüstung „Mit Ausrüstung“. In der Videokonferenz gibt es je
  einen Knopf „Einmalig“ und „Mit Ausrüstung“ (Englisch „One-time fee“ und „Gear included“).
  Achten auf: Beide Beschriftungen passen in ihre Knöpfe, nichts ist abgeschnitten. Die Seite der
  Regeln von A.I.M. hat die drei zusätzlichen Absätze von UB.
- [ ] M.E.R.C. ist ab Tag 1 als Lesezeichen da, ohne E-Mail von Speck. Auf der Startseite fehlen der
  Knopf und das Feld des Kontos. Achten auf: Die leere Stelle sieht nicht kaputt aus (das
  Original hat dort einen Text, der hier fehlt).
- [ ] M.E.R.C., Akten: Alle Söldner sind da, am Ende Gaston und Stogie mit Bild und Lebenslauf. Neben
  dem Preis steht „Einmalig:“ (Englisch „One-time fee:“). Achten auf: Die Beschriftung passt in
  ihre Spalte. Anheuern zieht die Gebühr sofort ab, reicht das Geld nicht, springt der Laptop
  zurück zu Speck, und er sagt, dass das Geld nicht reicht (Zitat 86).
- [ ] Speck (Ton an): Beim ersten Besuch spielt seine neue Einführung von UB (sieben Zitate, Gaston
  und Stogie werden genannt), danach bei jedem Öffnen des Laptops ein kurzer Gruß (83, 84 wenn
  schon jemand von M.E.R.C. im Team ist), nie etwas über Konto, Schulden oder Pleite. Nach dem ersten Anheuern wirbt er für Flo (bei Gaston) oder Biff (bei
  Stogie) und sagt zweimal etwas Zusätzliches, das nach weiterem Anheuern, auch nach Speichern und
  Laden, nicht wiederkommt. Nach dem Reparieren des Laptops (Bettys Sender) begrüßt er den Spieler
  beim ersten Besuch ein zweites Mal (sechs Zitate, 88 bis 93), danach wieder kurz. Achten auf: Ton
  und Untertitel passen zusammen.
- [ ] Karte: Ein Söldner von A.I.M. oder M.E.R.C. zeigt statt des Vertragsendes die Tage seit dem
  Anheuern und als Kosten die einmalige Gebühr. Im Laptop unter Personal steht bei Vertrag und
  Tagessatz „N/A“.
- [ ] Einen Söldner anheuern und vor seiner Ankunft auf der Karte entlassen: Die Gebühr kommt
  zurück (bei M.E.R.C. 10 Dollar weniger), keine Frage nach der Ausrüstung. Eine E-Mail von A.I.M.
  bzw. von Speck (Erstattung) nennt den Söldner mit Namen. Achten auf: Im Betreff und im Text steht
  der Name, nirgends „$MERCNAME$“, und es kommt genau eine Mail je Entlassung.
- [ ] Posteingang beim Spielstart (Laptop, E-Mail): drei Mails, Enricos Hilferuf, ein Angebot von
  A.I.M. und die Einführung von I.M.P. mit dem Code. Nichts von Speck, nichts über Bobby Ray's, die
  Versicherung oder Arulco. Achten auf: Die Texte sind die von UB, ganz zu lesen und ohne Reste von
  JA2. Enricos Mail öffnen setzt kein Lesezeichen für I.M.P., die Einführung von I.M.P. setzt es. Speichern
  und Laden lässt den Posteingang gleich.
- [ ] I.M.P.: Den Code aus der Mail (GP97SL) auf der Seite eingeben. Er wird angenommen, der alte
  Code von JA2 (XEP624) nicht. Nach dem Anheuern kommt keine Mail mit dem Ergebnis, und wer keinen
  I.M.P.-Söldner erstellt, bekommt wie in JA2 nach einigen Tagen eine Erinnerung (UB-Text).
- [ ] Einen Söldner ab Spalte 14 (Tunnel, Komplex) entlassen: Nach der Ja/Nein-Frage kommt die
  Meldung „So weit im Osten verlässt dieser Söldner das Team nicht.“, und er bleibt. Achten auf:
  Die Meldung ist ganz zu lesen.
- [ ] Spielbeginn auf der Karte (neues Spiel, Söldner anheuern, Laptop schließen): Jerry begrüßt
  den Trupp mit Bild und Ton. Mit mehr als 6 Söldnern lässt er die Zeit nicht laufen und sagt
  warum, mit weniger als 6 fragt er einmal nach. Auf 6 aufstocken und zur Karte zurückkommen: Er
  sagt, dass es eine volle Ladung ist. Achten auf: Jerrys Gesicht und Text passen zum Ton, die
  Karte bleibt bedienbar, Söldner lassen sich vor dem Flug entlassen.
- [ ] Zeit laufen lassen: Jerry sagt, dass es losgeht, dann spielt das Video des Absturzes mit Ton,
  mittig im Bild, oben und unten schwarz. Beim nächsten Zeitraffer und nach dem Laden eines
  Spielstands kommt das Video nicht wieder.
- [ ] Ein neues Spiel, beim Video des Absturzes eine Taste drücken oder klicken: Das Video bricht
  ab, der Ton verstummt sofort, der Trupp liegt in H7.
- [ ] Absturz in H7: Die Söldner liegen neben dem Wrack am Boden, verletzt, und stehen nach und nach
  auf; Gaston, Stogie und der eigene Charakter sagen dabei etwas, die anderen fluchen. Bis alle
  stehen, reagiert die Bedienung nicht (auch nicht M, Speichern, Laden, Optionen). Jerry liegt
  ebenfalls dort und steht als Letzter auf, dabei knackt hörbar die Antenne. Achten auf: Niemand
  bleibt liegen, die Liegeposen sehen nicht kaputt aus, danach ist die Bedienung frei.
- [ ] Kurz danach meldet ein Fenster, dass die Antenne des Laptops kaputt ist. **Den deutschen
  Wortlaut prüfen:** „… hört es unter Jerry knacken, als er aufsteht. Das war die Antenne Ihres
  Laptops.“ Nach OK erzählt Jerry, die Söldner antworten, einer findet es eine lahme Ausrede, etwas
  später friert einer, dann sagen sie, was sie voneinander halten.
- [ ] Laptop nach dem Absturz: Jede Seite (A.I.M., M.E.R.C., I.M.P., Bestatter, Blumen) zeigt nur
  den kaputten Link, niemand lässt sich anheuern. E-Mails lassen sich lesen.
- [ ] Bettys Sender (I10, Betty ansprechen, Handel): Den Laptop-Sender kaufen. Ein Fenster sagt, dass
  er in den Laptop eingebaut ist; er liegt danach nicht im Angebot oder Inventar. **Den deutschen
  Wortlaut prüfen:** „Sie bauen Bettys Sender in Ihren Laptop ein. Er kommt wieder ins Internet.“
  Beim Verlassen des Handels sagt ein Söldner einmal etwas dazu. Danach öffnen alle Seiten wieder,
  wartende Antworten von A.I.M. kommen.
- [ ] Nach der Reparatur einen Söldner anheuern: Das Fenster nennt Ankunftstag, Uhrzeit und Sektor.
  Er kommt ohne Hubschrauber am Nordrand von H7 an. Einer von A.I.M. bringt ein Kampfmesser mit,
  einer von M.E.R.C. Schirm, Feldflasche, Uhr und Messer.
- [ ] Posteingang nach der Reparatur: Pilot vermisst, Kontakt aufnehmen (Enrico), zwei Mails von
  A.I.M., eine von M.E.R.C., Enricos Mail über Manuel (nur mit Manuel im Team) und Miguels Hallo, danach die wartenden Mails. **Absender Miguel:** In
  der Liste und im Kopf der Mail steht „Miguel Cordona“, die Sortierung nach Absender ordnet ihn
  richtig ein. „Kontakt aufnehmen“ öffnen: Zwei bis vier Stunden später kommt Enricos „Verstanden“,
  einmal. Wer J11 oder I12 vorher betreten hat, bekommt gleich danach Miguels Entschuldigung.
  Achten auf: Alle Texte sind ganz zu lesen, ohne Reste von JA2.
- [ ] Bettys Blutkatzen (I10): Alle töten. Ein Söldner sagt etwas dazu, Betty hat sofort
  Verbandszeug und Medikits, auch am nächsten Tag. Mit Betty reden: Die Quest ist im Verlauf erledigt.
- [ ] Raul (I11): Der erste Handel bringt zwei Sprüche über die Muskete. Die Muskete (Hand Cannon)
  anbieten: Er will sie für 1 Dollar, nach dem Zurücknehmen für 100. Nach dem Verkauf
  kostet die Barrett die Hälfte.
- [ ] **Rauls Explosion:** Raul mehrmals bedrohen, bis er sich in die Luft sprengt. Achten auf: Die
  Explosion ist auf seinem Feld zu sehen und zu hören, Raul stirbt, an seinem Platz liegt nichts,
  zwei Söldner reden darüber. Wird Raul anders getötet, liegen seine Ware und sein Geld mit Fallen da.
- [ ] **Manuel:** Ein neues Spiel, zuerst H10 betreten: Manuel steht dort, I9 bleibt ohne ihn (in
  einem zweiten Spiel umgekehrt). Mit ihm reden und den Sektor ohne ihn verlassen: Er ist danach
  fort. Anwerben bringt die Sprüche der Söldner von UB, zuletzt seinen.
- [ ] **Tex' Vorstellung (I10):** Freundlich mit Betty reden: Aus der Toilette ist die Spülung zu
  hören, Tex kommt heraus und geht zu Betty, die beiden stellen ihn vor. Achten auf: Er geht flüssig,
  ohne zu hängen, die Oberfläche ist während der Vorstellung gesperrt und danach wieder frei.
- [ ] **Tex anwerben** (nach dem Kauf eines Tex-Videos bei Betty): Er legt seine Tarnung an. Achten
  auf: Das große Gesicht im Gespräch und im Team zeigt die Tarnung, Augen und Mund sitzen an der
  richtigen Stelle und bewegen sich; der Soldat auf der Karte ist getarnt.
- [ ] **Biggens' Frage (I13):** Ihn zum Anwerben überreden. Die Frage nennt die einmalige Gebühr, nicht
  einen Tagessatz. Mit zu wenig Geld „Ja“: ein OK-Fenster sagt, dass das Geld nicht reicht, danach
  wird Biggens feindlich. **Den Wortlaut beider Fenster auf Deutsch und Englisch prüfen.** Mit genug
  Geld: Das Konto sinkt genau um die Gebühr, Biggens ist im Team.
- [ ] **Biggens' Bomben (I13):** Ohne ihn im Team zur Mine gehen: Er warnt, der Söldner bleibt stehen,
  die Ausgänge in die Mine sind gesperrt. Lässt man ihn zu seinem Platz laufen, zündet er die
  Bomben. Achten auf: Die Explosionen sind zu sehen und zu hören, der Eingang ist danach mit Schutt
  verschüttet (auch nach Speichern, Laden und erneutem Betreten), und in I13-1 endet der Gang im
  Schutt, ohne Ausgang nach oben.
- [ ] Alle Söldner sterben lassen, solange der Laptop kaputt ist: Nach einer Weile meldet die Karte,
  dass niemand mehr angeheuert werden kann. **Den deutschen Wortlaut prüfen.**
- [ ] Beide Videos: Bild und Ton laufen gleich schnell und bis zum Ende, ohne Ruckeln, Streifen
  oder Farbfehler. Ohne umgewandelte Videos kommt keins, und das Spiel läuft weiter.
- [ ] I.M.P. (Laptop, Seite „I.M.P.“): Nach dem Namen folgen Porträt, Stimme, Fähigkeiten und
  Eigenschaften, in dieser Reihenfolge. Auf der Hauptseite sind die vier Knöpfe in dieser Reihenfolge
  angeordnet, fertige Teile zeigen ihr Symbol, noch nicht freigegebene sind abgedeckt. Der Hinweis
  nennt den nächsten Schritt. Achten auf: Jeder Hinweis passt in sein Feld, nichts ist abgeschnitten
  (Englisch und Deutsch). Die Stimmenseite hat vier Stimmen für Männer (Frauen drei), bei Stimme 4
  spielt die Probe. Es gibt keinen Fragebogen. Der fertige Söldner hat Stufe 4 und eine Calico 950
  in der Hand, ohne Magazin.
- [ ] Händler (Raul in I11, Betty in I10: Sektor betreten, den Händler ansprechen): Der Handelsbildschirm öffnet sich, und beide kaufen und verkaufen.
  Achten auf: Raul bietet Munition, Waffen und Zubehör an, darunter genau eine Barrett (nach dem
  Kauf kommt auch nach Tagen und nach Speichern und Laden keine zweite), Betty Verpflegung, Kleinkram
  und Medizin. Bettys Verbandszeug und Medikits fehlen, bis ihre Blutkatzen in I10 tot sind, ein Tex-Video-Satz und
  der Laptop-Sender sind von Anfang an da und bleiben es (nur simulierte Kunden kaufen sie nie),
  ebenso ein Heft (PORNOS). Die Preise
  sind sinnvoll (Raul verlangt das 1,8-fache, Betty zahlt das 0,75-fache des Werts), das Wechselgeld
  stimmt, die Kasse nimmt beim Kaufen zu und beim Verkaufen ab. Gebrauchte Ware hat 40 bis 89 %
  Zustand, die Barrett ist neu.
- [ ] Die Karte zeigt nur die UB-Sektoren mit ihren Namen, Varrez als einzige Stadt und keine Minen.
- [ ] Der Trupp kann nach H8 gehen und trifft dort auf Gegner.
- [ ] Ohne Gegner geht der Trupp von H7 über H8, H9, I9, I10, I11, I12 und J12 nach J13.
- [ ] Der Milizknopf auf der Karte ist abgeschaltet. Bobby Ray's und die Versicherung zeigen im
  Laptop die Seite „nicht gefunden“.
- [ ] Die Landezone lässt sich nur in einen Sektor legen, der dem Spieler gehört.
- [ ] Eine Woche warten: keine Zwischensequenz, keine weitere E-Mail von Enrico. Gegnertrupps sind nur
  unterwegs, wenn sie einen Sektor des Spielers angreifen.
- [ ] Nach der Landung in H7 bleiben und die Zeit laufen lassen: Um 7:10 Uhr greifen Gegner aus H8
  an. Das geschieht nur, solange H7 geladen ist und Söldner dort stehen, und wieder jeden Morgen,
  solange H8 mehr als einen Soldaten einer Sorte hat.
- [ ] H8 einnehmen und dort warten: Angriffe auf einen eingenommenen Sektor kommen nach einem halben
  bis zwei Tagen, auf schwer am schnellsten. Sie kommen nur, wenn der Trupp stehen bleibt: Jede
  Bewegung setzt die Wartezeit zurück.
- [ ] Einen eingenommenen Sektor verlassen und warten: Die Gegner nehmen ihn ein. Kehrt der Trupp
  zurück, sind die meisten Gegner wie vorher (in H9 kann einer der 20 Elitesoldaten neu sein, siehe
  [progress.md](progress.md)).
- [ ] Speichern und Laden klappt, danach steht der Trupp wie vorher da.
- [ ] J13, Ventilator: Im Rundenkampf genügt es, die Gegner bis auf höchstens zwei der vier
  markierten (nahe dem Ventilator) zu töten. Dann sieht der angehaltene Ventilator anders aus als
  der laufende, und der Trupp kann über das Feld 10979 in den Tunnel J14-1. Nach zwei Zügen (auf
  schwer einem) und am Ende des Kampfes läuft er wieder, und der Durchgang ist weg. Diese Grafik
  (Untertyp 7) hat bisher niemand im Spiel angesehen, nur die Selbsttests prüfen den Zustand.
  Achten auf: Der Ventilator ist nicht halb gezeichnet oder verdeckt Söldner, und der Durchgang
  lässt sich anklicken.
- [ ] J13, Sprengung: Sprengstoff am Ventilator beschädigt oder zerstört ihn (ein schwacher
  beschädigt ihn nur, die Grafik bleibt). Der Durchgang bleibt dauerhaft offen,
  auch nach Speichern, Laden und Verlassen des Sektors. Im Tunnel stehen dann Gegner.
- [ ] J13, Zaun: Wer den Zaun am Kraftwerk durchschneidet, bekommt einen Stromschlag.
- [ ] Tunnel: Von J14-1 geht es am Südrand nach K14-1. Das klappt nur, wenn der ganze Trupp am Rand
  steht (ein Söldner allein braucht einen eigenen Trupp).
- [ ] Tor in K14-1 (Feld 4742): Es ist verschlossen, einen Schlüssel gibt es nicht. Treten öffnet
  es nach einem oder mehreren Versuchen. Dahinter führt ein Ausgang nach K15-1. Wurde das Tor
  getreten oder im Tunnel etwas gesprengt, warten beim ersten Betreten von K15-1 bis zu drei Gegner
  nahe der Ankunft.
- [ ] Befestigte Tür in K15-1 (das große Tor, Feld 11419): Sie lässt sich nicht von Hand öffnen und
  versperrt den Weg nach K15-2. Über den Ausgang nach K15 hinauf, dort den Schalter auf Feld 12439
  benutzen, zurück nach K15-1: Die Tür ist offen. Achten auf: Das offene Tor sieht offen aus, und
  man kommt hindurch. Gegner gehen nie durch die geschlossene Tür.
- [ ] Weiter durch K15-2, über den Südrand nach L15-2 und den Ausgang nach L15-3.
- [ ] Angriff im Untergrund: K15-1 einnehmen, nicht weiter vorrücken und dort warten. Nach einem
  halben bis zwei Tagen erscheint sofort die Kampfvorschau, ohne Rückzug und ohne automatische
  Berechnung. Im Kampf kommen die Angreifer von oben (gehört K15 dem Spieler, von unten am großen
  Tor) und suchen den Trupp.
- [ ] L15-3, Morris: Er steht auf Feld 14752, mit Namen und Ausrüstung aus seinem UB-Profil
  (Barrett, eine Notiz). Stirbt er, liegt seine Notiz auf seinem Feld, sobald ein Söldner es sieht.
  Achten auf: Die Notiz hat Namen und Bild, auch auf dem Boden und in der Tasche.
- [ ] Notiz aufheben, nur Söldner von A.I.M. im Trupp: Ein Textfenster erscheint (eigener Wortlaut,
  Deutsch oder Englisch). Danach zeigt ein Zeiger auf das Schaltpult, außerhalb des Kampfes nach 3
  Sekunden ein zweiter auf Feld 14744. Weitergeben oder fallen lassen und wieder aufheben zeigt das Fenster nicht noch einmal.
- [ ] Schaltpult: Nach dem Fenster ist es offen und der Schalter auf Feld 15231 sichtbar. Achten
  auf: Das offene Pult sieht offen aus, der Schalter lässt sich anklicken. Das bleibt so nach
  Speichern, Laden und erneutem Betreten von L15-3.
- [ ] Schalter benutzen (Ja auf die Frage): Die Aufzugtüren gehen auf, die Söldner laufen hin, die
  Oberfläche ist gesperrt. Nach etwa 2 Sekunden blendet der Bildschirm aus, auch im Rundenkampf.
  Speichern und Karte gehen in dieser Zeit nicht.
- [ ] Ende: Das Video der Raketen spielt (mit Ton, eine Taste bricht es ab), ohne Video geht es
  gleich weiter. Dann blendet K16 ein, dort stehen die Söldner aus K15 und L15. Söldner in
  anderen Sektoren fehlen dort. Achten auf: Texte, Hintergrund und Gesichter des Abspanns passen
  (Hintergrund und Lage der Gesichter sind die von JA2).
- [ ] Abschied (seit 5f, Ton an): Nach etwa 2 Sekunden in K16 verabschieden sich die Söldner, erst
  die mit den Sprüchen von UB, dann alle, auch die in anderen Sektoren. Achten auf: Ton und
  Untertitel passen, das Gesicht im Popup zeigt beim Sprechen keine Hervorhebung und keine
  Gegnerzahl (Rahmen und Zahl der Taktikansicht), ein Tippen auf das Gesicht oder RÜCKTASTE beendet einen Spruch, das Ende geht danach
  weiter, nie zur Karte.
- [ ] Laptop am Ende (Laptop repariert): Der Laptop öffnet sich mit einer neuen Mail von Enrico
  (Glückwunsch, je nach Manuel eine von drei Fassungen). Mails und Seiten lassen sich ansehen,
  Speichern geht nicht. ESC oder der Netzschalter (auch per Tippen) führt zum Abspann von UB, ESC
  oder Tippen dort ins Hauptmenü. Ein neues Spiel danach verhält sich normal (Laptop führt zur Karte).
- [ ] Abspann ohne Laptop (Laptop noch kaputt): Statt des Laptops kommt gleich der Abspann, er
  beginnt mit dem Text aus `NOLAPTOP.EDT` und geht an dessen Ende in den gewöhnlichen Abspann über,
  ohne die laufenden Zeilen zu löschen. Achten auf: Tempo, Farben und Abstände beider Teile, der
  Wechsel sieht sauber aus; ESC oder Tippen im ersten Teil wechselt nur, ein zweites Mal führt ins
  Hauptmenü. Der Abspann aus dem Hauptmenü danach ist der gewöhnliche.
- [ ] Laptop, Verlauf: Start und Ende der Quest „Raketen zerstören“ stehen mit UB-Text da.
- [ ] Gegenstände: Gefallene Gegner und Morris in L15-3 lassen ihre Waffen liegen.
  Neue Waffen haben im Inventar und in der Beschreibung Bild und UB-Namen und zeigen auf dem
  Boden ein Waffenbild. Achten auf: Filme, Uhr, Feldflasche und Kanonenkugel zeigen auf dem Boden
  ein fremdes Bild, das tat auch das Original.
- [ ] Sobald es Hand Cannon und Leuchtgranate im Spiel gibt (die Leuchtgranate gibt es seit 4e bei
  Raul): Die Hand Cannon schießt mit eigenem Ton und ohne Flammen, Nachladen dauert doppelt so lange. Die Leuchtgranate
  passt in den Granatwerfer, zischt beim Aufschlag und leuchtet wie ein Knicklicht.
- [ ] Sprüche der Söldner (seit 5e, Ton an, mit dem eigenen Charakter, Gaston oder Stogie im
  Trupp): Beim ersten Betreten von H9, I9 oder H10, I10, J13 und J14-1 sagt ein Söldner nach 2
  Sekunden etwas, beim ersten Gegner in I9 oder H10 einen eigenen Satz, über jede neue Waffe von UB
  einmal etwas, in H8 fünf Stunden nach der Einnahme eine Warnung. Achten auf: Ton und Untertitel
  passen zusammen, kein Satz kommt zweimal, mit nur Söldnern von A.I.M. sagt niemand etwas davon.
- [ ] J13 mit stehendem Ventilator: Ein Alarm läutet alle 4 Sekunden, beim zweiten Läuten sagt ein
  Söldner etwas (nicht, wenn Biggens den Ventilator beim Betreten erklärt hat). Am Ventilator, nach
  der Sprengung, am Tor in K14-1 (ohne Drahtschere), an der befestigten Tür, am Schalter in K15 und
  nach dem letzten Gegner in K15 kommen Hinweise.
- [ ] L15-3, Morris' Gespräch: Sieht ein Söldner mit den Sprüchen von UB Morris, spricht Morris ihn
  im Gesprächsmenü an; nach dem Schließen antworten die Söldner, und Morris wird feindlich. Verletzt
  er einen Söldner, droht er ihm in seinem nächsten Zug; stirbt er, sagt ein Söldner etwas.
- [ ] Notiz vorgelesen: Hebt ein Söldner mit den Sprüchen von UB die Notiz auf, liest er sie vor,
  danach zeigen die Zeiger auf das Pult (kein Textfenster). Hebt sie ein Söldner von A.I.M. auf,
  bittet der andere darum.
- [ ] Nach einem gewonnenen Gefecht kommt das Fenster „jemand ist noch im Sektor“ nur in Manuels
  Sektor, solange er nicht angeworben ist, nicht mehr in H7. Jerry ist fort, wenn der Trupp nach H7
  zurückkommt.
- [ ] Ventilator hören (seit 5g, Ton an): In J13 brummt der laufende Ventilator, auch leise
  gestellt noch hörbar. Hält er im Kampf an, verstummt er, läuft er wieder an, ist er wieder da. Im
  Tunnel J14-1 ist er zu hören, ob er läuft oder steht. Nach der Sprengung ist er nirgends mehr zu
  hören. Achten auf: nie zwei Geräusche übereinander (Laden in J13, nach J14-1 und zurück).
- [ ] Zeichnen der Söldner am Ventilator (weggelassen, PATCH025/041 bis 044, nur ansehen): Steht ein
  Söldner vor oder hinter dem Ventilator in J13, wird er richtig verdeckt? Wie sieht der angehaltene
  Ventilator aus? Stört etwas, wird es eine eigene Etappe.
- [ ] Zivilisten in I9, I10 und I11 (seit 5g): keine Kinder, nur vier Arten von Zivilisten. Ein
  angeklickter Zivilist sagt einen Satz von UB, ob neutral, feindlich oder verletzt; das Textfenster
  verschwindet nach der Lesezeit oder auf Tippen und blockiert sonst nichts. Werden die Bürger von
  I10 oder I11 feindlich, können einige mit Steinen werfen. Achten auf: Wurf und Animation sehen
  richtig aus, nichts hängt.
- [ ] Gegenstände auf dem Boden in I13-1 und J13-1 (seit 5g wie das Original aus Tileset 0):
  Manche neue Waffen und Gegenstände zeigen dort wie im Original das erste Bild ihrer Gruppe.
- [ ] Hauptmenü (seit 5g): das Bild von UB statt des Hintergrunds und Logos von JA2, die Knöpfe
  sitzen darauf richtig. Karte: Nach dem ersten Besuch in J13 zeigt die Strategiekarte dort das
  Symbol des Kraftwerks. Treppen im Komplex: Hinauf nach K15-1, K15-2 oder L15-2 zeigt der
  Ladebildschirm eine Treppe, hinab den Keller.
- [ ] Abgang (seit 5g): Geht ein Söldner, kommt kein Fenster, seine Ausrüstung liegt in seinem
  Sektor, das Spiel läuft weiter.
- [ ] Laptop, Dateien (seit 5g): Enricos Akte erzählt von Tracona, mit der Karte von Tracona und
  ohne Familienbilder.

Schnellladen tut nichts, bis einmal ein Ladebildschirm offen war. Das ist ein Fehler, den JA2 auch
ohne UB hat.

## Selbsttest

`tools/selftest.sh` startet das Spiel ohne Fenster und Ton mit den Originaldaten und eigenem,
temporärem `HOME`. Der Build braucht `WITH_UNITTESTS=ON`. Ohne das Skript laufen die Tests nicht,
denn sie überschreiben Spielstände. Scheitert ein Test, bleibt sein Spielprotokoll im Ordner
`selftest-tmp` des Builds (oder in `SELFTEST_TMP`). Darin steht jede Phase des Tests mit Bild und
Spielzeit, und am Ende der Zustand des Spiels beim Fehlschlag (auch beim Ablauf der Frist):
Bildschirm, Phase und ihre Dauer, Pause und ihre Sperre mit Grund, Zeitraffer,
Dialogwarteschlange, sprechendes Gesicht, Gespräch und Meldungsfenster.

```sh
BUILD=/pfad/zum/build
JA2=/pfad/zu/JA2
UB=/pfad/zu/UB/data
SAVE=/pfad/zu/SavedGames/Auto01.sav

# Mit UB
tools/selftest.sh $BUILD $JA2 $UB boot
tools/selftest.sh $BUILD $JA2 $UB mainmenu
tools/selftest.sh $BUILD $JA2 $UB maps
tools/selftest.sh $BUILD $JA2 $UB mapsurvey
tools/selftest.sh $BUILD $JA2 $UB newgame
tools/selftest.sh $BUILD $JA2 $UB history
tools/selftest.sh $BUILD $JA2 $UB profiles
tools/selftest.sh $BUILD $JA2 $UB items
tools/selftest.sh $BUILD $JA2 $UB flashitems
tools/selftest.sh $BUILD $JA2 $UB characters
tools/selftest.sh $BUILD $JA2 $UB shooting
tools/selftest.sh $BUILD $JA2 $UB saveload $SAVE
tools/selftest.sh $BUILD $JA2 $UB saveload-prelanding
tools/selftest.sh $BUILD $JA2 $UB ubsave
tools/selftest.sh $BUILD $JA2 $UB migration
tools/selftest.sh $BUILD $JA2 $UB mercleaves
tools/selftest.sh $BUILD $JA2 $UB p2rules
tools/selftest.sh $BUILD $JA2 $UB firstbattle
tools/selftest.sh $BUILD $JA2 $UB world
tools/selftest.sh $BUILD $JA2 $UB takesector
tools/selftest.sh $BUILD $JA2 $UB quietweek
tools/selftest.sh $BUILD $JA2 $UB alldown
tools/selftest.sh $BUILD $JA2 $UB economy
tools/selftest.sh $BUILD $JA2 $UB dealers
tools/selftest.sh $BUILD $JA2 $UB sectors
tools/selftest.sh $BUILD $JA2 $UB sectors-hard
tools/selftest.sh $BUILD $JA2 $UB march
tools/selftest.sh $BUILD $JA2 $UB counterattack
tools/selftest.sh $BUILD $JA2 $UB attack-travelling
tools/selftest.sh $BUILD $JA2 $UB attack-saveload
tools/selftest.sh $BUILD $JA2 $UB attack-edge
tools/selftest.sh $BUILD $JA2 $UB attack-i11
tools/selftest.sh $BUILD $JA2 $UB h7attack
tools/selftest.sh $BUILD $JA2 $UB h7attack-travelling
tools/selftest.sh $BUILD $JA2 $UB trade-before-battle
tools/selftest.sh $BUILD $JA2 $UB strength
tools/selftest.sh $BUILD $JA2 $UB strength-hard
tools/selftest.sh $BUILD $JA2 $UB fan
tools/selftest.sh $BUILD $JA2 $UB fan-hard
tools/selftest.sh $BUILD $JA2 $UB fanblast
tools/selftest.sh $BUILD $JA2 $UB gate
tools/selftest.sh $BUILD $JA2 $UB fortifieddoor
tools/selftest.sh $BUILD $JA2 $UB complex
tools/selftest.sh $BUILD $JA2 $UB undergroundgroup
tools/selftest.sh $BUILD $JA2 $UB autoresolve-retreat
tools/selftest.sh $BUILD $JA2 $UB detailplacements
tools/selftest.sh $BUILD $JA2 $UB attack-k15-1
tools/selftest.sh $BUILD $JA2 $UB attack-l15-2
tools/selftest.sh $BUILD $JA2 $UB attack-underground-empty
tools/selftest.sh $BUILD $JA2 $UB attack-underground-saveload
tools/selftest.sh $BUILD $JA2 $UB complexwalk
tools/selftest.sh $BUILD $JA2 $UB morris
tools/selftest.sh $BUILD $JA2 $UB controlpanel
tools/selftest.sh $BUILD $JA2 $UB missileswitch
tools/selftest.sh $BUILD $JA2 $UB ending
tools/selftest.sh $BUILD $JA2 $UB ending-video
tools/selftest.sh $BUILD $JA2 $UB ending-missing
tools/selftest.sh $BUILD $JA2 $UB helicrash
tools/selftest.sh $BUILD $JA2 $UB hiring
tools/selftest.sh $BUILD $JA2 $UB hiring-speck
tools/selftest.sh $BUILD $JA2 $UB imp
tools/selftest.sh $BUILD $JA2 $UB emails
tools/selftest.sh $BUILD $JA2 $UB files
tools/selftest.sh $BUILD $JA2 $UB dialogue
tools/selftest.sh $BUILD $JA2 $UB quotes
tools/selftest.sh $BUILD $JA2 $UB bloodcats-betty
tools/selftest.sh $BUILD $JA2 $UB raul-suicide
tools/selftest.sh $BUILD $JA2 $UB crashscene
tools/selftest.sh $BUILD $JA2 $UB jerrymap
tools/selftest.sh $BUILD $JA2 $UB laptopquest
tools/selftest.sh $BUILD $JA2 $UB recruit
tools/selftest.sh $BUILD $JA2 $UB tex
tools/selftest.sh $BUILD $JA2 $UB biggens-bombs

# Erst UB, dann JA2 mit dem Spielstand von UB
tools/selftest.sh $BUILD $JA2 $UB ubsave-refused

# Neustart mit Spielständen beider Spiele in einem Ordner (vier Läufe)
tools/selftest.sh $BUILD $JA2 $UB restart

# UB gewählt, aber der UB-Ordner ist leer (braucht keine UB-Daten)
tools/selftest.sh $BUILD $JA2 $UB ub-data-missing

# Gegenprobe mit reinem JA2
tools/selftest.sh $BUILD $JA2 - boot
tools/selftest.sh $BUILD $JA2 - mainmenu
tools/selftest.sh $BUILD $JA2 - newgame
tools/selftest.sh $BUILD $JA2 - history
tools/selftest.sh $BUILD $JA2 - profiles
tools/selftest.sh $BUILD $JA2 - items
tools/selftest.sh $BUILD $JA2 - flashitems
tools/selftest.sh $BUILD $JA2 - characters
tools/selftest.sh $BUILD $JA2 - shooting
tools/selftest.sh $BUILD $JA2 - load $SAVE
tools/selftest.sh $BUILD $JA2 - saveload-prelanding
tools/selftest.sh $BUILD $JA2 - mercleaves
tools/selftest.sh $BUILD $JA2 - p2rules
tools/selftest.sh $BUILD $JA2 - firstbattle
tools/selftest.sh $BUILD $JA2 - world
tools/selftest.sh $BUILD $JA2 - quietweek
tools/selftest.sh $BUILD $JA2 - alldown
tools/selftest.sh $BUILD $JA2 - economy
tools/selftest.sh $BUILD $JA2 - dealers
tools/selftest.sh $BUILD $JA2 - counterattack
tools/selftest.sh $BUILD $JA2 - h7attack
tools/selftest.sh $BUILD $JA2 - strength
tools/selftest.sh $BUILD $JA2 - strength-hard
tools/selftest.sh $BUILD $JA2 - fan
tools/selftest.sh $BUILD $JA2 - fanblast
tools/selftest.sh $BUILD $JA2 - emails
tools/selftest.sh $BUILD $JA2 - files
tools/selftest.sh $BUILD $JA2 - gate
tools/selftest.sh $BUILD $JA2 - fortifieddoor
tools/selftest.sh $BUILD $JA2 - undergroundgroup
tools/selftest.sh $BUILD $JA2 - autoresolve-retreat
tools/selftest.sh $BUILD $JA2 - morris
tools/selftest.sh $BUILD $JA2 - controlpanel
tools/selftest.sh $BUILD $JA2 - missileswitch
tools/selftest.sh $BUILD $JA2 - ending
tools/selftest.sh $BUILD $JA2 - ub-data-missing
tools/selftest.sh $BUILD $JA2 - hiring
tools/selftest.sh $BUILD $JA2 - hiring-speck
tools/selftest.sh $BUILD $JA2 - imp
tools/selftest.sh $BUILD $JA2 - dialogue
tools/selftest.sh $BUILD $JA2 - quotes
tools/selftest.sh $BUILD $JA2 - bloodcats-betty
tools/selftest.sh $BUILD $JA2 - raul-suicide
tools/selftest.sh $BUILD $JA2 - crashscene
tools/selftest.sh $BUILD $JA2 - laptopquest
tools/selftest.sh $BUILD $JA2 - recruit
tools/selftest.sh $BUILD $JA2 - tex
tools/selftest.sh $BUILD $JA2 - biggens-bombs
```

| Test | Prüft |
|---|---|
| `boot` | Mit UB spielt der Start kein Video, wie im Original; das Sirtech-Logo kommt. Mit `-` (JA2): der Start spielt `splashscreen.smk` wie bisher, dann das Logo. |
| `mainmenu` | Mit UB zeigt das Hauptmenü `interface/mm24background.sti` (640×480) ohne Hintergrund und Logo von JA2. Mit `-` (JA2): der Hintergrund von JA2. |
| `maps` | Alle 24 UB-Karten laden, jeder Gegenstand auf ihnen ist definiert. |
| `mapsurvey` | Liest die Kartendaten aus, die Etappe 3 braucht (Ventilator, Türen, Schalter, Gegnerplätze), und prüft sie gegen die Annahmen der Mod. Nur mit UB. |
| `newgame` | Acht Söldner anheuern, Zeit laufen lassen, Ankunft prüfen. Mit UB kommt auf dem Weg nach H7 einmal der Intro-Bildschirm, ohne Video (das Skript legt für jeden Test außer `helicrash` eine kaputte `intro/intro.mpg` in den Datenordner des temporären `HOME`), ohne UB nicht. Mit UB läuft die Quest „Raketen zerstören“ (23), ohne UB gibt es weder sie noch Fakt 422 noch Zustand von UB. |
| `history` | Nach der Landung endet die Hauptquest. Mit UB zeigt der Verlauf im Laptop Start und Ende von Quest 23 mit Texten aus `QUESTS25.EDT` der UB-Daten, ohne Fehler. Mit `-` (JA2): Start und Ende von Quest 22 (Shank befreien) mit den Texten aus `quests.edt` wie bisher. |
| `profiles` | Mit UB kommen die Profile aus `JA25PROF.DAT`: Profil 58 trägt den Namen von dort, der nicht leer ist und sich vom Namen in `PROF.DAT` unterscheidet; Morris (75) steht in L15-3, trägt die Waffe 43 (Barrett) und genau eine Notiz (336) in seinem Profil. Die Namen vergleicht der Test zur Laufzeit zwischen beiden Dateien. Mit `-` (JA2): Profil 58 trägt den Namen aus `PROF.DAT` wie bisher. In beiden gibt es jeden Gegenstand, den ein Profil trägt. Dazu Namen und Arten der Figuren in den JSON-Dateien, die Händler (mit UB Betty auf dem Platz von Devin, Raul auf dem von Perko), kleine Porträts und Umherzieh-Sektoren, mit UB wie in [figuren.md](figuren.md), ohne UB wie in JA2. |
| `items` | Mit UB gibt es jede Gegenstandsnummer des Originals (1 bis 336 ohne dessen Lücken). Jeder Gegenstand trägt den Namen aus `ITMDSC25.EDT` der UB-Daten, auch die von JA2 übernommenen (der Test liest die Datei selbst); nur das kleine Kreaturengas 160 hat dort keinen. Inventar- und Großbild jedes Gegenstands laden. Mit Tileset 50 hat jeder Gegenstand ein Bodenbild, und zwar das, welches das Original aus Bildgruppe und Nummer errechnet (Überlauf in die nächste Gruppe, leere Plätze mit dem ersten Bild); fest geprüft für Barrett, Hand Cannon, Leuchtgranate, einen Film von Tex, die M.E.R.C.-Uhr und Morris' Notiz. Stichproben mit Werten aus dem UB-Code: Barrett (43), TAR21 (47), VAL (48), Micro Uzi (57), Hand Cannon (63), Calico 950 (66), Hartford (68), Magazine 115, 116, 117, 120 samt ihrer Waffe, Leuchtgranate (154), Laptop-Sender (331), die Waffengeräusche von Barrett, VAL und Hand Cannon und die Kaliber 17 bis 19. Regeln der UB-Patches: die VAL ist ohne Schalldämpfer leise, ein Schalldämpfer zählt mit seinem Zustand wie im Original (PATCH177); die Leuchtgranate passt in beide Granatwerfer (PATCH060); die besten Waffen der Armee (Stufe 10) sind die PSG1; die Hand Cannon braucht doppelt so lange zum Nachladen und ihre Kugel geht öfter durch (PATCH161); Kupferdraht macht aus der Armbanduhr einen Zünder; Knicklicht und Leuchtgranate klingen nach `breaklight.wav` (PATCH033); die KI nimmt keinen Unterlauf-Granatwerfer (PATCH174). Mit `-` (JA2): 43 bis 48, 57, 63, 115, 154 und 331 sind die Gegenstände von JA2, die neuen Nummern und Kaliber fehlen, Namen aus `itemdesc.edt`; 48 ist laut, 154 passt in keinen Granatwerfer, Stufe 10 beginnt mit dem Raketengewehr, kein Knicklichtgeräusch, die KI nimmt den Unterlauf-Granatwerfer; mit Tileset 0 hat jeder Gegenstand das Bodenbild, das die Rechnung des Originals ergibt. Tileset-Rückfall: Mit UB nimmt eine Karte mit Tileset 1 (I13-1, J13-1) fehlende Bilder aus Tileset 0 und nur die Spezialbilder aus 50, eine mit Tileset 55 (J13) alles aus 50; Tileset 1 hat dann 50, 138 und 43 Bilder für Waffen, Gegenstände und weitere Gegenstände, Tileset 50 hat 66, 145 und 37. Mit `-` nimmt Tileset 1 alles aus Tileset 0. |
| `flashitems` | Ein Haufen neben dem ersten Söldner, der zweimal sichtbar wird, blinkt mit einem Platz der Zeiger, und nichts blinkt mehr, sobald die Gegenstände des Sektors fort sind (vorher Absturz, Fehler von JA2). Mit UB und mit `-`. |
| `characters` | Nach der Landung kommen Figuren der Profile 61, 62, 64 und 75 neben den Trupp, die ersten drei treten ihm bei wie nach einem Gespräch. Mit UB greift keine Sonderregel von JA2 für diese Nummern: Biggens (61) ist nicht wie Devin zum Umherziehen eingerichtet und verlässt den Trupp nicht, wenn er gelernt hat, einen Söldner zu hassen; Tex (64) hat keinen Vertrag wie Slay und verlässt den Trupp nicht eines Tages; mit John Kulba (62) im Trupp gilt beim Betreten eines Sektors nichts vom Roboter; was Morris (75) bei sich trägt, ist nach seinem Tod nicht sofort sichtbar. Mit `-` (JA2): Devin, Slay, der Roboter und Deidranna folgen diesen Regeln wie bisher. |
| `p2rules` | Nach der Landung (ohne UB, sobald der Hubschrauber den ersten Söldner abgesetzt hat): Ein getöteter Zivilist ändert die Moral wie ein strategisches Ereignis von −1 (UB) bzw. −5 (JA2). Tarnung nach einer Stunde: UB 10 → 7, 4 → 1, 3 → 0 mit Meldung; JA2 10 → 8, 3 → 1, 2 → 0 mit Meldung. Ein feindlicher Zivilist ohne Gegenstand hat nichts zu werfen, einer mit Zivilkörper (MANCIV) auch mit Stein nicht (keine Wurfanimation). Ein REGMALE-Zivilist mit einem Stein in der Hand wirft ihn mit UB (die KI erwartet aus 6 Feldern 100, aus 3 Feldern 10) und wirft ihn danach wie die KI über `HandleItem` bis zum Ende: Stein am Boden, Animation fertig, kein Angriff mehr offen; ohne UB hat er weiter nichts zu werfen. Zivilisten (PATCH144): 200 zufällige Zivilisten sind mit UB nur FATCIV, MANCIV, MINICIV und DRESSCIV, keine Kinder; ohne UB sind Kinder dabei. Zitate (PATCH150, Zivilisten außerhalb der Karte erzeugt): mit UB sagt ein neutraler Zivilist 43, ein feindlicher, verletzter MANCIV 42, und alle 14 Einträge von `civ40.edt` bis `civ43.edt` sind da; ohne UB sagen beide 6 wie vorher. Ein Verwalter des Feindes sagt in beiden 27. Miliz und ein Zivilist werden durch `MakeCivHostile` feindlich (`ENEMY`, auch ohne UB, Fehler von JA2); Profil 60 ist mit UB `ENEMY` (gegen den Spieler), ohne UB `HOSTILE` (gegen beide). Die Loyalitätsaktion von Profil 76 lässt Alma mit UB unverändert, ohne UB steigt sie. |
| `detailplacements` | Nur mit UB (ohne UB sofort bestanden): H8 (nie befreit) und H9 vor der Befreiung haben je 32 Platzierungen des Feindteams mit Details, H9 nach der Befreiung und wieder gesetzten Gegnern keine; die Gegner stehen da. |
| `shooting` | Mit UB feuern Söldner nach der Landung Barrett (43), TAR21 (47), VAL (48), Micro Uzi (57) und Hand Cannon (63) je einmal: gewöhnliche Kugeln (keine Flammen, kein Kreaturenspeichel), eine Patrone weniger im Magazin, kein Gas am Ziel. Keine Waffe hinterlässt das große Kreaturengas (159), und wie im Original gibt es keinen sicheren Treffer gegen einen sterbenden Söldner: ein Messer trifft ihn nicht sicher, 47 (kein Messer) kann nicht stechen. Ein Söldner trinkt aus der Feldflasche von Che Guevara wie aus einer Feldflasche (PATCH060). Vom Spiel ausgerüstete Gegner bekommen weder Messer noch Kleinteile (PATCH179). Mit `-` (JA2): Der Flammenwerfer (63) feuert Flammen, Königin (48) und Kleinkreatur (57) spucken, die Spucke der Königin hinterlässt das große Kreaturengas; ein Messer trifft einen sterbenden Söldner sicher, die Tentakel (47) nicht; manche Gegner bekommen Messer und Kleinteile. |
| `saveload` | Nach der Landung speichern und laden, der Zustand der Hauptquest bleibt erhalten. Ein JA2-Spielstand wird abgelehnt, und das laufende Spiel bleibt erhalten. |
| `saveload-prelanding` | Vor der Landung speichern, laden und weiter anheuern. Mit UB kommt der Intro-Bildschirm des Absturzes erst beim ersten Zeitraffer nach dem Laden, einmal. |
| `ubsave` | Spielstände älterer und neuerer UB-Versionen werden abgelehnt: älter heißt vor Etappe 5a (bis Zustand 10), neuer heißt über dem aktuellen Zustand. |
| `migration` | Ein Spielstand mit Zustand 11 (der ältesten lesbaren Version) lädt. Fehlen ihm alle Schlüssel `ub.*` außer der Version, haben Hauptquest, Strategie-KI, Besitz, „je befreit“ und Absturzvideo ihre Standardwerte, und `ub.version` ist danach aktuell. Bettys Skript kommt aus dem Spielstand. Der Schritt „Skripte neu laden“, den eine spätere Version für diesen Spielstand machen würde, behält, welche Einträge gesagt sind und welche nicht. Ein Spielstand ganz ohne `ub.version` lädt über die Version der Mod und bekommt die aktuelle. Danach läuft das Spiel in H7 weiter. Dort wirbt der Test Biggens an, nachdem er einen Eintrag seines eigenen Skripts gesagt hat; nach dem Neuladen folgt er weiter dem Skript des Teams, und als Zivilist hat er wieder sein eigenes Skript mit dem gesagten Eintrag. Ein Spielstand mit Zustand 11 vor der Landung, in dem Jerry keinen Platz hat, bekommt ihn in H7 (15109), und Jerry liegt nach der Landung dort. Einer nach der Landung ohne Quest 24 lädt mit kaputtem Laptop, laufender Quest 24, ohne Liegende und mit Jerrys Gespräch als vorbei; trägt ein Söldner den Laptop-Sender, ist Quest 24 erledigt, der Söldner behält ihn, und niemand sagt mehr etwas dazu. Der Spielstand mit Sender bekommt beim Schritt auf 13 auch die Mails der Quest 24 und die Geschenke. Ein Spielstand mit Zustand 12 und kaputtem Laptop bekommt beim Laden keine Mail; einer mit repariertem Laptop und betretenem I12 bekommt die sechs Mails der Quest 24, Miguels Entschuldigung, die Geschenke und das fällige „Verstanden“, erneutes Speichern und Laden (auch als Zustand 12) keine weitere Mail. Einer mit betretenem I10 und lebenden Blutkatzen bleibt ohne Fakt 420; sind sie tot, hat er Fakt 420, und Betty hat Erste-Hilfe-Kästen und Medikits. Ein Spielstand mit Zustand 13, der nur H10 betreten hat, hat Manuel danach in H10 und gesetzt (`ub.npc.placed`), auch nach einem zweiten Schritt auf 14; hat er I9 betreten, bleibt Manuel in I9. Biggens nie angeworben: weder Fakt 421 noch 423; angeworben und im Team: Fakt 421 ohne Buchung, Konto unverändert, Fakt 423 nur mit angehaltenem Ventilator (Fakt 422). Ein Spielstand mit Zustand 13, geladen in I10, in dem Betty Tex ohne ihn vorgestellt hat (Eintrag 11 gesagt, Oberfläche gesperrt): Tex hat I10 als Sektor und ist gesetzt, steht aber erst nach dem nächsten Betreten dort; Eintrag 11 ist wieder offen, die Oberfläche frei; das freundliche Gespräch mit Betty bringt keinen Eintrag 11 und sperrt nichts. Speichern und Laden, auch als Zustand 13, ändert daran nichts; nach I9 und zurück steht Tex in I10. Ein Spielstand mit Zustand 14 hat, was der Trupp hinter sich hat, als gesagt: nach H9 und J13 kommt beim erneuten Betreten kein verzögertes Zitat (H10 bringt seines), nach I9, J14-1, K15-1 und einem befreiten K15 sind 105, Ventilator, Tor, befestigte Tür und K15 gesagt; ein stehender Ventilator, eine offene befestigte Tür, Fakt 424 und ein J13 im Besitz setzen je ihren Merker; nach L15-3, mit totem Morris oder aufgehobener Notiz spricht Morris den Trupp beim Sehen nicht an, sonst schon. Trägt ein Söldner mit den Sprüchen von UB eine Barrett, zählt sie (und jede andere neue Waffe des Teams) als kommentiert: Ablegen und Aufheben bringt keinen Spruch, eine neue Waffe, die niemand trägt, schon. Speichern und Laden und ein zweiter Schritt auf 15 ändern nichts. Mit dem Trupp in H7 bleibt Jerry dort und geht beim Verlassen; ein Spielstand mit Zustand 14 nach dem Verlassen behält ihn, solange Söldner in H7 sind, sonst ist er fort. Nur mit UB. |
| `mercleaves` | Ein Söldner verlässt außerhalb des Startsektors das Team. Mit UB kommt kein Fenster (in keinem Bild ein Meldungsfenster), der Söldner ist innerhalb von 10 s Echtzeit fort, Pause und Sperre sind frei, und seine Ausrüstung liegt in seinem Sektor (PATCH154). Mit `-` (JA2): das Fenster mit der Wahl des Orts wie bisher. |
| `firstbattle` | Nach dem ersten Kampf plant JA2 eine Zwischensequenz. Mit UB kommt keine. |
| `world` | Die Strategiekarte zeigt die Welt der Kampagne: Bewegung, Auswahl, Städte, Ladebildschirme, Radar und die Gegner auf allen drei Schwierigkeitsstufen. Das Symbol des Kraftwerks erscheint in J13 erst, nachdem J13 einmal geladen war (mit `-` nie). Jede Regel der Treppen (hinauf nach K15-1, K15-2 und L15-2 `ls_upstairs.sti`, hinab nach K15-1, K15-2 und L15-3 `ls_basement.sti`, sonst die Zuordnung) liefert ihre Datei, bei Tag und Nacht. |
| `takesector` | Der Trupp nimmt H8 ein. Besitz und Fortschritt bleiben über Speichern und Laden erhalten. Nur mit UB. |
| `quietweek` | Mit UB vergehen acht Tage ohne ein Ereignis aus Arulco, ohne UB beginnt Arulco innerhalb von zwei Tagen. Mit UB stehen nur die sieben UB-Figuren in der Welt (60, 61, 73, 74, 75, 76, 77), in ihren Sektoren aus `JA25PROF.DAT`. Die Angriffe von UB hält der Test nur während der acht Tage zurück (Wartezeit der Strategie-KI, Angriff von H8 auf die Absturzstelle); jede Stunde sind Kampagne und Gegner unverändert, es gibt keine Gegnergruppe, Quest 23 und 24 laufen und keine andere hat begonnen. Danach wartet die Strategie-KI wieder auf denselben Kampf wie vorher, und der Angriff von H8 ist für den nächsten Morgen um 7:10 geplant und kommt dann: genau eine Gruppe aus H8 bricht zur Absturzstelle auf. |
| `alldown` | Zwei Söldner gehen zu Boden. Mit UB gibt es keine Aufgabe und keine Gefangennahme. |
| `economy` | Mit UB keine Kaution, kein Einkommen, keine Miliz, keine Loyalität, kein Bobby Ray's, keine Versicherung, kein Skyrider. Die Landezone geht nur in eigene Sektoren. |
| `dealers` | Mit UB: Werte, Merker und Kasse von Betty (Platz 5) und Raul (Platz 16), Stichproben ihrer Tabellen (Barrett, PSG1, Magazine, Tex-Videos, Laptop-Sender, PORNOS, CIGARS) und Gegenstände, die nicht darin stehen. Der Bestand nach dem Start liegt in der Tabelle, Barrett, Tex-Videos und Laptop-Sender sind da, Bettys Quest-Ware fehlt. Zehn Tage tägliche Pflege (die Ereignisse dieser Tage rücken mit der Uhr weiter, Angriffe auf den Trupp kommen keine): keine Kassenauffüllung, die Barrett genau einmal und neu (auch wenn ein simulierter Kunde sie kauft und das sofortige Auffüllen nach Bettys Blutkatzen dazukommt: nie zwei), Tex-Videos und Sender bleiben, PORNOS mindestens einmal, gebrauchte Ware zu 30 % mit Zustand 40 bis 89, Nachbestellung in 1 bis 2 Tagen. Neue Ware für Raul, über die tägliche Pflege oder sofort, setzt Kennzeichen 405, sein Handelsbildschirm löscht es. Der erste Kauf bei Raul (eine Pistole, die Barrett hat er noch) bringt seine Sprüche 46 und 47, startet Quest 26 und setzt für 100 Dollar oder mehr Kennzeichen 407, der zweite bringt nichts davon. Die Muskete auf dem Tisch: Raul zahlt 1 Dollar und sagt einmal Spruch 48 (statt des üblichen Spruchs), zurück in die Hand genommen einmal 49, wieder auf dem Tisch 50 und 100 Dollar; der Verkauf bringt Spruch 51, beendet Quest 26 und halbiert den Preis der Barrett. Muskete und Kanonenkugeln kommen nicht in seinen Bestand. Der Handelsbildschirm: Raul verkauft die Barrett zum halben 1,8-fachen Preis, Betty kauft eine Feldflasche zum 0,75-fachen, Kasse und Geld stimmen. Nach dem Verkauf kommt keine Barrett mehr, auch nicht nach Speichern und Laden, und sie bliebe halb so teuer, Quest 26 bleibt erledigt. Bei Betty: Zeitschrift `PORNOS` gegen Alkohol, Rest unter 10 Dollar vom Konto: Spruch 34, kein Kennzeichen 403; ein Tex-Video kostet den Preis des Gegenstands (20 statt 25 Dollar) und setzt 403 und 404; eine Pistole auf dem Tisch bringt Spruch 40, ein Metalldetektor den üblichen Spruch 17; ihre vier Zufallssprüche (12, 13, 38, 39) kommen je etwa zu einem Viertel. Kennzeichen 420 (Blutkatzen tot) gesetzt, Quest 25 läuft noch: sofortiges Auffüllen und die Quest-Ware kommt; Quest 25 erledigt, aber 420 nicht gesetzt: sie verschwindet. Mit `-` (JA2): Devin und Perko wie in JA2, über 20 Tage tägliche Kassenauffüllung und Wartezeit von 2 bis 3 Tagen bei Devin, Sams Glas und Franz' Kamera bleiben, Tony zu etwa 50 % gebraucht; Devins Blendgranate kostet den Preis von JA2 und setzt keine Kennzeichen, eine Pistole bringt seinen Spruch 4; die tägliche Pflege setzt Kennzeichen 405 nicht. |
| `sectors` | Der Trupp betritt auf leicht alle 23 Sektoren in der taktischen Ansicht. Dort stehen so viele Gegner wie auf der Strategiekarte. In H9 und I10 liegt das Geld des Originals. Nur mit UB. |
| `sectors-hard` | Dasselbe auf schwer. Nur mit UB. |
| `march` | Der Trupp geht mit Reisebefehlen auf der Karte von H7 bis J13. Die Karte meldet jemanden in I9 (Manuel) und J13 (Rudy), der Test bestätigt beide Meldungen. Nur mit UB. |
| `counterattack` | Der Trupp nimmt H8 ein und wartet. Gegner aus H9 greifen an und kommen auf Feld 17522 an. Später nehmen sie das leere H8 ein und suchen den Trupp, wenn er zurückkommt. Ohne UB greift niemand an. |
| `attack-travelling` | Ein Angriff, während alle Söldner unterwegs sind, entfällt. Nur mit UB. |
| `attack-saveload` | Speichern, während Angreifer unterwegs sind, und laden: Der Angriff geht weiter wie vorher. Nur mit UB. |
| `attack-edge` | Ist das Zielfeld nicht begehbar, kommen die Angreifer vom Rand. Nur mit UB. |
| `attack-i11` | Ist I11 der vorderste Sektor des Spielers, greift über Tage niemand an. Nur mit UB. |
| `h7attack` | Um 7:10 Uhr greifen Gegner aus H8 die Absturzstelle an, H8 hat entsprechend weniger. Ohne UB gibt es diesen Angriff nicht. |
| `h7attack-travelling` | Hat der Trupp H7 vor 7:10 Uhr verlassen, greift niemand an. Nur mit UB. |
| `trade-before-battle` | Die Angreifer von 7:10 Uhr kommen in H7 an, ein Söldner warnt vor ihnen. Währenddessen gibt ein Söldner Raul etwas und beendet das Geben: Das Handelsfenster öffnet sich nicht, der Söldner behält den Gegenstand, er und Raul sind frei für das Gefecht, die Gefechtsvorschau erscheint für H7. Ein zweiter Söldner geht zugleich zu Betty: Ihr Gesprächsmenü öffnet sich während der Warnung, Kaufen/Verkaufen öffnet kein Handelsfenster, die Gefechtsvorschau schließt das Menü, kein Gespräch und keine Sperre bleiben. Vorher stürzte das Spiel ab. Nur mit UB, der Schutz gilt auch ohne UB. |
| `strength` | Der Trupp betritt auf leicht H9 voller Elitesoldaten. Mit UB sind ihre Werte und Erfahrungsstufen die des Originals, ohne UB wie bisher. Nach Verlassen und Rückkehr sind die meisten wie vorher, einer der 20 Elitesoldaten in H9 kann neu sein. |
| `strength-hard` | Dasselbe auf schwer. |
| `fan` | Zaun in J13 gibt einen Stromschlag. Ventilator hält im Kampf an, wenn höchstens zwei markierte Gegner leben, nur einmal je Spiel, läuft nach zwei Zügen und am Kampfende wieder an (endet der Kampf, während ein Söldner durch ihn geht, sobald dieser durch ist). Kein Söldner bleibt im Durchgang stehen, Speichern und Laden mitten im Kampf behält den Zustand. Fakt 423 nur, wenn Biggens beim Anhalten im Team ist (erstes Anhalten ohne ihn, zweites mit ihm). Auf dem Aktionsgegenstand des Ventilators sagt der eigene Charakter einmal etwas, solange er steht, am laufenden nur Manuel neben ihm. Der Alarm läutet alle 4 s, beim zweiten Läuten wundert sich ein Söldner, der nicht Biggens ist, mit Fakt 424 weiß er es, nach Biggens' Erklärung sagt niemand etwas. Mit `-` (JA2): kein Durchgang, kein Zustand von UB. Ton des Ventilators (PATCH006, gezählt über die Positionsgeräusche aus einer Datei, ohne Ton): mit UB in J13 genau ein Geräusch, solange der Ventilator läuft, keins, solange er steht, nach Speichern und Laden wieder richtig; in J14-1 genau eins bei laufendem und bei angehaltenem Ventilator; zurück in J13 wieder genau eins. Mit `-`: kein Geräusch aus einer Datei. |
| `fan-hard` | Dasselbe auf schwer: Der Ventilator läuft schon nach einem Zug wieder an. Nur mit UB. |
| `fanblast` | Sprengstoff am Ventilator öffnet den Durchgang dauerhaft (auch nach Speichern, Laden, Verlassen und Betreten). Gegner im Tunnel J14-1 und K14-1 wie im Original, bei geteiltem Trupp am Eingang, in K14-1 nur mit dessen eigenem Kennzeichen (Entscheidung 5). 2 s nach der Explosion sagt ein Söldner etwas dazu. Mit `-` (JA2): kein Durchgang. Nach der Sprengung kein Ton des Ventilators, auch nicht nach dem Laden, beim Zurückkommen und in J14-1, auch wenn der angehaltene Ventilator gesprengt wird. |
| `gate` | Treten am Tunneltor 4742 in K14-1 (ob es aufgeht oder nicht) und Explosionen an Wänden in J14-1 und K14-1 machen Lärm für die Gegner im Komplex; Dietrich, Brecheisen und eine Explosion in J13 nicht. Ohne Drahtschere sagt ein Söldner mit den Sprüchen von UB beim Abbrechen im Türmenü und beim ersten Treten, man solle einen anderen Weg suchen; das erste Treten wird abgebrochen und macht keinen Lärm, das zweite geht wie vorher. Mit Drahtschere oder nur Söldnern von A.I.M. sagt niemand etwas, und der Söldner tritt. Mit `-` (JA2): kein Zustand von UB. |
| `fortifieddoor` | Der Schalter in K15 öffnet die befestigte Tür 11419 in K15-1 beim nächsten Betreten, auch nach Speichern und Laden. Gegner finden keinen Weg durch die geschlossenen Türen in I10, K15 und K15-1 (PATCH171), wohl aber durch die offene befestigte Tür. Auf dem Aktionsgegenstand der Tür sagt ein Söldner einmal etwas, ebenso einer beim ersten Benutzen des Schalters. Mit `-` (JA2): Frequenz 60 tut nichts, kein Zustand von UB. |
| `complex` | Nach Lärm am Tunneltor stehen beim Betreten von K15-1 die Gegner von 13959, 13983, 12543 auf 15705, 15712, 15233, andere füllen auf drei auf (15706, 15713, 15234), jeder höchstens einmal, auch mit nur zwei Gegnern; einmal je Spiel, ohne Lärm nie. K15-1 bleibt „je befreit“ (`ub.liberated`), auch nach Speichern, Laden und Rückeroberung durch die Gegner: Die Sprengung des Ventilators bringt dann keine Gegner mehr in die Tunnel. Nur mit UB. |
| `undergroundgroup` | Eine Gegnergruppe erscheint in K15-1, während der Trupp dort steht und H7 geladen ist (ohne Strategie-KI). Die Kampfvorschau zählt sie, Zahlen von K15 und L15 bleiben gleich, weder Rückzug noch automatische Berechnung (PATCH109). Im Kampf stehen die Angreifer nahe Feld 11739 und suchen den Trupp; tot ist die Gruppe weg und K15-1 gehört dem Spieler. Ein nicht begehbares Feld gibt das nächste begehbare, ohne Feld kommen sie in die Kartenmitte. Mit `-` (JA2): Kampf im Keller von Tixa mit den Gegnern des Sektors, keine Gruppe. In beiden: an der Oberfläche Rückzug und automatische Berechnung wie bisher. |
| `autoresolve-retreat` | Gegner kommen zum Trupp in H7. Mit UB weder Rückzug in der Kampfvorschau noch auf dem Bildschirm der automatischen Berechnung (PATCH109). Mit `-` (JA2): Rückzug auf dem Bildschirm der automatischen Berechnung möglich. Greift der Trupp selbst H9 an, ist die automatische Berechnung mit UB verboten, ohne UB erlaubt; der Trupp kann sich aus seinem Angriff zurückziehen (PATCH108). |
| `attack-k15-1` | Der Trupp hält K15-1, H7 ist geladen: Die Strategie-KI greift an, die Gruppe steht sofort in K15-1, die Kampfvorschau kommt; im Kampf kommen die Angreifer von oben (Feld 11443) und suchen den Trupp. Gehört K15 dem Spieler, kommen sie von unten ans große Tor (11739), auch wenn K15-1 geladen ist und schon ein Gegner dort steht. Zahlen von K15 und L15 bleiben gleich. Nur mit UB. |
| `attack-l15-2` | Kein Angriff auf L15-2, während die Söldner den Sektor wechseln oder schon eine Kampfvorschau kommt oder offen ist; die Prüfung kommt danach. Die Angreifer kommen von Süden (17522). Nur mit UB. |
| `attack-underground-empty` | Niemand ist in K15-2: Die Gegner nehmen es ohne Gruppe zurück, K15, L15 und die anderen Ebenen behalten ihre Gegner, beim Betreten suchen sie den Trupp. Nur mit UB. |
| `attack-underground-saveload` | Speichern, während der Trupp in K15-1 den Angreifern gegenübersteht, und laden: dieselbe Gruppe, die Kampfvorschau kommt wieder, nach dem Kampf keine Gruppe. Nur mit UB. |
| `complexwalk` | Der Trupp kommt ohne Gegner von J14-1 bis L15-3. Der Test sucht jeweils einen Pfad zum Ziel und setzt den Trupp dann daneben: am Südrand nach K14-1 (auf Ebene 1 nur der ganze Trupp, wie im Original), Tor treten, Ausgang nach K15-1. Die befestigte Tür versperrt den Weg nach unten, also hinauf nach K15, Schalter, zurück, Ausgang nach K15-2, Südrand nach L15-2 (auf Ebene 2 darf ein Söldner allein gehen), Ausgang nach L15-3. Das Tor wird wirklich getreten; die anderen Türen öffnet eine Hilfsfunktion des Tests direkt und entfernt ihre Schlösser. Das erste Treten am Tor bringt den Hinweis eines Söldners und wird abgebrochen. Stirbt der letzte Gegner in K15, sagt ein Söldner das 5 s später, einmal. Nur mit UB. Der Ladebildschirm jedes Schritts: K14-1 → K15-1 `ls_basement_generic`, K15-1 → K15 der des Komplexes, K15 → K15-1, K15-1 → K15-2 und L15-2 → L15-3 `ls_basement`, K15-2 → L15-2 `ls_complexbsmnt`. |
| `morris` | Morris (Profil 75, Sektor und Ausrüstung aus `JA25PROF.DAT`) steht in L15-3 auf 14752 und trägt seine Notiz (Gegenstand 336, Name und Bilder aus den UB-Daten, auf dem Boden P1ITEMS 145 wie im Original), nach Speichern, Laden und erneutem Betreten genau eine. Stirbt er durch einen Söldner, liegt die Notiz sichtbar auf seinem Feld, auch nach Speichern, Laden und erneutem Betreten; kein Ende von JA2, keine Änderung der Moral. Mit dem eigenen Charakter im Trupp spricht Morris ihn im Gesprächsmenü an, sobald er ihn sieht; nach dem Schließen antwortet er (die Söldner von A.I.M. nicht), Morris sagt Eintrag 2 und wird feindlich, erneutes Sehen bringt nichts. Verletzt Morris im Rundenkampf einen Söldner, bleibt das im Spielstand, und Morris droht ihm in seinem nächsten Zug einmal (Eintrag 6); tötet er ihn vorher, nicht. Stirbt Morris, sagt der Söldner etwas dazu. Einen Trupp nur aus A.I.M. grüßt er nicht. Mit `-` (JA2): kein Gegenstand 336, Profil 75 steht nicht in L15-3. |
| `controlpanel` | Vor der Notiz ist der Raketenschalter auf 15231 unsichtbar und mit Falle, das Schaltpult zu. Hebt ein Söldner die Notiz auf (nach Morris' Tod vom Boden), erscheint ein Textfenster (eigener Wortlaut, Englisch und Deutsch); nach dem Schließen ist der Schalter sichtbar und ohne Falle, das Pult offen (Struktur und Grafik getauscht, PATCH022). Bleibt so nach Speichern, Laden und erneutem Betreten von L15-3. Weitergeben, Fallenlassen und erneutes Aufheben zeigen kein zweites Fenster. Mit dem eigenen Charakter im Trupp hebt ein Söldner von A.I.M. die Notiz auf: der eigene Charakter fragt sofort danach und 10 s später erneut (3 s im Rundenkampf), das Pult bleibt zu; nach Speichern und Laden bringt erneutes Aufheben nichts; bekommt er sie, liest er sie 1 s später vor, dann öffnet sich das Pult ohne Fenster. Ein Söldner, der den Sektor verlassen hat, liest nicht vor, das Pult öffnet sich. Mit `-` (JA2): ein Gegenstand in der Tasche zeigt kein Fenster, kein `ub.`-Zustand. |
| `missileswitch` | Aktion 29 tut in J13 nichts. In L15-3 schaltet der Druckschalter auf 12068 die 16 Minen im Gang einmal um, beim zweiten Betreten nicht mehr. Bei offenem Pult benutzt ein Söldner den Schalter auf 15231 wie der Spieler (Ja/Nein-Frage): Quest 23 ist erledigt (ein Eintrag im Verlauf), die Aufzugstüren 14267 und 15707 sind offen, die Oberfläche bleibt gesperrt, die Söldner am Schalter laufen zum näheren von 14268 und 15708, einer ohne Weg dorthin bleibt stehen, und 2 s Spielzeit (Spieluhr `GetJA2Clock`) später beginnt das Ende (`ub.quest.ending`). Ebenso im Rundenkampf mit einem Gegner in Sicht. Ein zweites Auslösen tut nichts. Danach geht der Test durch das Ende bis ins Hauptmenü: Er überspringt dabei sprechende Gesichter (Abschiede) und folgt dem Abspann. Mit `-` (JA2): Aktion 29 tut nichts, kein `ub.`-Zustand. |
| `ending` | Der Raketenschalter in L15-3, im Rundenkampf mit einem Gegner in Sicht benutzt, beendet das Spiel. Ab dem Schalter lässt sich nicht speichern und die Karte bleibt zu. Der Bildschirm blendet aus, kein JA2-Video läuft, alle Söldner in K15 und L15 (jede Ebene, hier auch einer in K15-1) stehen in K16, K16 ist geladen und auf der Karte gewählt, ein Söldner in H7 bleibt dort. Nach 2 s in K16 (Oberfläche gesperrt, Speichern gesperrt, Strg+L in der Wartezeit und das erste Mal in der ersten Zeile öffnet keinen Ladebildschirm) verabschieden sich die Söldner, die sprechen können (erst `QUOTE_RENEWING_CAUSE_BUDDY_2_ON_TEAM` der Söldner von UB, dann `QUOTE_END_GAME_COMMENT` aller, in Teamreihenfolge, auch der in H7). Das erste Mal ist der Laptop kaputt: Es folgt der Abspann, der mit `NOLAPTOP.EDT` (305 Zeilen, ab Zeile 0) beginnt und an dessen Ende ohne Taste mit `CREDITS.EDT` von UB (218 Zeilen) ab Zeile 0 weitergeht; ESC führt ins Hauptmenü. Das zweite Mal, aus einem Spielstand, mit repariertem Laptop und angeworbenem Manuel: Ein Söldner unter `OKLIFE` sagt nichts, LEERTASTE, ESC und RÜCKTASTE in der ersten Zeile, ein Tippen auf das Gesicht beendet die zweite, danach öffnet sich der Laptop direkt aus der Taktikansicht (nie die Karte) mit genau einer ungelesenen Glückwunsch-Mail von Enrico (Betreff aus `email25.edt`), Speichern gesperrt; ein Tippen auf „OK“ des Hinweises und auf den Netzschalter führt (auch mit `gfNewGameLaptop`) zum gewöhnlichen Abspann, die Mails sind danach fort. Dann der Abspann aus dem Hauptmenü (Taste S, der gewöhnliche) und ein neues Spiel: Ein absichtlich stehen gelassener Merker NOLAPTOP ist nach dem neuen Spiel und nach dem Laden fort, nichts vom Ende läuft, ESC im Laptop führt zur Karte. Mit `-` (JA2): das Ende spielt wie bisher `throne_mig.smk`, `heli_flyby.smk` und `heli_sky.smk`, niemand verabschiedet sich, dann den Abspann von JA2 (248 Zeilen, ab Zeile 1), ESC führt binnen 5 s ins Hauptmenü; danach öffnet Taste S den Abspann, ein Mausklick an der Stelle des Tippens lässt ihn offen, und ein Tippen beendet ihn. Das Skript legt eine kaputte `intro/missileending.mpg` in den Datenordner des temporären `HOME` (vor einem echten Video): Das Ende überspringt sie mit einem Log-Eintrag, kein Video läuft, und das zweite Mal kommen LEERTASTE und ESC im ersten Bild des Intro-Bildschirms. `missileswitch` bekommt dieselbe Datei. |
| `ending-video` | Wie `ending`, mit dem Testclip (`assets/unittests/video/testclip.mpg`) als `intro/missileending.mpg` im Datenordner des temporären `HOME`: Das Video spielt mittig im 640x480-Bereich, schwarz drumherum, das erste Mal etwa 1 s lang, das zweite Mal bricht LEERTASTE es im ersten Bild ab; danach K16 und die Abschiede. Mit kaputtem Laptop wechselt ESC in `NOLAPTOP.EDT` zum gewöhnlichen Abspann (danach genau Zeile 0), eine zweite ESC beendet ihn; der Laptop am Ende wird mit ESC verlassen. Nur mit UB, mit `-` überspringt das Skript ihn (Exit 77). |
| `ending-missing` | Wie `ending`, ohne jede `intro/missileending.mpg`. Mit kaputtem Laptop wechselt ein Tippen in `NOLAPTOP.EDT` zum gewöhnlichen Abspann, ein zweites beendet ihn; der Laptop am Ende wird mit ESC verlassen. Liegt das umgewandelte Video in den UB-Daten, wird der Test übersprungen (Exit 77). |
| `helicrash` | Mit dem Testclip als `intro/intro.mpg` im Datenordner des temporären `HOME` und 6 Söldnern, wie Jerry sie nimmt: Die Leertaste startet den ersten Zeitraffer auf der Karte und wird erst auf dem Intro-Bildschirm losgelassen; der Clip spielt trotzdem weiter, als gespielt gilt er erst dort. Nach 700 ms beendet ein erneutes Drücken der Leertaste ihn, dann steht der Trupp in H7 wie ohne Video. Der nächste Zeitraffer und ein Zeitraffer nach dem Laden eines Spielstands von danach bringen keinen Intro-Bildschirm. Nur mit UB. |
| `hiring` | Anheuern über die Seiten im Laptop, mit den Knöpfen wie der Spieler. A.I.M.: mit UB ein Knopf für die einmalige Gebühr und einer für die Ausrüstung, abgezogen wird genau die Gebühr, ohne Kaution, mit der Ausrüstung des Profils, ohne den Spruch zur Vertragslänge; die Regeln haben 49 Absätze, keine Werbung für Bobby Ray's, Gaston ist ab dem Start da. M.E.R.C.: Konto und alle Söldner in der Reihenfolge von UB ab Tag 1, Gaston und Stogie mit eigenem Lebenslauf und Bild, Lesezeichen ohne E-Mail von Speck; ohne genug Geld kein Anheuern und kein Meldungsfenster, der Laptop zeigt wieder Specks Seite, sonst ist die Gebühr sofort bezahlt und der Söldner bringt den Schirm mit. Karte und Personal zeigen keinen Vertrag; nach 30 Tagen, Speichern, Laden und 8 weiteren Tagen sind beide Söldner noch da, niemand spricht vom Vertrag. Biggens kostet keinen Tagessatz, seine Begrüßungen überspringt der Test wie ein Spieler. Ein Söldner von A.I.M. und einer von M.E.R.C. werden vor der Ankunft entlassen: Die Gebühr kommt zurück (M.E.R.C. 10 Dollar weniger), je genau eine E-Mail von A.I.M. bzw. Speck über den Söldner, keine Ausrüstung bleibt liegen, das Personal führt sie nicht als gegangen, die Pause ist danach nicht gesperrt. In J14-1 und D16 (Spalte 14 und weiter) bleibt ein Söldner mit einer Meldung, in Spalte 13 nicht. Mit `-` (JA2): drei Vertragslängen, zwei Knöpfe für die Ausrüstung, Kaution, Vertrag über eine Woche, M.E.R.C. mit zehn Söldnern ohne Konto und mit Bezahlung später, Devin kostet jeden Tag, kein Entlassen vor der Ankunft, in J14-1 geht der Söldner wie bisher. Mit UB kommt die Meldung, wann und wo ein Söldner ankommt, vor dem Flug nicht. |
| `hiring-speck` | Specks vier Besuche (Zitate über den Dialog-Hook, ohne Ton schneller gelesen): erster Besuch 76-82, Besuch nach erneutem Öffnen des Laptops 83, zu wenig Geld 86 ohne Meldungsfenster, nach dem Anheuern von Gaston 98, 85, 69 oder 70, 87. Nach der Landung, Speichern und Laden merken die Spielzustände 85 und 87; nach 41 Tagen (Tag 42, wie früher in `hiring`) und dem Reparieren des Laptops ein Besuch mit der zweiten Begrüßung 88-93 und das Anheuern von Stogie mit 99 (Speck empfiehlt Biff), ohne 85 und 87; nie die Eröffnungen von JA2 (Konto, Pleite, Leerlauf); die Liste gibt Gaston 94/96/98 und Stogie 95/97/99. Nach Jerrys Gespräch sagt der Laptop, wann und wo ein Söldner ankommt. Stogie (M.E.R.C.) und ein Söldner von A.I.M. kommen ohne Hubschrauber an: am Nordrand von H7, nicht auf Feld 4379, Stogie mit Schirm, Feldflasche, Uhr und Messer, der von A.I.M. mit dem Messer. Mit `-` (JA2): Speck beginnt mit Zitat 0 und beim zweiten Besuch mit 10, keine Zitate ab 76; der Test endet nach dem Anheuern. |
| `imp` | Der Laptop erstellt einen I.M.P.-Söldner mit den Knöpfen wie der Spieler (den Code und das Geschlecht setzt der Test direkt). Mit UB: Name, Porträt, Stimme (Weiter dreimal ergibt Stimme 4), Fähigkeiten, Eigenschaften. Nach der Stimme fragt „Beginnen“, ob das Profil von vorn beginnen soll (der Test sagt Nein). Auf jeder Hauptseite stimmen Schritt, Platz der vier Knöpfe, Freigaben und Hinweis. Die Stimmenseite hat vier Stimmen für Männer und drei für Frauen. Mit zwei Fähigkeiten nach abgebrochenen Eigenschaften gibt es die Bonuspunkte neu. Nach dem Anheuern: Stufe 4, Stimme 57, Calico 950 in der Hand und nirgends Munition, Gebühr wie in UB, die Kampfgeräusche der Stimme laufen ohne Absturz, und alles stimmt nach Speichern und Laden. Mit `-` (JA2): vor dem Fragebogen führt „Registrieren“ ohne Frage zum Namen zurück, ab dem Porträt fragt „Beginnen“ wie bisher; Fragebogen mit 16 Fragen, Stufe 1, MP5K oder Beretta mit Magazinen, drei Stimmen (Weiter dreimal ergibt Stimme 1), Stimme 51. |
| `emails` | Neues Spiel: Posteingang mit UB aus drei Mails (Enricos Hilferuf, Angebot von A.I.M., Einführung von I.M.P.), jeder Betreff gleich dem Eintrag aus `EMAIL25.EDT` (der Test liest die Datei selbst); ohne UB die vier alten Mails von JA2 und die Einführung. Der Code der Einführung wird angenommen, ein anderer nicht (mit UB GP97SL). Die Ergebnis-Mail von I.M.P. ist mit UB aus, mit UB sterben 10000 Aufrufe der Routine für nicht angeheuerte Söldner keinen. Die Antwort von A.I.M. für Meltdown (Anfang 176 wie die Versicherung von JA2) zeigt ihre Einträge unverändert; Speichern und Laden lassen den Posteingang gleich. Im Laptop öffnet der Test jede Mail wie der Spieler: nur I.M.P. setzt das Lesezeichen. Ein Söldner von A.I.M. und einer von M.E.R.C., vor der Ankunft entlassen, bringen je eine Erstattung mit Absender, Länge und dem Namen im Text (kein `$MERCNAME$`). Die Stufenaufstieg-Mail von M.E.R.C. gibt es mit UB nicht, mit JA2 schon. |
| `files` | Neues Spiel, der Laptop öffnet das Programm „Dateien“ mit Enricos ungelesener Akte und zeichnet sie. Mit UB 39 Absätze aus `ris25.edt`, jeder mit Text, nicht die von `ris.edt`, und die Karte von Tracona. Mit `-` (JA2): 68 Absätze aus `ris.edt` und die Karte von Arulco. |
| `dialogue` | Mit UB behalten die Skripte die Kennzeichen 400 bis 431, auch nach Speichern und Laden: Rudys Eintrag 7 kommt nur, solange der Ventilator nicht angehalten ist (Kennzeichen 422). Kennzeichen 402 (Tex in Bettys Laden) ist beim Spielstart gesetzt, Quest 26 gibt es. Aktion 304 setzt Kennzeichen 413, 303 und 306 (ohne Raul im Sektor) ändern nichts (Tex' Aktionen 307 bis 309 prüft `tex`), die Aktionen von JA2 in den UB-Skripten bleiben bei JA2. Im Gespräch mit Betty bringt „Kaufen/Verkaufen“ ihren Eintrag 14, der Quest 25 startet und ihr Handelsfenster öffnet (Aktion 310). Mit Kennzeichen 413 sagt der Spielercharakter neben Betty beim Verlassen des Handelsfensters etwas über sie. Ein verzögertes Zitat (Ereignis 80) kommt pünktlich, auch mit Speichern und Laden dazwischen. Mit `-` (JA2): keine Kennzeichen über 368 in den Skripten, 402 nicht gesetzt, Aktion 304 tut nichts. |
| `quotes` | Mit UB sagt ein Söldner mit den Sprüchen von UB beim ersten Betreten von H9, I9 oder H10 (ein Spruch für beide), I10 (jeder), J13 (Manuel oder Biggens) und J14-1 (nach dem Anhalten des Ventilators: ob alle durchgekommen sind) 2 s später etwas, nie nach dem Laden; ohne ihn wartet der Sektor. Der erste Feind in I9 oder H10 bringt einmal Zitat 105. Fünf Stunden nach der Einnahme von H8 warnt ein Söldner dort, außer bei Gegnern, H9 im Besitz oder niemandem dort. Die erste neue Waffe in der Hand eines Söldners mit den Sprüchen von UB bringt seinen Spruch (die Muskete einen eigenen), einmal, auch nach dem Laden; im Handel zählt sie nur als kommentiert. Ein gewonnenes Gefecht in I9 bei Manuel bringt 10 s später das Fenster „jemand im Sektor“, auch über Speichern und Laden, nicht in H7 und nicht mit Manuel im Team. Ein Söldner, der in J14-1 nicht gehen darf, sagt warum. Mit `-` (JA2): kein verzögertes Zitat, `QUOTE_SEE_ENEMY_VARIATION`, kein Spruch zu Gegenstand 43, das Fenster von JA2 nach dem Gefecht. |
| `bloodcats-betty` | Mit UB: Eine Blutkatze stirbt in H7: kein Kennzeichen 420, Bettys Bestand bleibt. In I10 stehen so viele Blutkatzen auf der Karte, wie die Strategiekarte zählt; Tex, der dort steht, wird angeworben. Quest 25 läuft (wie nach Bettys Eintrag 14), die Katzen sterben nacheinander: erst die letzte setzt Kennzeichen 420, Betty hat sofort Erste-Hilfe-Kästen und Medikits, und genau ein Söldner mit den Sprüchen von UB, nicht Tex, sagt es (`QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS`); auch in 20 weiteren Versuchen mit Tex und dem Spielercharakter sagt es nie Tex. Am nächsten Tag ist die Ware noch da, obwohl Quest 25 läuft. Das Gespräch mit Betty bringt ihren Eintrag 15: Quest 25 erledigt, Erfahrung für den Trupp, der Verlauf nennt die Quest von UB, das Spiel geht weiter. Mit `-` (JA2): eine tote Blutkatze setzt kein Kennzeichen 420, Devins Bestand bleibt. |
| `raul-suicide` | Mit UB: Aktion 306 in H7, wo Raul nicht ist, tut nichts. In I11 mit Kennzeichen 406 löst Rauls Eintrag 21 Aktion 306 aus: Raul sprengt sich mit einer Handgranate in die Luft und stirbt, an seinem Platz liegen weder Ware noch Geld, ein Söldner mit den Sprüchen von UB sagt `QUOTE_GREETING`, einer (ein anderer, wenn es zwei gibt) `QUOTE_SMALL_TALK`. Das Verlassen des Gesprächs mit Kennzeichen 413 bringt keinen Spruch über Raul. Der Spielstand von vorher kennt die Sprengung nicht: Raul anders getötet lässt Ware und Geld fallen, jeder Gegenstand mit einer Falle von 4 bis 9, das Geld mit 10, niemand sagt etwas. Der Spielstand von danach kennt sie. Mit `-` (JA2): Perko auf demselben Platz lässt Ware und Geld ohne Fallen fallen, niemand sagt etwas. |
| `crashscene` | Mit UB liegen nach der Landung acht Söldner und Jerry am Boden (Söldner 3 bis 7 Lebenspunkte und Atem verloren, keine Aktionspunkte, Zeiten des Originals, Jerry auf 15109 unverletzt), Quest 24 läuft. Die Bedienung ist gesperrt, M, Speichern, Laden und Optionen tun nichts. Jeder steht nach mindestens einer Sekunde auf, der eigene Charakter sagt dabei etwas, Jerry steht als Letzter auf, ohne Zitat 80, und die Antenne knackt. 4 Sekunden danach kommt das Fenster zur Antenne (OK), dann Jerrys Gespräch: Aktion 301 vor 302, Jerry dazwischen, „lahme Ausrede“, „Brr“ 15 Sekunden später nur in H7 an der Oberfläche. Speichern während der Szene und Laden: Wer lag, liegt wieder, wer aufstand, steht; ein Spielstand ohne Szene gibt die Bedienung frei; ein Gegner in Sicht beendet die Szene, ohne dass jemand liegen bleibt. Ein Spielstand aus Jerrys Gespräch beendet es beim Laden sofort, ein abgeschnittenes Gespräch endet nach 3 Sekunden ohne Dialog. Aktion 302 und 301 nach dem Ende sagen nichts mehr. Im Kampf in H7 wartet das Fenster, nach dem Kampf kommt es mit dem Gespräch und nur einer „lahmen Ausrede“. Zieht der Trupp vor dem Fenster nach H8 (fällig auf der Karte, fällig in H8, gespeichert und geladen in H8): kein Fenster, kein Wort, Gespräch vorbei, Quest 24 läuft, Laptop kaputt. Die Selbsttests mit 8 Söldnern verlassen die Karte direkt zum Absturz, weil Jerry höchstens 6 nimmt. Mit `-` (JA2): niemand liegt, kein Jerry, keine Quest 24. |
| `jerrymap` | Mit UB und 7 Söldnern begrüßt Jerry den Trupp (0, 1). Zeitraffer: 11, dann 12, 12, die Zeit läuft nicht. Auf 3 Söldner entlassen: 13. Schnellspeichern, alle entlassen: 25, 25. Schnellladen: 3 Söldner, die Sätze sind gemerkt, kein neuer Gruß. Auf 6 anheuern und vom Laptop zurück, gleich darauf schnell laden: Im geladenen Spiel mit 3 Söldnern sagt Jerry nichts. Erneut auf 6 und zurück: 24 (volle Ladung). Der nächste Zeitraffer bringt 21, das Video und die Landung mit 6. Nach der Landung und nach dem Laden eines Spielstands von dort schweigt Jerry und die Zeit läuft. Nur mit UB. |
| `laptopquest` | Mit UB ist der Laptop nach der Landung kaputt: A.I.M., M.E.R.C., I.M.P., Bestatter und Blumen zeigen den kaputten Link, auch nach Speichern und Laden; die Antwort eines Söldners von A.I.M. und die Erinnerung von I.M.P. warten. Der Trupp betritt J11: Miguels Mail dazu wartet auch. Alle Söldner tot: Die Karte meldet es nach 50 Bildern. Bettys Sender über den echten Handelsbildschirm kaufen: Fenster, Quest 24 erledigt, Geld stimmt, der Sender bleibt bei niemandem. Die Mails der Quest 24 kommen je einmal in der Reihenfolge des Originals (Pilot vermisst, Kontakt aufnehmen, A.I.M.-Werbung 1, M.E.R.C.-Werbung 1, A.I.M.-Werbung 2, Miguel Hallo), mit dem Betreff aus `email25.edt` (vom Test selbst gelesen) und Miguel als Absender im Mailprogramm, danach die wartenden Mails (nicht die eines inzwischen toten Söldners) und zuletzt Miguels Entschuldigung für J11. Beim Verlassen des Handels genau ein Satz eines Söldners, kein neuer Sender am nächsten Tag, nach Speichern und Laden alles gleich. „Kontakt aufnehmen“ dreimal öffnen: nach 4 Stunden genau ein „Verstanden“, erneutes Öffnen plant keins mehr; ein zweites Ende von Quest 24 bringt keine Mail. I12 bringt keine zweite Entschuldigung, J13 einmal „Miguel krank“ (Laden in J13 schickt nichts), J14-1 einmal Enricos „Pilot gefunden“ mit Betreff aus `email25.edt`; mit Jerry tot kommt sie nicht, der Tunnel gilt trotzdem als erreicht. Mit Manuel im Team kommen seine Mail und Miguels Mail über Manuel statt der Entschuldigung. Geschenke: ein Söldner von A.I.M. vor dem Reparieren ohne, danach mit dem Kampfmesser (`SAM_GARVER_COMBAT_KNIFE`), einer von M.E.R.C. mit Schirm, Feldflasche, Uhr und Messer, der eigene Charakter und Manuel ohne, ein volles Inventar bekommt nichts und verliert nichts. Speck: erster Besuch 76-82, der nächste 88-93, danach und nach Speichern und Laden der übliche Gruß. Mit `-` (JA2): keine Quest 24, die Seiten öffnen, keine Geschenke, keine Mail und kein Absender von UB. |
| `recruit` | Mit UB sagen die Söldner mit den Sprüchen von UB im geladenen Sektor beim Anwerben von Manuel, Biggens oder Tex einen Spruch dazu (PATCH194): erst die übrigen in Teamreihenfolge, dann Gaston, zuletzt der Angeworbene. Manuel: der eigene Charakter, Stogie, Gaston, Manuel; der Söldner von A.I.M. sagt nichts. Tex mit Gaston außerhalb des Sektors: ohne Gaston. Biggens danach: auch Manuel und Tex, Gaston vor Biggens; alle 14 Sprüche der drei Anwerbungen laufen in dieser Reihenfolge nacheinander ab, ohne die Oberfläche zu sperren. Dann zwei neue Spiele: H10 zuerst betreten bringt Manuel nach H10 (Profilsektor, Soldat, `ub.npc.placed`), nach einem freundlichen Gespräch ohne Anwerben verlässt er beim Verlassen von H10 die Karte, I9 und H10 bleiben danach ohne ihn; I10 bringt Tex (Fakt 402). I9 zuerst bringt Manuel nach I9, H10 bleibt ohne ihn; ein Spielstand in H10, der Manuel nie gesetzt hat, setzt ihn beim Laden nicht. Ein viertes Spiel mit Stogie, der Biggens überreden kann, in I13 (Spielstand vor dem Gespräch): Anwerben bringt die Frage nach der einmaligen Gebühr (`NS_UB_HIRE_FOR_ONE_TIME_FEE`, Betrag `sSalary`). Ja mit zu wenig Geld: nichts gebucht, im nächsten Bild ein OK-Fenster (`NS_UB_CANNOT_AFFORD_NPC`), nach dem Schließen Eintrag 0 (Fakt 427). Nein: Eintrag 0, nichts gebucht, kein zweites Fenster. Ja mit dem Geld: Konto genau um die Gebühr kleiner, genau eine Zahlung `PAYMENT_TO_NPC` an Biggens, Eintrag 1, Biggens im Team, Fakt 421 (Rudys Eintrag 5 erfüllt), die Sprüche beim Anwerben; erneutes Gespräch, Speichern und Laden buchen nichts dazu. Mit `-` (JA2): H10, I9 und I10 betreten ändert die Sektoren von Dimitri und Slay nicht, Dimitri anwerben bringt keinen dieser Sprüche; Devins Frage (Aktion 211) zeigt `HIRE_PROMPT` mit Tagessatz, Ja bucht nichts, bringt Eintrag 1 und keinen Fakt 421. |
| `tex` | Mit UB drei neue Spiele: Tex liegt in I10 im Sterben, dann ist er tot; das freundliche Gespräch mit Betty bringt beide Male keinen Eintrag 11 (Spruch 35), die Oberfläche bleibt bedienbar. Zweites Spiel: Tex wird angeworben, ohne dass Betty ihn vorgestellt hat (mit Tarnung), danach dasselbe bei Betty. Drittes Spiel: in I10 bringt das freundliche Gespräch mit Betty die Vorstellung, Betty 35, Tex 13, Betty 36, Tex 14, Betty 37; Tex spült vorher (Aktion 307, der Klang liegt in den Daten), kommt nach 13374, hat danach heute als Gesprächstag (Aktion 308), die Oberfläche ist wieder frei. Mit Kennzeichen 404 (direkt gesetzt, den Kauf prüft `dealers`) wirbt der Trupp ihn an: Aktion 309, Tex genau einmal im Team, Tarnung 100, Fähigkeit 2 `CAMOUFLAGED`, das große Gesicht ist `b64c.sti` mit Augen 13/34 und Mund 13/55, der Spielercharakter und zuletzt Tex sagen den Spruch zum Anwerben. Entlassen bekommt er seine Fähigkeit 2 von vorher zurück (laut Daten keine, das Protokoll nennt den Wert). Mit `-` (JA2): Darrels Eintrag 11 (Bettys Nummer) kann ohne Slay kommen, Slay angeworben behält Fähigkeit 2 und das große Gesicht `b64.sti`. |
| `biggens-bombs` | Mit UB in I13: Die Ausgänge 12422 und 12423 führen nach I13-1, 14 Fernzünder-Bomben mit Frequenz 51 liegen am Mineneingang, der Trupp darf keinen der beiden Ausgänge nehmen (das Original sperrte nur 12422). Ein Söldner, der über Biggens' Warnung geht (Aktionsgegenstand 26), bleibt auf der Warnung stehen, Biggens sagt Eintrag 16; beim zweiten Mal geht er weiter, Biggens schweigt. Biggens auf 15621 mit Eintrag 15 (Aktion 305) zündet die Bomben: Der Eingang stürzt ein (`ub.biggens.detonated`), die Ausgänge sind weg, der Schutt liegt auf 12745 und bleibt, auch wenn die übrigen Bomben danach hochgehen; die Temp-Datei von I13 entfernt beide Ausgänge (`SLM_REMOVE_EXIT_GRID`), die von I13-1 den Ausgang 12897. Eine zweite Explosion ändert nichts. Nach Verlassen und Betreten von I13 und nach Speichern und Laden unverändert; in I13-1 fehlt der Ausgang auf 12897, auf 13057 und 12897 liegen die Dekorationen 5 und 6, auch nach Speichern und Laden dort. Aus dem Spielstand davor: Sprengstoff eines Söldners auf 12421 lässt den Eingang stehen, mit Biggens für seine Gebühr im Team sind beide Ausgänge frei. Mit `-` (JA2): I13 ohne Sperre, Aktionsgegenstände 25 und 26 halten niemanden an, Devin sagt nichts, die Temp-Datei von I13 hat keinen Eintrag vom Typ 22, kein Zustand von UB. |
| `ubsave-refused` | JA2 lehnt einen Spielstand von UB ab, und das laufende Spiel bleibt erhalten, ohne die Quest von UB. |
| `restart` | Vier Läufe mit einem `HOME` wie auf dem iPad (ein Speicherordner für beide Spiele), auch JA2 mit `unfinished_business_dir` in ja2.json (wie ein `Data-UB` neben `Data`): JA2 und dann UB starten ein neues Spiel, speichern als `restart-ja2` bzw. `restart-ub` und tippen auf Speichern der Touch-Leiste: `QuickSave` bzw. `UBQuickSave` entsteht, der Schnellspeicher des anderen Spiels bleibt unverändert (Zeit und Größe), UB speichert mit `ub.version` 15, JA2 ohne Mod und ohne Zustand von UB. Dann lädt jedes Spiel in einem neuen Prozess aus dem Hauptmenü zuerst den Spielstand des anderen: abgelehnt mit der Meldung von `GetLoadRefusal`, das Spiel bleibt im Hauptmenü bzw. Ladebildschirm; dann den eigenen: kein Intro-Bildschirm, niemand liegt, Ankunft und Quest wie beim Speichern, JA2 ohne Mod. Eine Spielstunde später speichert es als `restart-ja2-2` bzw. `restart-ub-2`; Laden der Touch-Leiste und Ja lädt den eigenen Schnellspeicher; Speichern der Touch-Leiste schreibt ihn danach neu, der Schnellspeicher des anderen Spiels (jetzt in beiden Richtungen vorhanden) bleibt unverändert. Braucht UB-Daten. |
| `restart-save`, `restart-load` | Die Läufe von `restart`, einzeln nicht sinnvoll: `restart-save` startet ein neues Spiel und speichert, `restart-load` lädt in einem neuen Prozess. Das Skript ruft sie mit dem passenden `ja2.json` auf. |
| `ub-data-missing` | UB ist gewählt (Mod in `ja2.json`), `unfinished_business_dir` zeigt auf einen leeren Ordner, wie ein falsch kopiertes `Data-UB` auf dem iPad: Das Spiel endet über den Fehlerweg (Code 134 oder „Game has been terminated“ im Protokoll), nicht durch eine Frist, und Ausgabe oder `ja2.log` enthalten beide Hälften der Meldung („Unfinished Business data not found“ und „Keine Daten von Unfinished Business“). Braucht keine UB-Daten, läuft auch mit `-`. |
| `load` | Ein vorhandener JA2-Spielstand lädt noch. |

`SAVE` ist ein beliebiger JA2-Spielstand. Exit-Code 0 heißt bestanden, 1 fehlgeschlagen, 77
Daten fehlen. Jeder Test darf höchstens 300 Sekunden laufen. `sectors` und `sectors-hard` brauchen
je etwa anderthalb Minuten.

### Touch-Modus

Mit `SELFTEST_TOUCH=1` läuft ein Test im Touch-Modus (das Skript setzt `JA2_SELFTEST_TOUCH=1` und
schreibt `touch only` in die Ausgabe): Jede Eingabe an den geprüften Stellen ist ein Fingertipp
(`FingerDown`/`FingerUp`) in die Mitte des Knopfs oder der Fläche, statt einer Taste, eines direkten
Rückrufs oder einer gesetzten Antwort des Meldungsfensters, und eine Taste lässt den Test scheitern
(„touch only: the test pressed key …“). Prüfungen, die nur Tasten betreffen (LEERTASTE, ESC und
RÜCKTASTE in `ending`), laufen dann nicht. An Stelle der Tasten tippt der Test auf die Touch-Leiste:
`crashscene`, solange jemand liegt, ins Sichtfeld und auf Speichern und Laden (keine Meldung, kein
anderer Bildschirm, kein `UBQuickSave`), nach dem Aufstehen auf Laden (die Ja/Nein-Frage kommt,
Nein lässt das Spiel); `ending` statt Strg+L in der Wartezeit in K16 und in der ersten
Abschiedszeile, dazu im ersten Bild nach der Frage am Schalter und nach den Abschieden (keine
Meldung, kein Lade- oder Speicherbildschirm, kein Schnellspeicher). `mainmenu` tippt zusätzlich auf
„New Game“ und erwartet die Optionen eines neuen Spiels. Sprüche werden auch im Touch-Modus
übersprungen. `jerrymap` speichert und lädt dort ohne Alt+S/Alt+L, mit dem, was die Tasten aufrufen
(das ist nicht Gegenstand der Prüfung). `restart` lädt im Touch-Modus über das Hauptmenü („Load
Game“), einen Tipp auf den Platz und auf den Knopf zum Laden, den fremden Spielstand mit einem Tipp
auf OK der Meldung, wie ein Spieler auf dem iPad; ohne Touch-Modus lädt es direkt. Die UB-eigenen
Bildschirme laufen so:

```sh
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB mainmenu
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB helicrash
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB crashscene
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB jerrymap
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB laptopquest
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB recruit
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB tex
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB quotes
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB morris
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB controlpanel
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB missileswitch
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB ending
SELFTEST_TOUCH=1 tools/selftest.sh $BUILD $JA2 $UB restart
```

`complexwalk` (Ladebilder der Treppen) braucht keine Eingabe und läuft nicht im Touch-Modus.

### Test des Umwandlungsskripts

```sh
tools/test-ub-convert-videos.sh
```

Braucht keine Spieldaten und keinen Build. Der Test baut in einem temporären Ordner (`TMPDIR`
wählt, wo) ein künstliches `intro.slf` aus zwei Clips, die ffmpeg erzeugt, und prüft
`tools/ub-convert-videos.sh`: Beide Videos entstehen als MPEG-PS mit MPEG-1-Bild und MP2-Ton, ohne
liegengebliebene Zwischendateien. Ein zweiter Lauf ohne `--force` lehnt ab und lässt die Dateien
unberührt, `--force` überschreibt. Ohne `--out` schreibt es in den UB-Ordner, ein vorhandener Ordner
`Intro` wird benutzt. Ein Ziel im Repository, ein fehlender Eintrag, ein fehlendes `INTRO.SLF`,
fehlendes ffmpeg, ffmpeg ohne Bink-Decoder und falsche Argumente geben eine Meldung und einen
Fehlercode. Exit-Code 0 heißt bestanden, 1 fehlgeschlagen, 77 ffmpeg, ffprobe, python3 oder der
Bink-Decoder fehlen.

### Unit-Tests

```sh
$BUILD/ja2 -unittests
GTEST_FILTER='UB*' $BUILD/ja2 -unittests
```

Braucht keine Spieldaten (Tests, die Originaldaten brauchen, überspringen sich). Den Filter nimmt
das Spiel nur über die Umgebungsvariable `GTEST_FILTER`, nicht als `--gtest_filter`. Zu UB gehören
unter anderem `UBLauncher.*` (Spielwahl im Launcher: Mod-Liste beim Wechsel JA2/UB, Prüfung des
UB-Ordners, Speichern der Einstellungen), `UBStartup.*` (Startfrage auf dem iPad) und `MpegVideo*`.
Dazu kommen `cargo test --workspace` im Ordner `rust` und die JUnit-Tests des Android-Launchers
(`UnfinishedBusinessTest`, `Ja2JsonFileTest`), die nur in der CI laufen.

### Test der Paketprüfung

```sh
tools/selftest.sh $BUILD - - check-package
```

Braucht keine Spieldaten und keinen Build, nur `zip`; der Job `lint` der CI führt ihn aus. Der Fall
baut im temporären `HOME` sieben ZIPs und prüft `tools/check-package.sh` damit: eines in Ordnung,
mit `editor.slf`, `empty.slf` und dem Testclip `testclip.mpg` (Exit-Code 0), eines ohne die Mod,
eines mit `intro/intro.mpg`, eines mit einer fremden Datei in der Mod, eines mit einem Ordner
`Data-UB`, eines mit einer `.smk` und eines mit `Data/MAPS.SLF` (je 1), dazu ein Skript, das sich
wie ein AppImage mit der Mod entpacken lässt und mit relativem Pfad geprüft wird (0), und der Aufruf
ohne Argument (2).

## CI

Der UB-Branch hat einen eigenen Workflow, `.github/workflows/ub-ci.yml` („UB CI“). Er läuft bei
jedem Push auf `feature/unfinished-business`, außer wenn sich nur `docs/` oder Markdown-Dateien
ändern, und lässt sich unter Actions → UB CI → „Run workflow“ von Hand starten. Ein neuer Lauf
auf demselben Branch bricht den laufenden ab. `github-ci.yml` bleibt unverändert und läuft wie
bisher nur für `master`, `nightly`, Tags und Pull Requests.

| Job | Runner | Was er tut |
|---|---|---|
| `Linux` | ubuntu-22.04 | Build mit gcc 10 und der Rust-Version aus `min-rust-version`, `cargo test`, `ja2 -unittests` (die UB-Tests, die Originaldaten brauchen, überspringen sich), `ja2-launcher -help`, AppImage |
| `Linux mingw64` | ubuntu-24.04 | Build für Windows mit mingw64, ZIP; danach mit wine `ja2.exe -unittests` und `cargo test --target x86_64-pc-windows-gnu` (`WINEPATH` zeigt auf `SDL3.dll` und die mingw-Laufzeit) |
| `Android` | ubuntu-22.04 | APK (Debug, ohne Signaturschlüssel), danach die JUnit-Tests des Launchers (`testDebugUnitTest`, Zahl der Tests je Klasse im Schritt „Kotlin unit test summary“, Bericht als Artefakt bei Fehler) |
| `lint` | ubuntu-latest | Selbsttest `check-package`, `cargo fmt --check` und `cargo clippy --all-targets --all-features -- -D warnings` |
| `mac` | wählbar | nur von Hand mit `macos` an, Runner über `mac_runner` (`macos-15`, `macos-15-intel`, `macos-latest`, `macos-14`); Build, Tests, `.dmg`; danach hängt „Check bundle“ das `.dmg` ein (`hdiutil attach -nobrowse -readonly`), prüft `JA2 Stracciatella.app/Contents/Resources` mit `tools/check-package.sh` und warnt bei Bibliotheken außerhalb von macOS und dem Bundle (`otool -L`; Bibliotheken über `@rpath/`, `@executable_path/` und `@loader_path/` müssen als Datei in der App liegen) und bei einem Startskript ohne Ausführrecht |

Build und Tests übernehmen die unveränderten Skripte `.ci/ci-setup.sh` und `.ci/ci-build.sh`.
Danach prüft `tools/check-package.sh` jedes Paket (AppImage, ZIP, APK, im Job `mac` das eingehängte Bundle): Die Mod
`unfinished-business` mit `manifest.json` muss darin sein, in ihr nur `.json`- und `.lua`-Dateien,
und nirgends Originaldaten (`.bik`, `.smk`, `intro.mpg`, `missileending.mpg`, ein Ordner `Data-UB`,
eine `.slf` außer `editor.slf` und `empty.slf`). Die Prüfung läuft auch mit der Bash 3.2 von macOS.
Die Pakete liegen
als Artefakte `ub artifacts <Job>` am Lauf (etwa „ub artifacts Linux mingw64“); veröffentlicht wird
nichts. macOS läuft nicht von selbst, weil die macOS-Runner für den Fork oft keine Kapazität haben;
hat ein Lauf nach 15 Minuten noch keinen Runner, bricht man ihn von Hand ab (`gh run cancel`).
