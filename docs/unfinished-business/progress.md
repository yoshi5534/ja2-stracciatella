# Unfinished Business: Fortschritt

Stand: Ende von Etappe 2a (Welt ohne Arulco), Dezember 2026. Anleitung: [README.md](README.md).

## Bekannte Grenzen

**Strategie und Sektoren**
- Es gibt noch keine Gegenangriffe, auch nicht den ersten auf H7 (Etappe 2b). Die Gegner bleiben,
  wo sie zu Beginn stehen. Ihre Stärke richtet sich noch nach den Regeln von JA2 (PATCH136,
  Etappe 2b).
- Tunnel und Komplex (J14, K14, K15, L15) sind von J13 aus zu Fuß noch nicht erreichbar, das
  Kraftwerk gehört zu Etappe 3. Die Selbsttests setzen den Trupp dort ab.
- K16 lässt sich auf der Karte nicht auswählen. Nur die Selbsttests `sectors` und `sectors-hard` betreten den Sektor.
- Die Karte L15_B3 hat nur 27 Plätze für Gegner. UB setzt dort auf allen drei Schwierigkeiten 28 ein,
  einer davon erscheint in der taktischen Ansicht nicht.
- Ein neues Spiel legt jetzt eine leere Historie-Datei an, statt sie zu löschen (`History.cc`). Das
  gilt auch für JA2 und ist dort harmlos.
- UB hat für K16 kein Radarbild: `RADARMAPS.SLF` enthält kein `K16.STI`, und `K16.DAT` enthält
  kein eingebettetes Bild. Das Radar bleibt dort leer. Früher brach das Laden des Radarbilds mit
  einer Ausnahme ab, das Bild aus Arulco erschien nie.
- Was der Spieler über Gegner im Untergrund weiß, liest das Spiel noch aus den Merkern des
  Sektors an der Oberfläche.
- Verschiebt man die Landezone in einen Sektor, der dem Spieler nicht gehört, erscheint noch die
  Meldung von JA2, der Luftraum sei nicht gesichert.
- `QUEST_DESTROY_MISSLES` gehört zu Etappe 3. Bis dahin ist die Questliste leer.
- `I10A.DAT` wird im Spiel nie geladen. Nur der Selbsttest prüft die Karte.

**Laptop**
- Bobby Ray's und die Versicherung zeigen die vorhandene Seite „nicht gefunden“. Die Werbung der
  Versicherung auf der AIM-Seite führt ebenfalls dorthin.
- Enricos UB-E-Mail, der AIM-Rabatt, M.E.R.C. ab dem ersten Tag und die UB-Händler folgen in
  Etappe 4 und 5.

**Spielstart**
- Jerry, Absturzszene und Absturzanimation fehlen (Etappe 5).
- Wer nach dem Spielstart angeheuert wird und in H7 ankommt, kommt noch mit dem
  JA2-Hubschrauber (Etappe 5).

**Söldner und Gegenstände**
- Söldner, ihre Ausrüstung und die Gegenstandstexte sind noch die von JA2: `JA25PROF.DAT` und
  `ITMDSC25.EDT` werden nicht gelesen (Etappe 4).
- UB belegt Nummern von Figuren und Gegenständen neu, und einige UB-Dateien ersetzen schon die
  von JA2. Bis Etappe 4 können deshalb Gesicht, Dialogtexte oder das kleine Bild eines
  Gegenstands nicht zum Namen passen.
- Die UB-Gegenstände 67, 68, 116 bis 118, 120 und 336 gibt es erst ab Etappe 4. Nicht definierte
  Gegenstände auf UB-Karten werden mit einer Warnung im Log weggelassen, auch in den Taschen der
  Gegner. Ist die Munition in einer Waffe nicht definiert, ist die Waffe leer und behält ihr
  Standardmagazin. Hat die Waffe keins, wird sie ebenfalls weggelassen (ae2f74c7b, 3e02b72e3).

