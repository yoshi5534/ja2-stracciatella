# Unfinished Business, Etappe 5c (Betty, Raul, Quests 24-26, Quest-Mails) – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Der Kauf von Bettys Sender bringt alles, was im ausgelieferten UB am Ende von Quest 24 hängt (Mails, Enricos „Verstanden“, Geschenke von A.I.M./M.E.R.C., Specks zweite Begrüßung, nachgeholte Mails der Sektoren), Bettys Blutkatzen-Quest (25) und Rauls Muskete (26) laufen mit Bestand, Fakten und Händlersprüchen, und Raul kann sich in die Luft sprengen.

**Architecture:** Zwei neue UB-Module: `UB_QuestMails` (Folgen von Quest 24, Mails der Sektoren, Ereignis 83, Geschenke-Merker) und `UB_Dealers` (Regeln von Betty und Raul im Handelsbildschirm, Quest 25 und 26, Rauls Selbstmord und Tod). JA2-Dateien bekommen nur Aufrufe hinter `UB::IsActive()`. Zustand unter `ub.*`; `STATE_VERSION` 13 mit einem Migrationsschritt für Spielstände, in denen der Laptop schon repariert ist oder Bettys Katzen schon tot sind.

**Tech Stack:** C++20, GoogleTest, Selbsttests

**Spec:** `docs/superpowers/specs/2026-12-13-unfinished-business-design.md` (Etappe 5); Überblick und Nutzerentscheidungen im Plan von 5a, Spielstandregeln in `docs/unfinished-business/progress.md` (5a, Regeln 1-5), Stand nach 5b in `progress.md` (5b) und `naechste-schritte.md` („Offene Punkte aus 5b/5a“).

**Vorlage (ausgelieferte Fassung):** `Strategic/Quests.c` (1338-1385), `Strategic/strategicmap.c` (975-990, 5240-5318), `Laptop/email.c` (3108-3130), `Laptop/email.h` (10-70, 95-135), `Strategic/Ja25 Strategic Ai.c` (2595-2606), `Strategic/Game Event Hook.c` (431), `Tactical/Merc Hiring.c` (173-197), `Laptop/mercs.c` (1530-1560), `Strategic/Queen Command.c` (820-830, 1719-1760), `Tactical/Arms Dealer Init.c` (505-522, 561-610, 1990-2115, 3051-3061), `Tactical/ShopKeeper Interface.c` (273-274, 1120-1127, 3196-3255, 3910-3985, 4040-4070, 4160-4195, 4318-4335, 4790-4822, 6205-6230), `Tactical/ShopKeeper Quotes.h` (25-65), `Tactical/Interface Dialogue.c` (4339, 5499-5520), `Tactical/Overhead.c` (3537-3560), `Utils/_EnglishText.c` (1720, Absender).

## Global Constraints

- Ohne aktive UB-Mod bleibt JA2 unverändert.
- UB nur über `UB::IsActive()`/`UB::IsEnabledIn()`.
- Spielstände ab Version 11 bleiben lesbar (Migration, nie Ablehnung älterer ≥11); neue ub.*-Schlüssel mit Standardwerten.
- Zahlen 1:1 aus UB; offensichtliche Fehler des Originals beheben und in progress.md dokumentieren.
- Keine Originaltexte im Repo (Strings aus den UB-Daten laden), keine persönlichen Pfade in Docs.
- Tabs.
- Commits als yoshi5534 <yoshi5534@users.noreply.github.com> mit Trailer "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>".
- Vor iOS-relevantem Code: -Werror=narrowing.
- Wie 5a/5b: Branch `feature/unfinished-business`, kein Upstream-PR, `ios-port` nicht mergen, Push nach Abschluss.

## Entscheidungen

