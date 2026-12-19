# Operácia Kopanice

<p align="center">
  <img src="attached_assets/operacia-kopanice_logo_1785595255850.png" alt="Operácia Kopanice" width="720">
</p>

<p align="center">
  <strong>Real-time stealth taktika v Unreal Engine aj vo webovej adaptácii.</strong><br>
  Zimná kopaničiarska osada, dvojica postáv a taktická pauza.
</p>

<p align="center">
  <a href="#-rýchly-štart">Rýchly štart</a> ·
  <a href="#-ako-sa-hra">Ako sa hrať</a> ·
  <a href="#-herná-logika">Herná logika</a> ·
  <a href="#-architektúra">Architektúra</a> ·
  <a href="#-testovanie">Testovanie</a>
</p>

<p align="center">
  <a href="https://github.com/bucala/Operacia-Kopanice/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/bucala/Operacia-Kopanice/actions/workflows/ci.yml/badge.svg"></a>
  <img alt="TypeScript" src="https://img.shields.io/badge/TypeScript-5.x-3178C6?logo=typescript&logoColor=white">
  <img alt="Vite" src="https://img.shields.io/badge/Vite-7-646CFF?logo=vite&logoColor=white">
  <img alt="Vitest" src="https://img.shields.io/badge/tests-Vitest-6E9F18?logo=vitest&logoColor=white">
  <img alt="pnpm" src="https://img.shields.io/badge/pnpm-workspace-F69220?logo=pnpm&logoColor=white">
  <img alt="License" src="https://img.shields.io/badge/license-MIT-89744A">
</p>

![Gameplay board](attached_assets/Main_gameplay_1785576138157.png)

Referenčný vizuálny cieľ, nie záber aktuálneho buildu. Aktuálny Unreal prototyp
je zobrazený v nasledujúcej časti.

## Unreal Real-Time Prototype

Pravým kliknutím na hliadku si zobrazíš jej zorné pole. V plnej časti vidí
aj plaziacu sa postavu. Cez šrafovanú časť môžeš prejsť plazením (V).
Sleduj aj ostatné hliadky, najmä tam, kde sa ich polia prekrývajú.

Pri Zimnom viadukte vidno ušliapaný stred cesty, zasnežené okraje dlažby a tenký
ľad pozdĺž brehov. Jemné vlnky rieky pri oddialení kamery postupne ustupujú.
Pri zrútení mosta vyletí od mostovky sneh a nad sutinami sa rozptýli sivý prach.

Vizuál hlavnej Unreal verzie má upravené PBR materiály uniformy a dreva, stabilné
denné osvetlenie tieňov a jemnejšie prepojenie budov so snehom. Kompaktnejší HUD
ukazuje postoj, zdravie a pripravenosť; dok schopností aj menu majú jednotnejšie
stavy. [Vizuálne pravidlá a limity](unreal/OperaciaKopanice/Docs/VISUAL_READABILITY.md).

Odlákanie má po novom let kameňa a zvuk až pri dopade (F). Partizán vie zapískať
(Y), čím pritiahne blízku hliadku k svojej polohe. Múry tlmia hluk, pevná stráž
neopúšťa stanovište a náhľad ukazuje oblúk hodu. Obe schopnosti fungujú v tímovom
pláne; uložiť sa dá aj letiaci kameň. [Pravidlá a limity](unreal/OperaciaKopanice/Docs/DISTRACTION_TACTICS.md).

Natívna verzia má aj nesmrteľný stealth postup podľa dodaných manuálov:
K omráči hliadku zozadu, G ju zviaže a B umožní preniesť zviazaného alebo mŕtveho
nepriateľa do úkrytu. Nezviazaný vojak sa po 45 sekundách herného času zotaví;
mobilná hliadka môže objaveného spolubojovníka oslobodiť až po príchode.
T zostáva smrteľný útok. Stav a čas zotavenia sa ukladajú v natívnej hre.
[Pravidlá a limity](unreal/OperaciaKopanice/Docs/NONLETHAL_STEALTH.md).

Unreal režim je **stealth real-time tactics (RTT)** v štýle Commandos, nie adventúra
point-and-click. Hlavná verzia používa schému podľa Commandos 2: pravý klik vyberá
jednotky, ľavý vydáva rozkazy a dvojitý ľavý klik na terén vyžiada beh. Ctrl + pravý
klik pridáva alebo odoberá jednotku, pravé ťahanie vyberá skupinu. Ctrl+A vyberie tím,
Tab prepne aktívnu postavu a Space/P umožní
plánovať rozkazy počas taktickej pauzy. Schopnosti používa iba aktívna postava.