**Spielstände**
- Die Meldungen beim Verwechseln von UB- und JA2-Spielständen gibt es nur auf Englisch.
- UB und JA2 haben getrennte Schnell- und Autospeicherstände (`UBQuickSave`, `UBAuto01` …). Im
  selben Konfigurationsordner teilen sie sich aber `Error` und den Ordner für selbst benannte
  Spielstände.
- UB-Schnellspeicherstände von vor Commit 1a8ff28d2 heißen `QuickSave`. Schnellladen findet sie
  nicht mehr, der Ladebildschirm zeigt sie noch an.
- UB-Spielstände aus Etappe 1 und aus anderen Versionen der Mod lehnt das Spiel mit einer Meldung
  ab (7474e2d43).
- Dead is Dead mit UB ist nur im Code geprüft, nie gespielt.

**Fehler, die JA2 auch ohne UB hat**
- Schnellladen tut nichts, bis einmal ein Ladebildschirm offen war, und auch nicht nach dem
  Benutzen des Speicherbildschirms.

## Patches

Grundlage ist die Patch-Tabelle aus
[Issue #254](https://github.com/ja2-stracciatella/ja2-stracciatella/issues/254): alle Einträge der
Prioritäten 1 und 2, dazu PATCH041 und PATCH042. „Vorlage“ ist der Commit in
[ja2-ub-comparison](https://github.com/ja2-derek/ja2-ub-comparison), denn manche Patches haben
mehrere. Die Commits unter „Commit oder Grund“ gehören zu diesem Repository.

- **erledigt**: in diesem Branch umgesetzt
- **schon vorhanden**: konnte Stracciatella bereits
- **offen**: fehlt ganz oder teilweise. Das gilt auch, wenn es die JSON-Datei schon gibt, die Mod
  den UB-Wert aber noch nicht setzt. Die Etappe ist nach dem
  [Entwurf](../superpowers/specs/2026-12-13-unfinished-business-design.md) geschätzt.
- **weggelassen**: bewusst nicht übernommen

| Priorität | erledigt | schon vorhanden | offen | weggelassen |
|---|---|---|---|---|
| 1 | 7 | 5 | 19 | 0 |
| 2 | 26 | 2 | 74 | 0 |
| 0 (PATCH041/042) | 0 | 0 | 2 | 0 |

### Priorität 1

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH018 | 4c74b47c | Campaign/StartSeq | introduce START_SECTOR_X and START_SECTOR_Y defines | schon vorhanden | Startsektor kommt aus `game.json`, die Mod setzt H7 (2949bcfbd) |
| PATCH020 | c41920c5 | TileEngine/Tileset | add tileset enum entries | schon vorhanden | `World_Tileset_Enums.h` |
| PATCH025 | c8b1c1c8 | Engine/TileEngine | add hack necessary to render the fan in J13 | offen | Etappe 3 (Ventilator). `Z_AWARE_DYNAMIC_TILE` (PATCH024) fehlt auch |
| PATCH055 | 0dee07fd | Engine/DisableFeature | no strategic ai | erledigt | Schalter `queen_ai`: keine Garnisonen, Patrouillen und Pläne der Königin (39d57ad39) |
| PATCH058 | dfc2997a | Campaign/StartSeq | handling game start sequence | offen | Teilweise: Der Trupp landet auf den Absturzfeldern in H7 (e2485020f, 562db37bc). H7 gehört nach der Landung dem Spieler (db7dc2518). Es fehlen Jerry und die Absturzszene, Etappe 5 |
| PATCH061 | 805fd3a2 | Data | renamed some resource files | offen | Teilweise: Die Karten kommen aus dem UB-Ordner (391142fca). Die Gegenstandstexte aus `ITMDSC25.EDT` fehlen, Etappe 4 |
| PATCH096 | 38c8a340 | Campaign/Quests | adding UB quests and events | offen | Etappe 3 |
| PATCH110 | 5d7b2b7f | Data | DATA - update strategic movement costs | erledigt | 92e840de2. Wo UB für Hin- und Rückweg verschiedene Kosten hat, gilt der höhere Wert |
| PATCH111 | 9cd5b3a7 | Data | DATA - update SAM air control table | erledigt | Luftraumtabelle nur Nullen (92e840de2) |
| PATCH112 | 42e4908e | Data | DATA - update town sectors | erledigt | Varrez (H11, I10, I11) und die verlassene Mine (I13), alle anderen Städte ohne Sektoren (92e840de2) |
| PATCH118 | 426c6966 | Map | supporting new map format | offen | Teilweise: Alle 24 Karten (Format 5.0/26) laden, eine fehlende Karte ist ein Fehler (391142fca, 16f3272e7, c688c9058). Die Unterscheidung alter und neuer Karten fehlt |
| PATCH118 | 842ad3ab | Map | MAP - handling diff map versions | schon vorhanden | `ValidateAndUpdateMapVersionIfNecessary` in `Map_Information.cc`. Die Vorlage stellt nur die JA2-Funktion wieder her |
| PATCH118 | 8490de54 | Map | MAP - new map minor version and radarmap handling | offen | Teilweise: Fehlt ein Radarbild (K16), bleibt das Radar leer (7e115da31). Format 27 fehlt, die Originalkarten haben Format 26 und kein eingebettetes Radarbild |
| PATCH119 | a9d2a98a | TileEngine/Tileset | MAP - handling of JA25 new tilesets | schon vorhanden | `WorldDef.cc` |
| PATCH120 | e3baf3c7 | TileEngine/Tileset | TILESET - handle new default tileset | schon vorhanden | `WorldDef.cc`, `GetDefaultTileset` |
| PATCH121 | 8fb81ae1 | Campaign/StartSeq | special handling for sector H7 | erledigt | e2485020f, 8da0f4132 |
| PATCH123 | 5171b51f | Campaign/Sectors | handling UB mission specific explosions and bomb triggers | offen | Etappe 3 |
| PATCH127 | 06b484eb | StrategicAI | SAI - update sector status | offen | Etappe 2b |
| PATCH127 | 802bb5cc | StrategicAI | SAI - Strategic AI 2.5 | offen | Etappe 2b |
| PATCH127 | 838de8af | StrategicAI | SAI - Strategic AI 2.5 | offen | Etappe 2b |
| PATCH127 | 88f97d74 | StrategicAI | handle update SAI | offen | Etappe 2b |
| PATCH128 | 62538090 | Campaign/Sectors | no omerta | erledigt | Omerta hat in UB keine Sektoren (92e840de2), die Abfrage in `Player_Command.cc` greift nie |
| PATCH128 | d903dcc0 | Campaign/Sectors | no omerta | erledigt | Wie oben, die Abfrage in `Keys.cc` greift nie |
| PATCH140 | 9380b39c | Campaign/NPC | Logic related to NPC Morris | offen | Etappe 3 |
| PATCH140 | 05b0fc15 | Campaign/Quests | main quest DESTROY MISSLES | offen | Etappe 3 |
| PATCH141 | 608bdd8c | Campaign/Sectors | CAMPAIGN - more power generator fan logic | offen | Etappe 3 |
| PATCH141 | 63ddc4f2 | Campaign/Sectors | PowerGen sector logic | offen | Etappe 3 |
| PATCH166 | 7f55d90a | Campaign/Sectors | Campaign - sector modification | offen | Etappe 3 |
| PATCH167 | f894c8d8 | Campaign/Sectors | CAMPAIGN - handling the complex entrance gate | offen | Etappe 3 |
| PATCH189 | 06787459 | StrategicAI | SAI - supporting gsGridNoForMapEdgePointInfo | offen | Etappe 2b |
| PATCH191 | e733702d | StrategicAI | SAI - set enemy encounter code on enemy invasion | offen | Etappe 2b |

### Priorität 2

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH006 | 45ecca24 | Data | add new sounds | offen | Etappe 4 |
| PATCH013 | 3a1f55d9 | DisableFeature | no meanwhiles | erledigt | Schalter `meanwhiles` (31eed03fc, 442078037) |
| PATCH014 | 0bb5e26b | DisableFeature | no medical deposits | erledigt | Schalter `medical_deposits` (7474e2d43) |
| PATCH015 | 588051ec | DisableFeature | no insurance | erledigt | Schalter `insurance`: kein tägliches Ereignis (442078037), die Seite ist nicht erreichbar (7474e2d43) |
| PATCH016 | 91cf4f8c | Campaign/Civ | decrease penalty for killing civillians | offen | Etappe 5. Abzug ist −5 statt −1. Die Loyalität der Städte fällt mit dem Schalter `town_loyalty` schon weg (7474e2d43) |
| PATCH019 | 9a40d982 | Campaign/NPC | disable events related to Slay | offen | Etappe 5 |
| PATCH031 | 647a37b2 | Items/Weapons | deactivate LARGE_CREATURE_GAS | offen | Etappe 4 |
| PATCH033 | b6afc268 | Engine/TileEngine | play BREAK_LIGHT_IGNITING sound in NewLightEffect() | offen | Etappe 4. Braucht den Ton aus PATCH006 |
| PATCH043 | 0fd9e964 | Engine | add IsGridNoInRadiusOfSweetSpot() | offen | Etappe 3 |
| PATCH044 | ec4c3ae6 | TileEngine/SOLDIER_Z | use SOLDIER_Z flag (AKA soldier Z buffer writing) to render soldiers near "The Fan" | offen | Etappe 3. Braucht PATCH041/042 |
| PATCH045 | 59c65c26 | DisableFeature | no terrorists | erledigt | Schalter `terrorists` (442078037) |
| PATCH046 | fedc5df4 | DisableFeature | no carmen | erledigt | Schalter `terrorists` (442078037, 7474e2d43) |
| PATCH050 | 2fea69f3 | DisableFeature | no air raid | schon vorhanden | Luftangriffe gibt es in Stracciatella nicht |
| PATCH051 | 62a63c43 | DisableFeature | no BobbyR | erledigt | Schalter `bobby_ray` (7474e2d43). Die Händler bekommen weiter ihren Nachschub |
| PATCH056 | 35652c98 | DisableFeature | no bloodcat ambushes | erledigt | Schalter `bloodcat_ambushes` (442078037) |
| PATCH056 | a9c717d1 | DisableFeature | no bloodcat ambushes | erledigt | Wie oben |
| PATCH056 | e66636c7 | DisableFeature | no bloodcats ambushes | erledigt | Wie oben |
| PATCH057 | 9e145f79 | Campaign/Progress | change player progress calculation | erledigt | `UB::CampaignProgress` (39d57ad39) |
| PATCH057 | df6f765f | Campaign/Progress | adapted the progress calc by sectors control | erledigt | Besitz unter `ub.owned_sectors` im Spielstand (39d57ad39) |
| PATCH058 | 15adc32d | Campaign/StartSeq | fIgnoreGetupFromCollapseCheck for the heli crash scene | offen | Etappe 5 (Absturzszene) |
| PATCH058 | 9e543a98 | Campaign/StartSeq | more NPC Jerry and game start heli-crash seq stuff | offen | Etappe 5 (Jerry, Absturzszene) |
| PATCH058 | a29e16d4 | Campaign/StartSeq | no intro video after main menu | erledigt | e2485020f |
| PATCH058 | 5e74e99a | Engine | Option to exit from strategic to intro screen | offen | Etappe 3 (Endvideo) |
| PATCH059 | 9f098ee0 | Campaign/NPC | no mike, no iggy, add morris | offen | Etappe 5 |
| PATCH060 | 06150414 | Items/Weapons | pros of VAL_SILENT | offen | Etappe 4 |
| PATCH060 | 1b971a8a | Items/Weapons | CHE_GUEVARA_CANTEEN can be used as a Canteen | offen | Etappe 4 |
| PATCH060 | 2fcceea5 | Items/Weapons | adding GL_FLARE | offen | Etappe 4 |
| PATCH060 | 32e1f0a8 | Items/Weapons | add new UB weapons and items | offen | Etappe 4. Bis dahin lässt c688c9058 unbekannte Gegenstände auf UB-Karten weg |
| PATCH065 | bd9b2013 | Merc/AIM | Laptop/AIM - change the merc hiring screen for the new simplified hiring arrangements | offen | Etappe 4 |
| PATCH071 | d8d42f65 | Laptop | using 2.5 email texts | offen | Etappe 5. `EMAIL25.EDT` wird nicht gelesen |
| PATCH072 | c708a1d4 | Merc/Contracts/Refund | A.I.M. refunds fully if merc is dismissed before arrival | offen | Etappe 4 |
| PATCH073 | 50caa976 | Merc | using UB soldier profiles | offen | Etappe 4. `JA25PROF.DAT` wird nicht gelesen |
| PATCH075 | dd4fa4a9 | Merc/MERC | Laptop/MERC - adding 2 new mercs (Stogie and Gaston) to M.E.R.C. roster | offen | Etappe 4 |
| PATCH076 | 9cc31a91 | Merc/MERC | Laptop/MERC - now we pay Speck upfront | offen | Etappe 4 |
| PATCH079 | c4c753ac | Laptop | no new merc email | offen | Etappe 4 |
| PATCH080 | a436e0da | Merc/Contracts/Refund | refund from M.E.R.C. | offen | Etappe 4 |
| PATCH081 | 27b6b89a | Merc/Contracts/Refund | handle differently if merc leaves the team before arrival | offen | Etappe 4 |
| PATCH082 | 7612a0a7 | Merc/Contracts | Laptop/IMP, adding new male voice #4 | offen | Etappe 4. Stimmen stehen in `imp.json`, Stimme 57 ist dort nicht eingetragen |
| PATCH082 | a3efafcc | Merc/IMP/NewVoice | skip under heavy fire quote if voice is the new one | offen | Etappe 4 |
| PATCH082 | c1ae1447 | Merc/IMP/NewVoice | Laptop/IMP, adding new male voice | offen | Etappe 4. Wie oben, fehlt in `imp.json` |
| PATCH086 | dc522ad9 | Merc/IMP | Laptop/IMP - replace personality quiz with skill/trait form | offen | Etappe 4. Das Formular ist vorhanden, die Mod setzt `imp.pick_skills_directly` noch nicht |
| PATCH088 | 62906730 | Merc/IMP | Laptop/IMP - grant extra attribute points if not all skills are selectedd | schon vorhanden | `IMP_Attribute_Selection.cc`, wirkt erst mit dem Schalter aus PATCH086 |
| PATCH090 | a42e25d6 | Merc/IMP | Laptop/IMP - update the main buttons | offen | Etappe 4 |
| PATCH093 | 286cd1cd | Merc/IMP | Laptop/IMP - IMP chars are level 4 at start | offen | Etappe 4. `starting_level` in `imp.json` ist noch 1 |
| PATCH094 | 05539371 | Merc/IMP | Laptop/IMP - IMP char always get 1 calico | offen | Etappe 4. `imp.json` unverändert, die Calico gibt es noch nicht |
| PATCH097 | 605de937 | Campaign/Quests | laptop fix quest | offen | Etappe 5 |
| PATCH099 | 36009e29 | Engine | Slight update to starting money | offen | Etappe 4. Mittel und schwer stimmen schon, auf leicht gibt es 45000 statt 40000 (`game.json`) |
| PATCH100 | 118be788 | DisableFeature | no creatures | erledigt | Schalter `creatures`, auch im Sci-Fi-Modus (442078037) |
| PATCH100 | eb598824 | DisableFeature | no monsters | erledigt | Wie oben |
| PATCH101 | 7d8f1dfd | DisableFeature | Ja25 no loyalty | erledigt | Schalter `town_loyalty` (7474e2d43) |
| PATCH102 | ad6cfbf0 | DisableFeature | Ja25 no militia | erledigt | Schalter `militia` (7474e2d43) |
| PATCH103 | 57e03be5 | DisableFeature | Ja25 no surrender | erledigt | Schalter `prisoners` (442078037) |
| PATCH104 | bbda2bb8 | DisableFeature | no queen | erledigt | Schalter `queen_ai` (39d57ad39) |
| PATCH104 | fecca3b3 | DisableFeature | Ja25 no queen | erledigt | Der Tod der Königin hat nur mit `arulco_events` Folgen (442078037, 7474e2d43) |
| PATCH107 | 672d4983 | Campaign/NPC | removing code of RPC and NPC who are not in JA 2.5 | offen | Etappe 5 |
| PATCH107 | de653828 | Campaign/NPC | removing code of RPC and NPC who are not in JA 2.5 | offen | Etappe 5 |
| PATCH108 | d2f4cc93 | Engine | Update strategic layer AutoResolve | offen | Teilweise: Der Spieler bekommt beim Zusammentreffen keinen Vorteil von 21 mehr (442078037). Weitere Unterschiede sind nicht geprüft |
| PATCH109 | 4ca0e17a | Campaign/Sectors | Disallow retreat from certain sectors at AutoResolve prompt | offen | Etappe 3. Rückzug ist überall erlaubt |
| PATCH113 | df4fd02e | LoadScreens | add loading screens | erledigt | Zuordnung für alle 23 Sektoren, H7 bis zum ersten Besuch von H8 mit dem Absturzbild (92e840de2) |
| PATCH123 | 63d4a343 | Campaign/NPC | HasNpcSaidQuoteBefore function | offen | Etappe 5 |
| PATCH124 | 9ad057c0 | Dealer | DATA - new arms dealer inventory | offen | Etappe 4. Dateien vorhanden, enthalten das Inventar von JA2 |
| PATCH125 | 22bf608d | Campaign/Sectors | no airport | erledigt | Schalter `helicopter` und `bobby_ray` (7474e2d43) |
| PATCH126 | 072a59ec | Campaign/Sectors | DATA - changed underground sectors; removed facilities | erledigt | Die acht UB-Ebenen (92e840de2), keine Minen (7474e2d43) |
| PATCH128 | a9715356 | Laptop | update email handling | offen | Etappe 5 |
| PATCH130 | cb699f1a | Campaign/Sectors | updated for UB map sectors | erledigt | Nur UB-Sektoren sind passierbar und wählbar (92e840de2, 7e115da31). Selbsttest `sectors` betritt alle 23 |
| PATCH131 | ba88eab1 | Campaign/Sectors | removed handling related to vanilla towns | erledigt | Städte ohne Sektoren (92e840de2), ohne Loyalität, Miliz und Minen (7474e2d43) |
| PATCH132 | 70809a14 | ArmsDealer | changed shops/armsdealer | offen | Etappe 4 |
| PATCH133 | 8e69b485 | ArmsDealer | changed shopkeeper cash handling | offen | Etappe 4 |
| PATCH134 | ca2beb4f | Campaign/Endgame | endgame sequence | offen | Etappe 3 |
| PATCH134 | e413c286 | Campaign/Endgame | endgame sequence | offen | Etappe 3 |
| PATCH135 | c6b4f522 | Campaign/Quests | disable some irrelevant vanilla quests and events | erledigt | Schalter `arulco_events` (442078037) |
| PATCH136 | 1bfb4e0d | StrategicAI | adjustment for enemy difficulty | offen | Etappe 2b |
| PATCH136 | 2ba45ed0 | StrategicAI | adjust enemy difficulty by team's exp level | offen | Etappe 2b |
| PATCH139 | d5c98164 | Tactical | TAI - adjust morale handling | offen | Etappe 5 |
| PATCH142 | ebf63d24 | Campaign/RPC | RPC biggens | offen | Etappe 5 |
| PATCH143 | 3d8d4c82 | Campaign/RPC | RPC Tex | offen | Etappe 5 |
| PATCH144 | b22a1440 | Campaign/NPC | civilians in UB towns | offen | Etappe 5 |
| PATCH146 | 241163eb | Campaign | updated cinematic videos | offen | Etappe 3 |
| PATCH147 | 67332318 | Merc/Contracts | more merc hiring stuff | offen | Etappe 4 |
| PATCH150 | 1e5d775f | Campaign/NPC | update civilian quotes for UB | offen | Etappe 5 |
| PATCH154 | 95c5a35e | Merc/Contracts | merc departing equipment handling | offen | Etappe 4. Die Meldung für Söldner ohne Profil steht noch in `Map_Screen_Interface.cc` |
| PATCH159 | 9c3d50e0 | TacticalAI | TAI AI handling of Flare | offen | Etappe 4. `BREAK_LIGHT` ist behandelt, `GL_FLARE` gibt es noch nicht |
| PATCH160 | 278936cc | TacticalAI/Civ | TAI Civ  throwing rocks | offen | Etappe 5 |
| PATCH161 | 3be358df | Items/Weapons | HAND_CANNON handling | offen | Etappe 4 |
| PATCH163 | 42c9279a | Engine | camo decay rate | offen | Etappe 5. Abnahme ist 2 statt 3 pro Stunde |
| PATCH164 | 49e3df81 | Engine | Must take into account the UNDERGROUND sectors | erledigt | Die Karte zeigt Gegner im Untergrund (7e115da31). Was der Spieler weiß, kommt noch aus den Merkern der Oberfläche |
| PATCH167 | 925bbc3c | TacticalAI | CAMPAIGN - handling SetEnemiesToFindThePlayerMercs | offen | Etappe 2b |
| PATCH168 | 8dd03c89 | Merc/Quotes | part of new gun quote implementation | offen | Etappe 5 |
| PATCH168 | dfa05d08 | Merc/Quotes | merc quotes for new weapons | offen | Etappe 5 |
| PATCH169 | 3048cc13 | Merc/Quotes | QUOTE - implement DelayedMercQuote | offen | Etappe 5 |
| PATCH171 | 319959a9 | TacticalAI | CAMPAIGN prevents NPC / enemies entering certain doors | offen | Etappe 3 |
| PATCH174 | 80c2e413 | TacticalAI | AI can't use under-glauncher's | offen | Etappe 4. `FindAIUsableObjClass` prüft es nicht |
| PATCH177 | b3579f1f | Items/Weapons | VAL_SILENT is silenced without a silencer | offen | Etappe 4 |
| PATCH178 | 2202e65f | Items/Weapons | Ja25 no flame throuwer | offen | Etappe 4 |
| PATCH179 | 876fafb7 | TacticalAI | enemy soldiers have no misc items or knives | offen | Etappe 4 |
| PATCH185 | e58b6472 | Merc/Quotes | QUOTE - sector quotes | offen | Etappe 5 |
| PATCH186 | 72759c86 | Campaign/RPC | RPC John Kulba | offen | Etappe 5 |
| PATCH187 | 3b52b454 | Campaign/RPC | RPC Manuel | offen | Etappe 5 |
| PATCH194 | 59c7c187 | Merc/Quotes | play quote on NPC hired | offen | Etappe 5 |
| PATCH194 | c5401c2b | Merc/Quotes | handling merc new quotes | offen | Etappe 5 |
| PATCH199 | 5dbe3c16 | Merc/IMP/NewVoice | randomly use new and old IMP merc battle sounds | offen | Etappe 4 |
| PATCH202 | 64b84903 | Campaign/Sectors | CAMPAIGN - the fences at the power plant are electrified | offen | Etappe 3 |

### Aus Priorität 0

| Patch | Vorlage | Bereich | Beschreibung | Status | Commit oder Grund |
|---|---|---|---|---|---|
| PATCH041 | 0b53688c | TileEngine/SOLDIER_Z | add SOLDIER_Z flag (AKA soldier Z buffer writing), remove unused SOLDIER_MULTITILE_NZ flag | offen | Etappe 3 (Ventilator). `SOLDIER_Z` gibt es nicht |
| PATCH042 | 4ddba880 | TileEngine/SOLDIER_Z | handle SOLDIER_Z flag (AKA soldier Z buffer writing) | offen | Etappe 3 (Ventilator). `SOLDIER_Z` gibt es nicht |