1. **Feste Nummern** (stehen im Spielstand, ändern sich nicht mehr), in `UB_EMail.h` als `UB::MailText` neben den vorhandenen, aus `email.h` des Originals ausgerechnet: Pilot vermisst `{8, 2}`, Kontakt aufnehmen `{10, 3}`, Manuel `{13, 4}`, Miguel Hallo `{17, 3}`, Miguel entschuldigt sich `{25, 3}`, Miguel und Manuel `{28, 4}`, Miguel krank `{32, 3}`, Verstanden `{35, 3}`, Pilot gefunden `{42, 2}`, A.I.M.-Werbung 1 `{184, 4}`, M.E.R.C.-Werbung 1 `{188, 5}`, A.I.M.-Werbung 2 `{193, 5}`. Der Test vergleicht jeden Betreff mit der Datei; weicht einer ab, gilt die Datei und der Plan war falsch (im Bericht melden). Absender: `MAIL_ENRICO` (Enrico), `AIM_SITE` (A.I.M.-Werbung), `SPECK_FROM_MERC` (M.E.R.C.-Werbung), neu `UB::MAIL_SENDER_MIGUEL = 51` (Miguel; `AIM_SITE + 1` wie im Original). Bits der Sektor-Mails wie im Original: `0x01` Verstanden schon gesendet, `0x02` J11/I12, `0x04` Kraftwerk J13, `0x08` Tunnel J14-1.
2. **Absender „Miguel Cordona“** ist im Original Programmtext und liegt nicht in den UB-Daten. Er kommt als neuer String `NS_UB_MAIL_SENDER_MIGUEL` (alle acht `new-strings-*.json`, der Name ist in allen Sprachen gleich), angezeigt über einen Helfer `SenderName(UINT8)` in `EMail.cc` statt `pSenderNameList[...]` an allen vier Stellen (Liste, Kopf, Sortierung). Ohne UB liefert der Helfer `pSenderNameList` unverändert.
3. **Neue Schlüssel** (alle mit Standardwert „noch nicht passiert“): `ub.laptop.quest_end` (bool, die Folgen von Quest 24 sind gelaufen; hält die Folgen einmalig), `ub.laptop.gifts` (bool, `fHaveAimandMercOffferItems`), `ub.mail.understanding_due` (bool, `fSendEmail_10_NextSector`), `ub.mail.sector_flags` (int32, `ubEmailFromSectorFlag`), `ub.raul.blown_up` (bool, `JA_GF__RAUL_BLOW_HIMSELF_UP`), `ub.raul.barrett_half_price` (bool, `JA_GF__BARRETT_IS_HALF_PRICE`), `ub.raul.said_48`/`said_49`/`said_50` (bool, die Merker `ARMS_DEALER_FLAG__RAUL_SAID_QUOTE_*` des Originals; nicht in `ubSpecificDealerFlags`, damit der gespeicherte Händlerzustand nichts Neues trägt). Specks zweite Begrüßung benutzt den vorhandenen Merker `ub.speck.said_88`.
4. **`STATE_VERSION` 13, Mod 0.13.0.** Nötig, weil zwei einmalige Auslöser außerhalb von `ub.*` wirken (Regel 2): (a) Ein Spielstand der Version 11/12 mit erledigter Quest 24 (Sender in 5b gekauft oder durch `MigrateTo12` als getragen erkannt) hat die Folgen nie bekommen; Standardwerte wären hier falsch. (b) Ein Spielstand, in dem Bettys Katzen in I10 schon tot sind, hat Fakt 420 nie bekommen. `MigrateTo13` läuft nach `MigrateTo12` und entscheidet aus dem geladenen Spiel; Skripte werden wie immer neu geladen (Version älter).
5. **Folgen von Quest 24** in der Reihenfolge des Originals: Geschenke an, „Verstanden“ fällig, Mails Pilot vermisst, Kontakt aufnehmen, A.I.M.-Werbung 1, M.E.R.C.-Werbung 1, A.I.M.-Werbung 2, Manuel (nur wenn Manuel im Team ist), Miguel Hallo (Fakt „Miguel beim Import tot“ ist ohne Import immer falsch, also immer), dann wie seit 5b die wartenden A.I.M.-Antworten und die I.M.P.-Erinnerung, zuletzt die nachgeholten Mails der Sektoren. Alles hängt an `UB::OnLaptopFixed` (Aufruf in `EndQuest` existiert) und läuft nur einmal (`ub.laptop.quest_end`).
6. **Enricos „Verstanden“:** Öffnen der Mail „Kontakt aufnehmen“ plant Ereignis 83 auf jetzt + 120 + `Random(120)` Minuten, solange Bit `0x01` nicht gesetzt ist. Das Ereignis sendet „Verstanden“ nur, wenn `ub.mail.understanding_due`, setzt dann Bit `0x01` und löscht `understanding_due`. Mehrfaches Öffnen plant wie im Original mehrere Ereignisse, gesendet wird einmal. (Die Recherche nennt „außer wenn vorher eine Sektor-Mail kam“; das stimmt nicht, Bit `0x01` setzt nur „Verstanden“ selbst.)
7. **Mails der Sektoren** beim ersten Betreten (in `EnterSector` nach `SetSectorFlag(..., SF_HAS_ENTERED_TACTICAL)`, nicht beim Laden), solange der Laptop kaputt ist zurückgehalten und beim Reparieren für alle schon betretenen Sektoren nachgeholt. J11 oder I12 an der Oberfläche: Miguel entschuldigt sich (Manuel nicht im Team oder tot) bzw. Miguel und Manuel; J13 an der Oberfläche: Miguel krank; J14-1: Pilot gefunden, nur wenn Jerry nicht tot ist (das Bit wird trotzdem gesetzt). **Fehler des Originals behoben:** `(J11) || (I12 && z == 0)` bindet falsch, J11 unter der Erde zählte mit; jetzt `(J11 || I12) && z == 0`.
8. **Geschenke:** Ist `ub.laptop.gifts` gesetzt, bekommt ein angeheuerter A.I.M.-Söldner das Kampfmesser `UB::SAM_GARVER_COMBAT_KNIFE` (neu in `UB_Items.h`, `__ITEM_69`, im Original direkt vor `MERC_UMBRELLA` = `__ITEM_70`; der Test prüft den Namen aus den UB-Daten), ein M.E.R.C.-Söldner (`isMERCMerc()`, also auch Gaston und Stogie) nach dem Schirm Feldflasche, Uhr und Messer, in dieser Reihenfolge. I.M.P. und angeworbene Figuren nichts.
9. **Specks zweite Begrüßung** (88-93) beim ersten Besuch der M.E.R.C.-Seite nach dem Reparieren, an der Stelle des Originals (nach der ersten Begrüßung, vor 83/84), einmal je Spiel über `ub.speck.said_88`.
10. **Quest 25:** Stirbt in I10 an der Oberfläche eine Blutkatze und ist danach `bBloodCats == 0`, setzt `UB::HandleBloodCatDeaths` Fakt 420, ruft `RestockUBDealersInstantly()` und lässt den ersten von bis zu zwei zufälligen qualifizierten Söldnern, der nicht Tex ist, `QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS` sagen. Die Quest muss dafür nicht laufen (wie im Original). Betty beendet die Quest über ihre Einträge 15/20 (Quest-Ende und Aktion 52 = `NPC_ACTION_GRANT_EXPERIENCE_3` von JA2, beides funktioniert schon).
11. **Bettys Quest-Ware hängt an Fakt 420 statt an „Quest 25 erledigt“.** Im Original füllt der Katzentod sofort auf, aber die tägliche Pflege um Mitternacht nimmt die Ware wieder weg, solange der Spieler nicht mit Betty gesprochen hat; die Absicht „Ware kommt, wenn die Katzen tot sind“ ist klar. Als behobener Fehler dokumentieren. Der Sender bleibt an Quest 24 gebunden (schon so).
12. **Fakt 405 (Rauls Bestand verändert)** wird gesetzt, wenn Raul in `CheckOnItemQuantities` neue Ware bekommt, auf jedem Weg (Bestellung kommt an, erste Verfügbarkeit, sofortiges Auffüllen); gelöscht beim Öffnen von Rauls Handelsbildschirm. Das Original setzt ihn nur beim Eintreffen einer Bestellung (D5-Punkt der Recherche); als Korrektur dokumentieren.
13. **Quest 26 und Barrett** wie `ShopKeeper Interface.c`: erster abgeschlossener Kauf bei Raul, solange er die Barrett hat und Quest 26 nicht begonnen ist: Sprüche 46 und 47, Quest 26 beginnt. Bietet der Spieler die Muskete (`HAND_CANNON`) bei laufender Quest an: Preis 1, beim ersten Mal Spruch 48; nimmt er sie dabei in die Hand: einmal 49; danach 50 einmal und Preis 100. Verkauf der Muskete: bei laufender Quest Spruch 51 (Eintrag 52 von Raul entfällt, es gibt ihn nicht, siehe Task 5), Barrett zum halben Preis; Quest 26 endet in jedem Fall; Muskete und Kanonenkugeln (`CLIP_CANNON_BALL`) gehen nicht in Rauls Bestand.
14. **Händlersprüche** (`SK_QUOTES_*` des Originals ab 28 als `UB::SK_QUOTE_*` in `UB_Dealers.h`; `NUM_COMMON_SK_QUOTES` und das Feld `gfCommonQuoteUsedThisSession` wachsen auf 55, ohne UB wird nichts über 27 benutzt): Betty spricht 34 beim Kauf von `PORNOS`, hat vier Zufallssprüche (12, 13, 38, 39 zu je 25 %), lehnt angebotene Waffen und Munition mit 40 ab. Fakten nach dem Kauf: 403 wenn bei Betty ≥ 10 Dollar bezahlt, 407 wenn bei Raul ≥ 100, 404 beim Kauf eines Tex-Videos. Tex-Videos kosten bei Betty den Preis des Gegenstands. Texs Vorstellung (35-37) gehört zu 5d.
15. **Rauls Selbstmord (Aktion 306):** Raul im geladenen Sektor bekommt 5 Lebenspunkte, eine Handgranate explodiert auf seinem Feld, `ub.raul.blown_up` wird gesetzt. **Fehler des Originals behoben:** Es übergibt die Profilnummer 74 als Soldatennummer des Werfers; jetzt ist Raul selbst der Verursacher. Ist Raul nicht im Sektor, passiert nichts. Solange `ub.raul.blown_up` gilt, kommt beim Verlassen von Raul kein Spruch über ihn (5a-Kommentar in `UB_Dialogue.cc`).
16. **Rauls Tod:** gesprengt → nichts fällt (Geld und Ware weg), zwei qualifizierte Söldner sagen `QUOTE_GREETING` und `QUOTE_SMALL_TALK` (der zweite ist der erste, wenn nur einer da ist). Anders getötet → Ware und Geld fallen wie bei JA2, jeder Gegenstand mit Falle `4 + Random(6)`, Geld mit 10. Betty stirbt ohne Fallen.