Nový predvolený Unreal režim používa NavMesh, súvislé hliadky, zorné kužele,
AI Sight/Hearing, prikrčenie a plazenie, odlákanie, tichý útok, prenášanie tiel
a front príkazov pri taktickej pauze. Zachováva dodané 3D assety zimnej osady.
Tri natívne misie zahŕňajú sabotáž viaduktu, získanie dokumentov v lesnom tábore
a vyradenie veliteľského stanovišťa. Dve nové oblasti majú 86,4 × 86,4 metra,
vlastné hliadky a rozmiestnenie budov, vozidiel, vegetácie a krytov.
Prvá misia teraz používa dodaný detailný most Rustbound s piliermi, zábradlím
a samostatnými troskami po sabotáži. Osvetlenie oblohy a odraz od snehu zlepšujú
čitateľnosť postáv a dreva v tieni; expozícia zostáva stabilná pri zoome aj pauze.
Postup importu a limity: [Most a zimné svetlo](unreal/OperaciaKopanice/Docs/BRIDGE_PIPELINE.md).

Kmene a skaly v nových misiách blokujú pohyb aj výhľad; kríky poskytujú
výškovo ohraničené krytie prikrčeným a plaziacim sa postavám. Aktívne krytie
signalizuje označenie KRYT pri portréte, nie úplná neviditeľnosť.
Číslované značky spojencov zostávajú čitateľné aj cez scenériu a umožňujú
výber myšou alebo dotykom. V nastaveniach rozhrania sa dajú vypnúť.
Prehľad rozkazov zobrazuje poradie akcií aktívnej postavy. Počas taktickej pauzy
možno cez Backspace alebo ikonu späť odobrať posledný čakajúci rozkaz.
Krátke potvrdenie v mieste cieľa rozlišuje prijatie (zelená), odmietnutie
(červená) a čiastočné prijatie tímom (jantárová, napríklad 1/2).
Náhľad trasy rešpektuje dostupnosť cieľa, formáciu a koniec plánovanej trasy.

Spustenie: `unreal/OperaciaKopanice/Start-Demo.ps1 -Build` v PowerShelli.
Vyžaduje UE 5.8, Windows C++ build tools a `git lfs pull`.

Na Windows sa Lumen spúšťa na grafickom rade GPU. Toto nastavenie má obmedziť
pády DX12 pri prvej snímke a môže znížiť snímkovú frekvenciu. Na porovnanie
s pôvodným správaním dočasne vynechaj riadok `r.Lumen.AsyncCompute=0` v
`Config/Windows/WindowsEngine.ini` a reštartuj editor. Po obnovení nastavenia
spusti z adresára projektu `./Tools/Test-DX12Startup.ps1 -Rounds 2`.
Každá misia sa dvakrát spustí v novom procese. Záznamy sú v `Saved/Logs/Startup-*.log`.


Ide o editorom hostované demo, nie hotový EXE/APK ani Unreal web build.
Postavy aj hliadky používajú odvodené modely s kostrou a procedurálnou animáciou
chôdze podľa rýchlosti. Výška je zjednotená na 180 cm. Partizán má poľný batoh,
ktorý sleduje pohyb hrudníka a počas prenášania tela sa skryje. Hod kameňa, tichý útok a prenášanie tela používajú
procedurálne gestá. Zdvihnutie trvá pol sekundy a nemení načasovanie rozkazov.
Prvá misia má časované hliadky: pri moste vojak čaká 12 sekúnd otočený na sever
a následne most krátko kontroluje. Test celej misie prechádza so zapnutou AI.
Detonátor sa odomkne až po úplnom prechode oboch členov tímu na východný breh;
cieľ misie priebežne zobrazuje počet členov v bezpečí.
Hlavné menu obsahuje výber misie, briefing, výsledky a prechod do ďalšej operácie.
Nastavenia obrazu, kamery a rozhrania aj dokončené misie sa ukladajú lokálne.
Reštart a ukončenie vyžadujú potvrdenie; návrat z menu zachová taktickú pauzu.
Krížik v paneli úlohy zameria kameru na aktuálny cieľ.

[Ovládanie a overenie dema](unreal/OperaciaKopanice/PLAY_DEMO.md) ·
[Architektúra real-time migrácie](unreal/OperaciaKopanice/Docs/REALTIME_STEALTH.md) ·
[Natívne misie a menu](unreal/OperaciaKopanice/Docs/CAMPAIGN.md).

[Interné pravidlá hlavnej hry](unreal/OperaciaKopanice/Docs/GAME_WORLD.md) oddeľujú
grafiku, kolízie, vnímanie a postup misie. Definície misií teraz riadia aj stanovištia
a trasy hliadok. Väčšie misie majú dve mobilné hliadky a jedného pevného strážcu;
plazenie je vizuálne bezpečné vo vzdialenej zóne, nie v blízkej ani pred hlukom.
Táto úprava sa týka iba hlavnej Unreal verzie; webové ovládanie zostáva nezmenené.