## Review Focus

1. **Folgen von Quest 24 genau einmal:** ein Spielstand der Version 12 mit repariertem Laptop bekommt sie beim Laden, danach nie wieder (nicht beim nächsten Laden, nicht bei einem zweiten Kauf); ein Spielstand mit kaputtem Laptop bekommt beim Laden nichts und beim Kauf alles.
2. **Keine doppelten Mails:** jede Sektor-Mail einmal, auch wenn der Sektor vor und nach dem Reparieren betreten wird; „Verstanden“ einmal, auch wenn „Kontakt aufnehmen“ dreimal geöffnet wird.
3. **Raul:** Aktion 306, wenn Raul nicht im Sektor ist, tut nichts; überlebt er die Granate, stirbt er später ohne Beute und ohne Fallen; Speichern und Laden nach der Sprengung ändert daran nichts.
4. **Quest 25 teilt die Nummer mit `QUEST_KILL_DEIDRANNA`:** ihr Ende mit UB löst nichts von JA2 aus (Verlauf mit UB-Questnamen, kein Spielende, keine Lua-Wirkung).
5. **JA2 ohne UB:** Betty und Raul belegen die Plätze von Devin und Perko; Blutkatzen, Devins und Perkos Handel, Preise, Sprüche, Mails, Absender und Anheuern bleiben unverändert.