V hlavnej verzii sa krok oboch členov tímu aj hliadok prispôsobuje rýchlosti. Na snehu ostávajú dočasné odtlačky topánok, ktoré po 15 sekundách začnú miznúť.

Pri obnove dlažby spusti v UE Python skript `Content/Python/rebuild_paving.py`,
potom v adresári projektu `blender -b --factory-startup --python Tools/build_paving.py -- Saved/TerrainReview`.
Rovnaký UE skript s prepínačom `-OKImportPaving` načíta výsledné modely.
Materiály snehu, rieky a kameňa obnoví `Content/Python/refine_surface_transitions.py`.
Ak chýba materiál lesa, spusti `Content/Python/prepare_campaign_material.py`, ktorý
ho vytvorí a spustí aj obnovu povrchov. Lesné misie používajú rovnakú štruktúru
snehu bez koryta rieky. Pri viadukte sa brehy menia iba vizuálne, priechodnosť
mosta a šírku nepriechodného pásu naďalej určujú kolízie.

Druhý variant drevenice obnovíš zo zdrojového modelu Winterwood. V adresári projektu spusti
`blender -b --factory-startup --disable-autoexec "Meshy_AI_Winterwood_Cabin_0915154730_texture.blend" --python Tools/build_winterwood.py -- Saved/TerrainReview`.
Uveď úplnú cestu k súboru Blenderu. Potom v UE spusti `Content/Python/import_winterwood.py`.
Import ponechá pôvodné textúry a materiál. Na hranie stačí uložený model v projekte.

Debny sú súčasťou projektu. Ak chceš obnoviť model, spusti v priečinku projektu
`blender -b --factory-startup --python Tools/build_supply_crate.py -- Saved/TerrainReview`.
V UE potom spusti `Content/Python/import_supply_crate.py` a po novom načítaní projektu
`Content/Python/validate_winter_environment.py`. Kontrola overí materiály aj výšku
dvoch debien, ktoré pri moste tvoria kryt.

Na porovnanie animácií spusti v Unreal Editore projekt cez príkazový riadok s parametrami
`/Engine/Maps/Entry -game -OKRTSmoke -OKGaitReview -RenderOffscreen -Unattended`.
Skúška vytvorí v `Saved/Screenshots/WindowsEditor` 210 snímok `Stride0000.png` až
`Stride0209.png` pri simulovaných 30 snímkach za sekundu. Ďalšie spustenie ich prepíše.
V logu sú pri značke `OK_GAIT` číslo snímky, postava (0 partizán, 1 dôstojník, 2 hliadka),
strana (0 ľavá, 1 pravá), fáza kroku a súradnice členka v centimetroch.
Skúška používa predpísanú trasu s pozastavenou AI. Pohyb podľa príkazov overuje
`Start-Demo.ps1 -RealtimeSmokeTest`.

Modernizácia hlavnej verzie pridáva tímový **Command Mode**: Z otvorí samostatný
návrh jednej akcie pre každú postavu, Enter spustí presun a akcie sa uvoľnia až po
pripravení všetkých zapojených členov. Neplatný plán nenahradí existujúce rozkazy.
Space/P zostáva voliteľnou pauzou, nie koncom ťahu. Dôstojník má dve lekárničky;
H a ľavý klik na zraneného spojenca obnoví 60 zdravia bez oživovania.
F5 ukladá rozpracovanú misiu, F9 ju obnoví vrátane mosta, hliadok, tiel a plánov.
Desktopová minimapa zameriava kameru; nepriateľov ukazuje iba pri výhľade tímu.
Osada využíva ďalšie inštancie dodaných kríkov, skál a debien a jemnejší snehový
materiál. Ide o prototyp, nie grafickú ani funkčnú zhodu s Commandos Origins;
kooperácia, šesť špecialistov a viacstupňové synchronizované plány nie sú hotové.

![Aktuálny Unreal real-time prototyp: Tiché veliteľstvo](unreal/OperaciaKopanice/Docs/Evidence/2026-10-07/Command-Post-1920x1080.png)

## Web Real-Time Prototype

Predvolený webový vstup už nespúšťa GO engine. Tri operácie používajú súvislý
pohyb dvojčlenného tímu, časované hliadky, zorné kužele s prekážkami, podozrenie,
hluk, prikrčenie/plazenie, odlákanie, tichý útok a prenášanie/ukrývanie tiel.
Po nasadení tímu hra beží automaticky; Space iba prepína voliteľnú taktickú pauzu.
Neexistuje koniec ťahu ani automatická reakcia hliadok po kliknutí hráča.