---

### Task 1: Folgen von Quest 24 – Quest-Mails, Miguel, Enricos „Verstanden“

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_QuestMails.{h,cc}` (CMakeLists ergänzen)
- Modify: `UB_EMail.h` (Entscheidung 1), `UB_Laptop.{h,cc}` (`OnLaptopFixed` ruft die Folgen, Kommentar ohne „in stage 5c“), `src/game/Laptop/EMail.cc` (`SenderName`, UB-Zweig von `HandleAnySpecialEmailMessageEvents`), `src/game/Strategic/Game_Event_Hook.cc` (Ereignis 83), `src/externalized/content/NewStrings.h`, `assets/externalized/strings/new-strings-*.json`
- Test: `src/game/SelfTest_LaptopQuest.cc`

**Interfaces:**
- Produces (`UB_QuestMails.h`, nur mit UB aufrufen):
  - `void UB::SendQuestMailsOfFixedLaptop()` – Entscheidung 5 ohne A.I.M.-Antworten/I.M.P./Sektoren; prüft und setzt `ub.laptop.quest_end`, setzt `ub.laptop.gifts` und `ub.mail.understanding_due`; gibt nichts zurück.
  - `bool UB::HaveAimAndMercGifts()` – liest `ub.laptop.gifts`.
  - `void UB::OnMailOpened(INT32 offset)` – plant Ereignis 83 (Entscheidung 6).
  - `void UB::SendEnricosUnderstandingMail()` – Inhalt von Ereignis 83.
  - `ST::string const& UB::MailSenderName(UINT8 sender)` – Miguel aus `NS_UB_MAIL_SENDER_MIGUEL`, sonst `pSenderNameList[sender]`.
- `UB::OnLaptopFixed()` ruft: `SendQuestMailsOfFixedLaptop()`, dann die vorhandenen A.I.M.-Antworten und I.M.P.-Erinnerung, dann `UB::SendSectorMails(nullptr, true)` (Task 2; bis dahin fehlt der Aufruf).

- [x] **Step 1: Failing Selbsttest** (`laptopquest` erweitert): Nach dem Kauf des Senders über den Handelsbildschirm stehen im Posteingang nacheinander Pilot vermisst, Kontakt aufnehmen, A.I.M.-Werbung 1, M.E.R.C.-Werbung 1, A.I.M.-Werbung 2, Miguel Hallo (ohne Manuel im Team keine Manuel-Mail; zweiter Durchlauf mit Manuel im Team per `RecruitRPC` bzw. dem Weg des Tests: Manuel-Mail vor Miguel), jeweils Betreff gleich dem Eintrag aus `email25.edt` (vom Test selbst gelesen), Absender Enrico/A.I.M./Speck/Miguel, Miguels Absendername gleich `NS_UB_MAIL_SENDER_MIGUEL`. Danach wie bisher die wartenden Mails. `ub.laptop.gifts` gesetzt. Kontakt-Mail dreimal öffnen, 4 Stunden vorspulen: genau eine „Verstanden“-Mail, Bit `0x01` gesetzt; noch einmal öffnen und vorspulen: keine weitere. Ein zweiter `EndQuest(QUEST_FIX_LAPTOP)` bringt keine Mail. Mit `-` (JA2): keine dieser Mails, Absender unverändert.
- [x] **Step 2: Lauf bestätigt das Fehlschlagen** an der ersten fehlenden Mail.
- [x] **Step 3: Umsetzen** (Entscheidungen 1, 2, 5, 6). Fehlende Absender-/Event-Fälle ohne UB nicht anfassen.
- [x] **Step 4: Selbsttest `laptopquest` mit und ohne UB grün**, `emails` und `crashscene` weiter grün.
- [x] **Step 5: Commit** `Send the mails of the fixed laptop in Unfinished Business`.

### Task 2: Mails der Sektoren

**Files:**
- Modify: `UB_QuestMails.{h,cc}`, `src/game/Strategic/StrategicMap.cc` (`EnterSector`, nach `SetSectorFlag`), `UB_Laptop.cc` (Aufruf aus Task 1)
- Test: `src/game/UnfinishedBusiness/UB_QuestMails_unittest.cc` (neu), `SelfTest_LaptopQuest.cc`

**Interfaces:**
- Consumes: `UB::MailText`-Konstanten aus Task 1, `ub.mail.sector_flags`.
- Produces:
  - `UINT8 UB::SectorMailsDue(SGPSector const* entered, bool laptop_just_fixed, std::function<bool(SGPSector const&)> const& visited, UINT8 sent)` – reine Funktion: Bits aus Entscheidung 1/7, die jetzt fällig sind (ohne `sent`), ohne Prüfung von Laptop, Miguel, Jerry, Manuel.
  - `void UB::SendSectorMails(SGPSector const* entered, bool laptop_just_fixed)` – kehrt zurück, solange `IsLaptopBroken()` und nicht `laptop_just_fixed`; sendet je Bit die Mail (Entscheidung 7) und setzt die Bits.

- [x] **Step 1: Failing Unit-Tests** `UBQuestMails.*`: `SectorMailsDue(&J11, false, …, 0) == 0x02`; `&I12` → `0x02`; `&J11-1` (z = 1) → `0` (behobener Fehler); `&I12-1` → `0`; `&J13` → `0x04`; `&J14-1` → `0x08`; `&J14` → `0`; schon gesendet (`sent = 0x02`, `&J11`) → `0`; `nullptr, true` mit besuchten I12 und J14-1 → `0x0A`; `nullptr, false` → `0`.
- [x] **Step 2: Selbsttest-Teil** in `laptopquest`: J11 bei kaputtem Laptop betreten → keine Mail; Sender kaufen → „Miguel entschuldigt sich“ nach den Quest-Mails; danach I12 betreten → keine zweite; J13 betreten → Miguel krank; J14-1 mit totem Jerry → keine Mail, Bit `0x08` gesetzt. Laden eines Spielstands in J13 schickt nichts.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidung 7).
- [x] **Step 5: Unit-Tests und `laptopquest` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Send the mails of the sectors once the laptop works`.

### Task 3: Geschenke von A.I.M. und M.E.R.C., Specks zweite Begrüßung

**Files:**
- Modify: `UB_Items.h` (`SAM_GARVER_COMBAT_KNIFE`), `src/game/Tactical/Merc_Hiring.cc` (nach dem Schirm), `src/game/Laptop/Mercs.cc` (Specks Eröffnung)
- Test: `SelfTest_LaptopQuest.cc` (Anheuern nach dem Reparieren), `SelfTest_Hiring.cc` (vor dem Reparieren kein Geschenk, falls dort schon angeheuert wird)

**Interfaces:**
- Consumes: `UB::HaveAimAndMercGifts()` (Task 1), Merker-Helfer für `ub.speck.said_*` in `Mercs.cc`.

- [x] **Step 1: Failing Selbsttest:** Vor dem Reparieren hat ein angeheuerter A.I.M.-Söldner kein Messer. Nach dem Reparieren: A.I.M.-Söldner hat genau ein `SAM_GARVER_COMBAT_KNIFE` (Name des Gegenstands aus den UB-Daten nicht leer), M.E.R.C.-Söldner Schirm, Feldflasche, Uhr, Messer; I.M.P.-Charakter nichts davon. Erster Besuch der M.E.R.C.-Seite danach: Speck 88-93 in dieser Reihenfolge, beim nächsten Besuch nicht wieder, auch nach Speichern/Laden nicht. Mit `-` (JA2): keine Geschenke, Speck wie bisher.
- [x] **Step 2: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 3: Umsetzen** (Entscheidungen 8, 9).
- [x] **Step 4: `laptopquest`, `hiring` mit und ohne UB grün.**
- [x] **Step 5: Commit** `Give the gifts of A.I.M. and M.E.R.C. after the laptop quest`.