Web teraz obsahuje číslované označenia tímu nad stromami a budovami, výber aj po
zoome/rotácii a stránkovaný prehľad vykonávaných či čakajúcich rozkazov. Klik na
rozkaz iba zameria kameru; rušenie čakajúceho rozkazu zostáva dostupné počas
taktickej pauzy. Označenia možno vypnúť v nastaveniach.

Web je **Canvas adaptácia**, nie Unreal build v prehliadači. Používa existujúce
obrazové assety; grafická ani fyzikálna parita s natívnym UE demom sa netvrdí.
Navigácia používa PathFinding.js nad kolíznym poľom, ale postavy sa pohybujú
v súvislých svetových súradniciach, nie po herných políčkach.
Webové mapy majú vlastné rozmery 25 × 20 m, 48 × 45 m a 48 × 48 m.

Spustenie z koreňa repozitára: `pnpm --filter @workspace/operacia-kopanice dev`.
Predvolený port je 3000; možno ho zmeniť premennou `PORT`.
Verejná verzia: [Cloudflare Workers](https://operacia-kopanice.marcel-bucala.workers.dev/).
Nasadenie webu je samostatný krok, samotný Git push Worker neaktualizuje.
[Ovládanie, architektúra a testy webu](artifacts/operacia-kopanice/README.md).

Nasledujúce historické časti opisujú pôvodný GO prototyp. Jeho pravidlá a regresné
testy zostávajú archivované v `src/go`, no hlavný webový vstup ich nepoužíva.
Staré Unreal grid demo je dostupné iba cez explicitné `-LegacyGridDemo`.

<details>
<summary>Archív: pôvodná dokumentácia GO prototypu</summary>

> **Stav projektu:** hrateľný webový prototyp s ôsmimi ručne navrhnutými GO misiami, deterministickou stealth logikou, izometrickým Canvas rendererom, responzívnym HUD-om a lokálnym ukladaním postupu. Typecheck, testy (53/53) a produkčný build sú vynútené CI na každý push a pull request.

<details>
<summary><strong>Obsah README</strong></summary>

- [Čo je Operácia Kopanice?](#-čo-je-operácia-kopanice)
- [Rýchly štart](#-rýchly-štart)
- [Ako sa hrať](#-ako-sa-hrať)
- [Herná logika](#-herná-logika)
- [Misie](#-misie)
- [Technické riešenie](#-technické-riešenie)
- [Architektúra](#-architektúra)
- [Štruktúra projektu](#-štruktúra-projektu)
- [Testovanie](#-testovanie)
- [Vizuálny smer](#-vizuálny-smer)
- [Historický a dizajnový kontext](#-historický-a-dizajnový-kontext)
- [Roadmap](#-roadmap)
- [Licencia](#-licencia)

</details>

## 🎯 Čo je Operácia Kopanice?

Operácia Kopanice je taktická hra na uzloch mriežky v štýle puzzle GO hier. Hráč vedie partizána cez zimnú osadu, číta zorné lúče nepriateľov, načasuje pohyb a vyčistí cestu bez zbytočného poplachu.

Hra je postavená na jednoduchom, ale prísnom rytme:

1. **Vyber jeden krok alebo interakciu.**
2. **Sleduj okamžitý dôsledok.**
3. **Nechaj stráže vykonať presne jednu reakciu.**
4. **Uprav plán alebo použi neobmedzené vrátenie ťahu.**
5. **Dostaň sa k východu.**

Nejde o hru založenú na náhode alebo reflexoch. Každá mapa je malý logický problém a každá herná situácia sa dá reprodukovať z rovnakého stavu.

## 🚀 Rýchly štart

Projekt je pnpm monorepo. Herný web je artefakt `@workspace/operacia-kopanice`.

### Požiadavky

- Node.js s podporou ES modules
- pnpm
- moderný prehliadač s podporou Canvas 2D

### Inštalácia

```bash
pnpm install
```

### Vývojový server

```bash
pnpm --filter @workspace/operacia-kopanice run dev
```

Artifact workflow automaticky dodáva `PORT` a `BASE_PATH`. Pri ručnom spustení ich nastavte:

```bash
PORT=22332 BASE_PATH=/ \
  pnpm --filter @workspace/operacia-kopanice run dev
```

### Produkčný build

```bash
PORT=22332 BASE_PATH=/ \
  pnpm --filter @workspace/operacia-kopanice run build
```

Výsledok vznikne v:

```text
artifacts/operacia-kopanice/dist/public/
```

### Kontroly kvality

```bash
pnpm --filter @workspace/operacia-kopanice run typecheck
pnpm --filter @workspace/operacia-kopanice run test
pnpm --filter @workspace/operacia-kopanice run build
```

## 🎮 Ako sa hrať

### Ovládanie

| Akcia | Klávesnica | Myš / dotyk |
|---|---|---|
| Pohyb po mriežke | `↑` `↓` `←` `→` alebo `WASD` | Klik na susedný uzol |
| Čakanie | `Space` alebo `.` | Klik na vlastný uzol |
| Aktivácia generátora / zvona | `E` | Klik na objekt, keď na ňom stojíš |
| Hodenie kameňa | `E` | Klik na kameň pred hráčom |
| Vrátiť ťah | `U` alebo `Z` | Tlačidlo **Späť** |
| Reštartovať misiu | `R` | Tlačidlo **Reset** |
| Otvoriť menu | `Esc` | Tlačidlo **Menu** |

Držanie klávesov `U`, `Z` alebo `R` nespôsobí opakované vykonanie akcie.

### Základný cieľ

Na každej mape sa dostaň na políčko **východu**. Ak vstúpiš do smrtiaceho zorného poľa, narazíš do stráže spredu alebo stráž po reakcii získa priamy výhľad, misia končí neúspechom.

### Tiché zneškodnenie

Na políčko stráže môžeš vstúpiť iba vtedy, keď útok nie je čelný. Pohyb zo strany alebo zozadu stráž ticho zneškodní. Pohyb priamo do smeru, ktorým sa stráž pozerá, znamená odhalenie.

## 🧠 Herná logika

### Jedna akcia, jedna reakcia

```mermaid
flowchart LR
    A[Hráč vyberie akciu] --> B[Kontrola legálnosti]
    B -->|neplatná| A
    B --> C[Okamžitý výsledok hráča]
    C -->|východ| W[Úspech]
    C -->|odhalenie| L[Neúspech]
    C --> D[Officer alert a kontrola lúčov]
    D -->|smrteľný lúč| L
    D --> E[Stráže vykonajú jednu reakciu]
    E --> F[Nová kontrola kolízie a výhľadu]
    F -->|bezpečné| A
    F -->|odhalenie| L
```

Logika je rozdelená do čistých funkcií. Canvas, DOM, animácie ani náhodnosť nie sú súčasťou jadra pravidiel. Vďaka tomu sa rovnaký stav dá použiť v hre, v undo zásobníku aj v BFS solveri testov.

### Stráže

| Typ | Správanie | Čo treba sledovať |
|---|---|---|
| **Dôstojník / sentry** | Stojí na mieste a môže rotovať cez pevný cyklus smerov. | Vnútorné políčka lúča sú smrtiace. Posledné políčko lúča spúšťa officer alert. |
| **Pešiak / patrol** | Pohybuje sa po ručne zadanej trase tam a späť. | Smer pohybu, trasa, zorný rozsah a zmeny po poplachu. |
| **Sniper** | Vizuálna varianta sentry stráže s dlhším zorným lúčom. | Dlhá priama línia a načasovanie rotácie. |
| **Machinegunner** | Vizuálna varianta patrol stráže. | Pohyb po trase a pokrytie chodníkov. |

### Zorné lúče a dôstojnícky poplach

- Stráž vidí v smere svojho `facing` cez kardinálne susedné uzly.
- Steny, zavreté brány, stromy a skaly blokujú výhľad.
- Zorný lúč sa vykresľuje na mape ako nebezpečná červená zóna.
- **Vnútorné políčka dôstojníka sú stále smrtiace.**
- Vstup na posledné viditeľné políčko dôstojníka spustí varovanie namiesto okamžitej smrti.
- Blízki pešiaci v manhattanskej vzdialenosti najviac dva uzly sa označia ako `alerted` a deterministicky zmenia smer patrolovania.
- Pri prekrývajúcich sa lúčoch sa okrajová výnimka uplatňuje iba na konkrétneho dôstojníka; cudzí vnútorný lúč zostáva smrtiaci.

### Terminály a brány

Terminál je interaktívny uzol, ktorý po vstupe prepne pripojenú bránu:

```text
hráč vstúpi na terminál
        ↓
brána sa otvorí alebo zatvorí
        ↓
zmení sa pohyblivosť aj priechodnosť výhľadu
        ↓
hráč pokračuje v rovnakom ťahu podľa výsledku
```

### Odvrátenie pozornosti

Všetky distraction objekty sú deklarované priamo v definícii misie. Každý sa dá použiť iba raz a jeho stav sa ukladá do undo/reset snapshotu.

| Objekt | Aktivácia | Efekt |
|---|---|---|
| **Generátor** | Hráč na ňom stojí, potom `E` | Živé stráže v dosahu sa na jednu reakciu otočia do pevne zadaného smeru. |
| **Kameň** | Hráč stojí o jedno políčko ďalej a pozerá smerom na kameň, potom `E` | Kameň sa hodí o jedno políčko pred hráča; stráže v dosahu otočí na zadaný smer. |
| **Zvon** | Hráč stojí na zvone, potom `E` | Stráže v dosahu sa otočia smerom k zvonu; smer sa vypočíta pre každú stráž zvlášť. |

Každá aktivácia spotrebuje presne jeden ťah. Neživé stráže sa ignorujú a stráže mimo manhattanského rozsahu na efekt nereagujú.

## 🗺️ Misie

Misie sú malé ručne autorské puzzle. Testovací BFS solver prechádza všetky legálne akcie a kontroluje, že víťazná cesta existuje v stanovenom limite.

| # | Názov | Hlavná myšlienka |
|---:|---|---|
| 1 | **Zácvik** | Základný zorný lúč, východ a prvý generátor. |
| 2 | **Hliadka** | Rotujúci dôstojník, pohybujúci sa pešiak a načasovanie. |
| 3 | **Terminál** | Hacknutie terminálu a otvorenie brány. |
| 4 | **Ulička** | Úzky koridor medzi domami a bezpečný okamih rotácie. |
| 5 | **Prejazd** | Dvor s jedným vstupom, dôstojníkom a pešiakom. |
| 6 | **Prielom** | Terminál, zavretý východ a štvorfázová rotácia. |
| 7 | **Kameň** | Prvý puzzle založený na hodení kameňa. |
| 8 | **Výpadok** | Generátor je jediný spôsob, ako prekonať statickú stráž. |

Nová misia sa pridáva ako deklaratívny `GoLevel` v `src/go/levels/index.ts`. Nie je potrebné písať nový renderer ani nový stavový automat.

## 🛠️ Technické riešenie

### Vykresľovanie

- HTML Canvas 2D renderer.
- Izometrická projekcia diamantovej mriežky.
- Samostatné vykresľovanie terénu, nebezpečných políčok, postáv, objektov a dekorácií.
- Interpolácia vizuálnych pozícií oddeľuje plynulú animáciu od okamžitej zmeny logického stavu.
- Sprite cache zjednocuje načítanie obrázkov a variantov postáv.
- DOM overlay obsahuje menu, top bar, enemy panel, hint bar a outcome obrazovky.

### Terén a kolízie

Podporované typy buniek:

```text
void  floor  road  plank  mud  wall  tree  rock  exit
```

Domy, stromy, skaly, debny a ploty sú vizuálne deklarácie nad logickou mriežkou. Domy a stromy sú štandardne pevné; ľahké dekorácie môžu mať explicitne zapnuté alebo vypnuté blokovanie pohybu a výhľadu.

### Stav a undo

Runtime stav je serializovateľný a obsahuje:

```text
player
guards
gates
terminals
distractions
phase
outcome
turn
```

Undo preto obnovuje celý stav na hranici ťahu — nielen pozíciu hráča. Reset reštartuje iba aktuálnu misiu a nemení uložené odomknutie levelov.

### Ukladanie postupu

Postup a najlepšie výsledky sú uložené v `localStorage` prehliadača. Hra nepotrebuje účet ani sieťové volanie na samotné hranie.

## 🏗️ Architektúra

```mermaid
flowchart TB
    React[React App shell<br/>src/App.tsx] --> App[GoApp<br/>menu + HUD + progress]
    App --> Game[GoGame<br/>input + animation + controller]
    App --> Progress[progress.ts<br/>localStorage unlock + best-turn]
    Game --> Renderer[GoRenderer<br/>Canvas isometric board]
    Game --> Logic[Pure model logic<br/>movement + detection + turns]
    Logic --> Types[Serializable types]
    Logic --> Grid[GoGrid<br/>terrain + decoration collisions]
    Levels[Hand-authored levels] --> Grid
    Levels --> Logic
    Tests[Vitest BFS + simulation tests] --> Logic
    Tests --> Levels
    Tests --> Progress
```

Podrobný rozpis pravidiel, zoznam misií a modulovej mapy: [`docs/GO-DESIGN.md`](artifacts/operacia-kopanice/docs/GO-DESIGN.md). Sprite pipeline a ako pridať art: [`docs/ASSETS.md`](artifacts/operacia-kopanice/docs/ASSETS.md).

### Hlavné vrstvy

| Vrstva | Súbory | Zodpovednosť |
|---|---|---|
| **Model** | `src/go/model/types.ts` | Typy smerov, buniek, stráží, brán, terminálov, distraction objektov a runtime stavu. |
| **Pravidlá** | `src/go/model/logic.ts` | Čisté funkcie pre legálne pohyby, výhľad, detekciu, alerty, interakcie a reakcie stráží. |
| **Mriežka** | `src/go/model/grid.ts` | Prevod terénnych znakov na cell kind, bounds a kolízie dekorácií. |
| **Level design** | `src/go/levels/index.ts` | Ručne navrhnuté deklaratívne mapy, trasy, stráže a interakcie. |
| **Controller** | `src/go/GoGame.ts` | Vstup, animované dvojfázové ťahy, undo zásobník, log a callbacky pre HUD. |
| **UI shell** | `src/go/GoApp.ts` | Menu, odomykanie levelov, localStorage progress, enemy panel a outcome overlay. |
| **Renderer** | `src/go/GoRenderer.ts` | Izometrické Canvas vykresľovanie mapy, postáv, efektov a interaktívnych objektov. |
| **Postup** | `src/go/progress.ts` | Čisté funkcie pre odomykanie a best-score + `localStorage` perzistencia, degraduje bezpečne bez úložiska. |
| **Testy** | `test/go.test.ts`, `test/progress.test.ts` | BFS solvability, simulácie interakcií, kolízie, alerty, distraction objekty, undo pravidlá a odomykanie/best-score. |

## 📁 Štruktúra projektu

```text
.
├── artifacts/
│   ├── api-server/                 # spoločný API artefakt monorepa
│   └── operacia-kopanice/          # hlavný herný web
│       ├── public/                 # logo, ikony, sprity a verejné assety
│       ├── src/
│       │   ├── go/                 # GO puzzle jadro (celá hra)
│       │   │   ├── model/          # čisté pravidlá a serializovateľný stav
│       │   │   ├── levels/         # ručne definované misie
│       │   │   ├── GoApp.ts        # menu a HUD
│       │   │   ├── GoGame.ts       # controller a animácie
│       │   │   └── GoRenderer.ts   # izometrický renderer
│       │   ├── core/               # zdieľaná izo projekcia, kamera, input
│       │   ├── App.tsx, main.tsx   # tenký React mount point nad GoApp
│       │   └── docs/               # GO-DESIGN.md, ASSETS.md
│       ├── test/                   # go.test.ts, progress.test.ts
│       ├── index.html              # taktické vizuálne štýly webu
│       └── vite.config.ts          # BASE_PATH/PORT-aware Vite konfigurácia
├── .github/workflows/ci.yml        # typecheck + test + build na push/PR
├── attached_assets/                # zdrojové artworky a dizajnové podklady
├── CHANGELOG.md
├── package.json
├── pnpm-workspace.yaml
└── README.md
```

## ✅ Testovanie

Testy používajú čisté modelové funkcie bez DOM a bez Canvasu:

```bash
pnpm --filter @workspace/operacia-kopanice run test
```

Súčasťou testov je BFS solver:

1. načíta počiatočný stav levelu,
2. vygeneruje všetky legálne hráčove akcie,
3. aplikuje hráčovu polovicu ťahu,
4. posunie všetky živé stráže,
5. vyhodnotí nový stav,
6. pokračuje až po výhru, prehru alebo limit ťahov.

Pokryté sú najmä:

- riešiteľnosť všetkých ôsmich misií,
- priechodnosť terminálov a brán,
- kolízie domov, stromov, skál a dekorácií,
- tiché zneškodnenie a čelný náraz,
- rotujúce sentry a ping-pong patrol trasy,
- dôstojnícke edge alerty a prekrývajúce sa lúče,
- generátor, kameň a zvon,
- dosah a jednorazovosť distraction objektov,
- neplatná aktivácia mimo správnej pozície,
- stav distraction objektov v BFS kľúči a undo snapshot ochranách,
- odomykanie levelov, monotónnosť best-score a bezpečné správanie bez `localStorage` (`test/progress.test.ts`).

Pred odoslaním zmien odporúčame spustiť celú kontrolu:

```bash
pnpm --filter @workspace/operacia-kopanice run typecheck
pnpm --filter @workspace/operacia-kopanice run test
PORT=22332 BASE_PATH=/ \
  pnpm --filter @workspace/operacia-kopanice run build
```

CI (`.github/workflows/ci.yml`) spúšťa presne tieto tri kroky na každý push a pull request — zlyhanie ktoréhokoľvek z nich blokuje merge.

## 🎨 Vizuálny smer

Vizuál kombinuje:

- zasneženú kopaničiarsku osadu,
- realistické fotografické / predrenderované objekty,
- tmavý taktický HUD,
- mosadzné rámy a geometrickú linku loga,
- červené zóny ohrozenia,
- modré alebo svetlé zvýraznenie možného pohybu,
- výrazné portréty nepriateľov,
- responzívny enemy panel pre úzke telefónne obrazovky.

Použité hlavné assety:

- logo: `public/brand/operacia-kopanice-logo.png`
- webová ikona: `public/icon.png`
- manifest: `public/manifest.webmanifest`
- zdrojové artworky: `attached_assets/`

## 📚 Historický a dizajnový kontext

Priložený [Game Design Document](attached_assets/game_design_document_operacia_kopanice_1785576276724.pdf) zasadzuje širšiu víziu hry do obdobia Slovenského národného povstania v rokoch 1944–1945, najmä do prostredia Myjavskej pahorkatiny a Bielych Karpát.

Dokument opisuje väčšiu kampaň s partizánskou jednotkou, diverznými operáciami, špecializovanými postavami a systémami ako:

- infiltrácia železničného viaduktu,
- oslobodenie väzňa z kaštieľa,
- záchrana osady Cetuna,
- špecializácie Vodca, Ženista, Špión, Zved a Odstreľovač,
- inventár, schopnosti a audio podnety,
- rozšírený ECS model a cloudovú synchronizáciu.

Aktuálny webový artifact je zámerne užší a sústredí sa na **stabilné, hrateľné GO puzzle jadro**. GDD slúži ako dizajnový kontext a budúca vízia; prvky, ktoré nie sú uvedené v časti [Herná logika](#-herná-logika), nepovažujte za súčasť súčasného webového MVP. Plán postupného prepájania GO misií s naratívom GDD je vo [Fáze 3 roadmapy](#-roadmap).

## 🧭 Roadmap

Roadmap vychádza z priebežného auditu projektu a je rozdelená do fáz podľa naliehavosti — nie je to striktne sekvenčné poradie realizácie, ale poradie priority.

### ✅ Fáza 1 — Bezpečnostná sieť (hotovo)

Cieľ: zastaviť tiché straty (počas migrácie na pnpm workspace zmizlo CI, časť testov aj dokumentácia bez jediného PR review).

- CI (`.github/workflows/ci.yml`): typecheck + testy + build na každý push a pull request.
- Vrátené testy trvalého stavu hráča (`test/progress.test.ts` — odomykanie, best-score).
- Aktuálne `docs/GO-DESIGN.md` a `docs/ASSETS.md` namiesto zastaraných/chýbajúcich kópií.
- Odstránených ~9 000 riadkov nedosiahnuteľného real-time jadra (pôvodný ECS engine, nepoužitá shadcn/ui knižnica) a ~30 nepoužitých závislostí.

### Fáza 2 — Výkon a veľkosť

- zmenšiť/skomprimovať sprite PNG (viaceré cez 5 MB — `trees.png`, `house1.png`, `house2.png`) na skutočnú vykresľovaciu veľkosť; priamy dopad na dobu načítania na mobile,
- vyčistiť `attached_assets/` — desiatky MB konceptových renderov a duplicitných screenshotov, na ktoré README neodkazuje.

### Fáza 3 — Obsah a identita

- prepojiť GO misie s naratívnym rámcom [GDD](#-historický-a-dizajnový-kontext) — SNP 1944, partizánska brigáda Miloša Uhra — aspoň menom hráčovej postavy a krátkym úvodom pred misiou,
- zvážiť premenovanie/tematické zoskupenie misií v duchu troch kampaní z GDD,
- zapnúť pripravený, ale nevyužívaný Claude tactical-hint endpoint (`artifacts/api-server/src/routes/assistant.ts`) ako dobrovoľnú nápovedu pre zaseknutých hráčov.

### Fáza 4 — Rast

- pridať misiu, ktorú možno vyriešiť iba hodením kameňa,
- zobraziť jasný signál, kedy je okno generátora bezpečne otvorené,
- vizuálne odlíšiť prostredia misií (dnes takmer identická zasnežená dedina naprieč všetkými ôsmimi),
- rozšíriť audio a atmosférické feedbacky interakcií,
- pridať samostatnú mobilnú vrstvu bez rozbitia deterministického modelu.

## 🤝 Prispievanie

Pri pridávaní novej mechaniky:

1. definujte dátový typ v `src/go/model/types.ts`,
2. implementujte pravidlo ako čistú funkciu v `src/go/model/logic.ts`,
3. pridajte alebo upravte deklaratívnu misiu v `src/go/levels/index.ts`,
4. pridajte simulačné testy do `test/go.test.ts`,
5. doplňte render a HUD až po overení modelu,
6. spustite typecheck, Vitest a produkčný build.

CI beží automaticky na každý push a pull request a musí prejsť pred mergnutím — pozri [Testovanie](#-testovanie).

Dôležitý princíp projektu: **herná logika nesmie závisieť od DOM, Canvasu, časovača ani náhody.**

## 📄 Licencia

Projektové metadata deklarujú licenciu **MIT**. Pred verejnou distribúciou skontrolujte licenčné podmienky všetkých externých alebo generovaných artworkov v `attached_assets/` a `public/`.

---

<p align="center">
  <strong>Operácia Kopanice</strong><br>
  <sub>Naplánuj ticho. Pohni sa presne. Preži reakciu.</sub>
</p>

</details>