### Task 4: Betty – Blutkatzen (Quest 25), Bestand, Sprüche, Fakten

**Files:**
- Create: `src/game/UnfinishedBusiness/UB_Dealers.{h,cc}`
- Modify: `src/game/Strategic/Queen_Command.cc` (nach `pSector->bBloodCats--`), `src/game/Tactical/Arms_Dealer_Init.cc` (Bettys Quest-Ware an Fakt 420), `src/game/Tactical/ShopKeeper_Interface.cc` (Preis der Tex-Videos, Spruch 34, Zufallssprüche, Ablehnung 40, Fakten 403/404), `src/game/Tactical/ShopKeeper_Quotes.h` (`NUM_COMMON_SK_QUOTES` 55)
- Test: neuer Selbsttest `bloodcats-betty` (`SelfTest_BloodcatsBetty.{h,cc}`), `SelfTest_Dealers.cc`

**Interfaces:**
- Produces (`UB_Dealers.h`):
  - `UB::SK_QUOTE_WHEN_PLAYER_BUYS_PORNO = 34`, `UB::SK_QUOTE_RANDOM_3 = 38`, `UB::SK_QUOTE_RANDOM_4 = 39`, `UB::SK_QUOTE_NPC_SPECIFIC_40 = 40` … `_51 = 51` (`constexpr UINT16`).
  - `void UB::HandleBloodCatDeaths(SECTORINFO const&)` – Entscheidung 10.
  - `UINT32 UB::DealerItemPrice(INT8 dealer, UINT16 item, UINT32 price)` – UB-Preisregeln (Tex-Videos hier, Muskete und Barrett in Task 5).
  - `void UB::OnPurchaseFromDealer(INT8 dealer, UINT32 paid)` – Fakten 403/407, Quest-26-Start (Task 5).
  - `void UB::OnItemBoughtFromDealer(INT8 dealer, UINT16 item)` – 34, 404 (Task 5 ergänzt Raul).
  - `INT16 UB::BettysRandomQuote()` – Entscheidung 14.

- [x] **Step 1: Failing Selbsttest `bloodcats-betty`:** Mit UB I10 laden, Quest 25 per Bettys Eintrag 14 begonnen; alle Blutkatzen im Sektor töten (über den Weg des Spiels, der `ProcessQueenCmdImplicationsOfDeath` erreicht): nach der vorletzten nichts, nach der letzten Fakt 420, Betty hat Erste-Hilfe-Kästen und Medikits, ein qualifizierter Söldner (nicht Tex) hat `QUOTE_RENEW_REFUSAL_DUE_TO_LACK_OF_FUNDS` in der Warteschlange. Einen Tag vorspulen: die Ware bleibt (Entscheidung 11). Bettys Eintrag 15 auslösen: Quest 25 erledigt, Erfahrung eines Söldners gestiegen, Verlauf ohne JA2-Spielende. Blutkatze in einem anderen Sektor töten → kein Fakt 420. Mit `-` (JA2): kein Fakt 420, Devins Bestand unverändert.
- [x] **Step 2: `dealers` erweitert:** Betty: Tex-Video kostet `Item[...].usPrice`; Kauf über 10 Dollar setzt 403, unter 10 nicht; Kauf eines Videos setzt 404; Kauf von `PORNOS` stellt Spruch 34 in die Warteschlange; Angebot einer Waffe → 40, eines anderen abgelehnten Gegenstands → JA2-Spruch; 400 Zufallssprüche ergeben nur 12, 13, 38, 39, jeder ≥ 15 %. Mit `-` (JA2): Devin ohne diese Regeln.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 10, 11, 14).
- [x] **Step 5: `bloodcats-betty`, `dealers`, `dialogue` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Let Betty's bloodcats die and her shop talk as in Unfinished Business`.

### Task 5: Raul – Muskete (Quest 26), Barrett, Selbstmord, Tod

**Files:**
- Modify: `UB_Dealers.{h,cc}`, `ShopKeeper_Interface.cc` (Stellen aus der Vorlage; Fakt 405 beim Öffnen löschen), `Arms_Dealer_Init.cc` (Fakt 405 beim Auffüllen, `AddDeadArmsDealerItemsToWorld`), `src/game/UnfinishedBusiness/UB_Dialogue.cc` (Aktion 306, Spruch beim Verlassen), `src/game/Tactical/Overhead.cc` (nach `ProcessQueenCmdImplicationsOfDeath`)
- Test: neuer Selbsttest `raul-suicide` (`SelfTest_RaulSuicide.{h,cc}`), `SelfTest_Dealers.cc`

**Interfaces:**
- Consumes: Task-4-Funktionen von `UB_Dealers.h`; `UB::ThreeRandomQualifiedMercs(false)` aus `UB_Mercs.h`.
- Produces:
  - `void UB::BlowUpRaul()` – Entscheidung 15.
  - `bool UB::WasRaulBlownUp()`.
  - `void UB::OnCharacterDied(SOLDIERTYPE const&)` – Rauls Sprüche (Entscheidung 16).
  - `enum class UB::DealerDrop { Normal, Nothing, BoobyTrapped }; UB::DealerDrop UB::HowDealerDropsItems(UINT8 profile)`; `void UB::BoobyTrapDealerItem(OBJECTTYPE&)` (Falle 4-9, Geld 10).
  - `bool UB::KeepItemFromDealer(INT8 dealer, UINT16 item)` – Muskete und Kanonenkugeln bei Raul.

- [x] **Step 1: `dealers` erweitert (failing):** Erster Kauf bei Raul: 46, 47, Quest 26 läuft; zweiter Kauf: nichts davon. Muskete anbieten: Preis 1 und 48 einmal; in die Hand nehmen: 49 einmal; danach Preis 100 und 50 einmal. Verkauf: 51, Quest 26 erledigt (Rauls Eintrag 52 gibt es nicht: `074.NPC` hat 50 Einträge, das Original las über das Feld hinaus; der Aufruf entfällt, siehe progress.md 5c), Barrett kostet die Hälfte (auch nach Speichern/Laden), keine Muskete und keine Kanonenkugeln in Rauls Bestand. Kauf über 100 Dollar setzt 407. Raul bekommt Ware → 405; Handelsbildschirm öffnen → 405 aus. Mit `-` (JA2): Perko ohne diese Regeln.
- [x] **Step 2: Failing Selbsttest `raul-suicide`:** Rauls Sektor laden, Fakt 406 setzen, Eintrag 21 auslösen: Raul tot, `WasRaulBlownUp()`, an seinem Platz keine Gegenstände und kein Geld, ein oder zwei qualifizierte Söldner mit `QUOTE_GREETING` und `QUOTE_SMALL_TALK` in der Warteschlange; Verlassen des Gesprächs bringt keinen Spruch über Raul. Speichern und Laden: Merker bleibt. Neu laden vor der Sprengung, Raul anders töten: seine Ware und sein Geld liegen da, jeder Gegenstand mit Falle 4-9, Geld mit 10, keine Sprüche. Aktion 306 außerhalb seines Sektors: nichts passiert, Merker nicht gesetzt. Mit `-` (JA2): Perkos Tod wie bisher, keine Fallen.
- [x] **Step 3: Lauf bestätigt das Fehlschlagen.**
- [x] **Step 4: Umsetzen** (Entscheidungen 12, 13, 15, 16).
- [x] **Step 5: `raul-suicide`, `dealers`, `dialogue` mit und ohne UB grün.**
- [x] **Step 6: Commit** `Let Raul sell the Barrett for his musket and blow himself up`.

### Task 6: Spielstände, Dokumentation, Abnahme

**Files:**
- Modify: `src/game/UnfinishedBusiness/UnfinishedBusiness.cc` (`MigrateTo13`), `UB_GameStart.h` (`STATE_VERSION` 13 mit Satz im Kommentar), `UnfinishedBusiness_unittest.cc` (13), `assets/mods/unfinished-business/manifest.json` (`0.13.0`), Selbsttest `migration` (`SelfTest.cc`); `docs/unfinished-business/progress.md`, `README.md`, `naechste-schritte.md`

**Interfaces:**
- Consumes: `UB::SendQuestMailsOfFixedLaptop()`, `UB::SendSectorMails()` (Tasks 1, 2), `RestockUBDealersInstantly()`.
- `static void MigrateTo13()`: (a) `gubQuest[QUEST_FIX_LAPTOP] == QUESTDONE` und `ub.laptop.quest_end` fehlt → `SendQuestMailsOfFixedLaptop()` und `SendSectorMails(nullptr, true)` (keine A.I.M.-Antworten und keine I.M.P.-Erinnerung, die kamen in 5b schon); (b) I10 an der Oberfläche betreten, `bBloodCats == 0`, Fakt 420 nicht gesetzt → Fakt 420 und `RestockUBDealersInstantly()` (kein Spruch). Vorher prüfen, dass I10 in den UB-Daten Blutkatzen hat; sonst (b) streichen und melden.

- [x] **Step 1: Failing Tests:** Unit-Test `STATE_VERSION == 13`, 11 bis 13 lesbar. `migration`: Spielstand Version 12 mit erledigter Quest 24 und besuchtem I12 lädt mit den Quest-Mails, „Miguel entschuldigt sich“ und `ub.laptop.gifts`; erneut speichern und laden bringt keine weitere Mail (Review Focus 1). Version 12 mit kaputtem Laptop: keine Mail beim Laden. Version 11 mit getragenem Sender: nach 12 und 13 Quest 24 erledigt und die Mails da. Version 12 mit toten Katzen in I10: Fakt 420, Bettys Ware da.
- [x] **Step 2: Umsetzen** (Entscheidung 4).
- [x] **Step 3: Dokumentation:** `progress.md` neuer Abschnitt „Etappe 5c“ über 5b (Ablauf, Entscheidungen, behobene Fehler: Vorrang J11/I12, Werfer der Granate, Bettys Ware an 420, Fakt 405 auf allen Wegen; „Verstanden“-Bedingung der Recherche berichtigt; neue Schlüssel und Schritt 12→13; PATCH097 erledigt; Grenzen); `README.md` Selbsttests `bloodcats-betty`, `raul-suicide` in Befehlsliste und Tabelle, `laptopquest`, `dealers`, `migration` ergänzt, Sichtprüfung (Absender Miguel, Specks zweite Begrüßung, Raul-Explosion); `naechste-schritte.md` 5c fertig, weiter mit 5d, offene Punkte aus 5c (Texs Vorstellung 35-37 bei Betty → 5d).
- [x] **Step 4: Gesamtabnahme:** voller Build ohne neue Warnungen und mit `-Werror=narrowing`, `cargo test --workspace`, alle Unit-Tests, alle Selbsttests mit und ohne UB (README-Liste), ein JA2-Spielstand lädt.
- [x] **Step 5: Commit** `Document Betty, Raul and the laptop quest of Unfinished Business`.
