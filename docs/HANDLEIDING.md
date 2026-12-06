# LIMINAL — handleiding (beta)

LIMINAL maakt van de M-VAVE FM-1 een experimenteel instrument: het klavier is een **Morphic Keyboard** (één aanslag
stuurt toonhoogte, klank, beweging, ritme en ruimte tegelijk) en meerdere FM-1's spelen via **SYNAPTIC** samen als
één instrument. Achtergrond: `LIMINAL_WORKDOCUMENT_v2.0.md` en `docs/LIMINAL_Morphic_Keyboard_Werkdocument.pdf`.

## Installeren

- **https://plieuw.github.io/LIMINAL-FM1/** in Chrome of Edge, FM-1 via een USB-datakabel: Installeren. Dat is de
  laatste release die op een FM-1 getest is.
- **Een beta** (zoals deze): download `liminal.fwsc` van de GitHub-release (pre-release) of uit
  een Actions-run, open de pagina met `?beta` erachter en kies het bestand bij "Een LIMINAL-bestand van jezelf".
- Eén bestand voor alles, sinds v0.5 met BLE MIDI en SYNAPTIC (de radio is uit bij het aanzetten).
- Een beta eerst op één FM-1, met een FM-1 Transporter bij de hand voor het geval hij niet meer start.
- Update-modus: OCT- en OCT+ samen 5 seconden vasthouden.

## Het scherm

Boven: het speelmodel (KEYS, ORBIT ...), het karakter, de modus en de vijf zones met hun niveau. De bogen tussen de
zones zijn de koppelingen (een hoge boog: sterk; de kleur: versterkend of tegenwerkend). Onder: de **visuele wereld**
met de klinkende stemmen, daaronder noot, octaaf, stemmen, tempo, de tweede core en de CPU-belasting.
Elke noot die begint laat in de wereld een spoor na dat in ruim een halve seconde uitdooft (CONSTELLATION: een
rimpeling, ORGANISM: een knop op het membraan, TERRAIN: een puls uit de grond). De kleur zegt wie de noot begon: jij
(accent), een andere LIMINAL (wit) of het instrument zelf (echo, tak, voorstel van de Behaviour Engine: themakleur).
Bij CPU-druk verdwijnen deze sporen als eerste.

## Het scherm (v0.9.8)

Boven: het karakter, de modus en vijf vakjes: P (de toets zelf) en K1–K4 met naam en waarde. Midden: de visuele
wereld. Onder: één rij met het octaafbereik, de 12 nottoetsen (vastgehouden: oplichtend) en de vijf groepjes als
letter (M L P W V) met hun drie standen; welke stand je vasthoudt staat even in woorden op de statusregel. Helemaal
onder: noot, octaaf, stemmen en tempo, en een regel voor meldingen, CPU en versie. HOME vasthouden toont
"PRESETS MODEL  SELECT LENS  ALGO LINK".

## Het klavier: één octaaf + het Morphic-veld (v0.9.1)

- **De onderste 12 toetsen** spelen noten: één chromatisch octaaf (F tot E), te verschuiven met OCT− / OCT+.
- **De bovenste 15 toetsen** spelen geen noten: het zijn vijf groepjes van drie die zolang je ze vasthoudt een dimensie
  opduwen: MATERIE (klank), LEVEN (beweging), PULSE (ritme), WERELD (ruimte) en VERBINDING (koppeling). In elk groepje
  is de eerste toets licht (ROOT), de tweede meer (GROW), de derde het meest (BLOOM); de sterkste die je vasthoudt telt.
  Loslaten glijdt terug naar wat de knoppen zeggen; SAVE bewaart alleen de knopstanden. Op USB MIDI gaan ze uit als
  CC 16..20 (0, 32, 80, 127).
- **Twee groepjes tegelijk** (bijv. MATERIE + LEVEN, of PULSE + WERELD) koppelen die twee dimensies zolang je ze
  vasthoudt: ze trekken elkaar mee, zo sterk als de zwakste van de twee (ROOT, GROW, BLOOM), ook als COUPLING op 0 staat.
- **KIEM (REC)**: druk REC en speel in de volgende maat op het Morphic-veld: die maat (16 zestienden op de beat) wordt
  opgenomen en speelt daarna rond, ook als je de toetsen loslaat. Wat je live speelt gaat erover heen (de sterkste
  telt). REC knippert tijdens het opnemen en brandt zolang de kiem speelt; REC nog eens wist hem, paniek ook.

## Bediening

| Knop | Wat |
| --- | --- |
| Toetsen | spelen via het speelmodel |
| OCT- / OCT+ | octaaf (-3 .. +3) |
| PRESETS | het karakter: BASIS, MATRIX, ORGANISM, PULSE, DREAM, CHAOS, RESONANCE, en de werelden HERBARIUM, TESLA, MYCELIUM |
| SELECT | de modus: MATRIX, MORPH, ECOSYSTEM |
| KNOB 1 .. 4 | TIMBRE, MOTION, RHYTHM, SPACE |
| ALGORITHM | tempo (40 .. 240 BPM) |
| HOME + ALGORITHM | hoe sterk de koppelingen werken |
| HOME + PRESETS | het speelmodel |
| HOME + SELECT | de visuele wereld |
| SAVE | bewaart alles (octaaf, karakter, modus, niveaus, tempo, koppeling, speelmodel, wereld, node-ID, het onthouden motief) |
| GLO | 1× NETWORK (BLE MIDI), 2× SYNAPTIC, 3× DIAG (meetwaarden), 4× terug |
| MASTER | volume |

## De vijf dimensies

- **PITCH**: de noot.
- **TIMBRE**: de klankkleur van een FM-stem (twee operators): 0 is een zuivere sinus, hoger is helderder en rijker.
- **MOTION**: vibrato (tot een halve toon); bij CHAOS een onvoorspelbare dwaling.
- **RHYTHM**: de noot pulseert op het gedeelde ritmeraster (1/4 .. 1/32 van de tel bij oplopende waarde).
- **SPACE**: links .. rechts.

Een karakter bepaalt de niveaus, de **koppelingen** (bijv. bij ORGANISM: hogere noten helderder, helderheid geeft
beweging), de verhouding van de operators, de envelope, de modus. (Sinds v0.10 spelen alle nottoetsen alle dimensies; de
bovenste toetsen sturen ze apart, zie hierboven.)

**Werelden als Species** (blauwdruk §3.3): HERBARIUM (groei: noten vertakken, toonhoogte opent het spectrum, getoond
als ORGANISM), TESLA (gekoppelde elektrische resonantie: een inharmonische operatorverhouding, helder en onrustig,
klank en beweging drijven elkaar aan), MYCELIUM (verdeelde interactie: ECOSYSTEM, het klavier als harmonisch netwerk
via ORBIT, getoond als TERRAIN). Een wereld zet ook speelmodel, visuele wereld en een vaste seed: dezelfde wereld
groeit elke keer op dezelfde manier. Daarna kun je alles weer zelf veranderen.

**MATTER (wavefolder).** Sommige werelden vouwen de golfvorm terug (TESLA sterk, CHAOS, HERBARIUM licht): rijker,
metaliger. Op hoge noten minder (tegen aliasing), en het gaat als eerste uit als de processor het zwaar heeft.

**Modi.** MATRIX: een noot ligt vast bij de aanslag. MORPH: klinkende noten glijden mee met de knoppen. ECOSYSTEM:
noten beïnvloeden elkaar (een nieuwe noot trekt de klank van de andere naar zich toe en duwt ze opzij) en de niveaus
dwalen langzaam uit zichzelf. In ECOSYSTEM luistert ook de **Behaviour Engine**: speel een motief (tot 8 noten) en laat
een tel stilte; dan stelt LIMINAL zachter iets voor: REPEAT (herhalen), ANSWER (gespiegeld antwoord in de toonsoort van
het motief), VARIATE (ritmische variant), BRANCH (het motief een stap verder) of REST (ruimte). Hoogstens drie keer per
motief; zodra jij speelt, stopt het meteen. Welke volgorde, hangt van de wereld af (HERBARIUM groeit, TESLA vonkt,
MYCELIUM antwoordt). Onderaan het scherm staat wat hij doet. In MATRIX en MORPH doet het instrument alleen wat je
speelt.

**Effecten (FX).** Druk **FX** (het lampje brandt): de effectlaag is open. **SELECT** kiest het effect: OFF, ORBIT
(een bewegende wolk: chorus/flanger) of ECHO (ping-pong-echo op de beat: 1/16, 1/8, gestippeld 1/8, 1/4; donker als een
tape-echo, tot ~1,5 s). Wisselen gaat met een korte overgang (geen klik). GLASS en ASH volgen later. **KNOB 1-4** zijn MATTER, MOTION, TIME en SPACE (SPACE is ook hoeveel effect je hoort). De
**bovenste 15 toetsen** zijn in deze laag effectgebaren (DRIVE, MODULATIE, TIJD, RUIMTE, FEEDBACK; ROOT/GROW/BLOOM,
zolang je ze vasthoudt). **FX** nog eens sluit de laag; het effect blijft klinken. Uit: SELECT op OFF. Nog niet
opgeslagen met SAVE. Bij CPU-druk gaat het effect als eerste uit.

**Faselagen (ORGANISM, HERBARIUM).** In deze klankfamilie neemt een nieuwe noot een vervagend spoor van de noot
ervoor mee in zijn modulatie: een melodie klinkt als één groeiend geheel. MATERIE vasthouden maakt het spoor sterker;
BLOOM verandert het (de vorige noot een kwint hoger). In de andere karakters klinkt alles als voorheen.

**Kruisen (HYBRID).** De laatste plek onder PRESETS is HYBRID: een nieuwe soort, gekruist uit de twee soorten waarop je
het laatst speelde (alleen voorbijdraaien telt niet). Speel bijvoorbeeld op ORGANISM, dan op DREAM, en draai naar
HYBRID: de statusregel toont "ORGANISM x DREAM". Elke dimensie neemt zijn koppelingen van één ouder mee, envelope en
niveaus liggen ertussen, de rest (modus, operatorverhouding, beweging, speelmodel, wereld, wavefolder, gedrag) komt
van de een of de ander. Dezelfde ouders geven altijd dezelfde hybride. SAVE bewaart de ouders.

**Geheugen.** Het laatste motief van twee of meer noten wordt onthouden; SAVE bewaart het mee. Speel in ECOSYSTEM één
noot en laat een tel stilte: het onthouden motief komt terug, verschoven zodat het op jouw noot begint, en de
voorstellen werken daarmee verder. Zonder onthouden motief gebeurt er na één noot niets; het begint nooit vanzelf.

## Speelmodellen (HOME + PRESETS)

- **KEYS**: een gewoon klavier.
- **ORBIT**: de kwintencirkel: naast elkaar liggende toetsen klinken een kwint uit elkaar; elke twee buren klinken
  samen.
- **MYCELIUM**: een noot groeit: na elke aanslag volgen drie takken (tertsen en kwinten), elk zachter en korter.
- **FLUX**: één doorlopende stem: een nieuwe toets laat de klinkende noot ernaartoe glijden, loslaten glijdt terug.
- **TOTEM**: toetsen zijn objecten die blijven: de toetsen 1-4 van het octaaf een drone, 5-8 een ritmecel, 9-12 een
  akkoord. Nog een keer drukken stopt het object. De lampjes van lopende objecten branden.

## Visuele werelden (HOME + SELECT)

- **CONSTELLATION**: elke stem een punt: links-rechts SPACE, hoogte de noot, een ring voor TIMBRE.
- **ORGANISM**: één levend lichaam: elke stem een lob, TIMBRE de diepte, MOTION het ademen, SPACE de leuning.
- **TERRAIN**: de noten als plaatsen: elke stem een heuvel (hoogte: het niveau, breedte: TIMBRE); de ingedrukte
  toetsen onderaan.
- **MANUSCRIPT**: het hele scherm is één folio van het speelmodel (geen knoppen of labels op het scherm; alleen een
  korte melding onderaan als je aan een knop draait): KEYS schrijft gespeelde noten als tekens (GLYPH), ORBIT toont de
  twaalf toetsen op de kwintencirkel met de klinkende intervallen (ASTROLABE), MYCELIUM de wortel en de takken:
  gestippeld zolang ze nog komen, doorgetrokken als ze klinken (HERBARIUM), FLUX de ene stroom met waar hij vandaan
  kwam (BALNEA), TOTEM twaalf vaten die gevuld zijn zolang hun object aan staat (APOTHECA). Het teken linksboven is
  de akoestische grammatica van het karakter. Met FX open zie je het gewone scherm met de effecten.

## BLE MIDI (GLO 1×)

Aansluiten zoals op HAWK CHUA's BLE MIDI-pagina:

| Knop | Wat |
| --- | --- |
| KNOB 1 BLE MODE | OFF, DEVICE (de FM-1 adverteert; een telefoon, computer of andere FM-1 als HOST verbindt), HOST (de FM-1 zoekt) |
| KNOB 2 SCAN | zoeken starten (HOST) |
| KNOB 3 DEVICE | een gevonden apparaat kiezen |
| KNOB 4 LINK | verbinden of verbreken |

Rood PLAY-lampje: er is een BLE-peer verbonden. De toetsen gaan via BLE uit. **Sinds v0.9.9 spelen noten die via
BLE binnenkomen hier niet meer** (ontwerpkeuze uit `LIMINAL_LIVING_FOLIO_BLUETOOTH_NETWORK.md`: Bluetooth beïnvloedt,
maar speelt geen noten); USB en TRS spelen wel gewoon. Valt de verbinding weg, dan wordt alles van de peer losgelaten.

**Wat Bluetooth mag beïnvloeden (sinds v1.0.0): SELECT op het NETWORK-scherm** kiest OFF (standaard), TONE, TIME,
PLACE of ALL; rechtsboven staat de keuze. Het wordt niet opgeslagen.
- **TONE**: een vaste lijst CC's van het verbonden BLE-apparaat duwt de klank, glijdend en begrensd (±40):
  CC 74 (helderheid) TIMBRE, CC 1 (modulatiewiel) MOTION, CC 10 (pan) SPACE; CC 16–19 (de Morphic-toetsen van een
  andere LIMINAL) dezelfde diepten als jouw eigen toetsen; CC 20 (VERBINDING) de koppeling. Andere CC's: genegeerd.
- **TIME**: de MIDI-klok van het BLE-apparaat; na twee vaste tellen volgt het tempo hem en wordt de tel gelijk
  getrokken ("BLE CLOCK: FOLLOWING"). Valt de klok 2 s weg, dan blijft het tempo staan en loopt LIMINAL zelf door.
- **PLACE**: het Bluetooth-apparaat dat je met PRESETS als PLACE kiest, maakt het stereobeeld breder naarmate het
  signaal sterker en zekerder is (geen afstand of richting); oud of onzeker: terug naar normaal.
Noten, gates en toonhoogte komen nooit via Bluetooth binnen. Valt de verbinding weg, dan glijdt alles terug.

**PLACE-baan:** het NETWORK-scherm toont Bluetooth-apparaten in de buurt als een baan (sterkte en betrouwbaarheid van
het signaal). PRESETS kiest er één als PLACE, HOME + PRESETS laat los.

## SYNAPTIC (GLO 2×)

FM-1's met LIMINAL vinden elkaar over de BLE MIDI-verbinding. Het scherm toont deze node (met zijn ID), de andere
nodes en hoe ze bereikt worden (lijn: direct, stippellijn: via een andere node). PRESETS kiest een peer:

| Knop | Wat |
| --- | --- |
| KNOB 1 MODE | PLAY, ECHO, CALL, MUTATION, GRAFT, FUSION, COLLECTIVE, CASCADE |
| KNOB 2 SEND | wat de peer van hier krijgt: NONE, NOTES, LEVELS, ALL |
| KNOB 3 RECEIVE | wat van de peer wordt aangenomen |
| KNOB 4 INFL. | hoe sterk de peer hier invloed heeft |

**Sinds v0.9.9 komen noten van een peer hier niet meer binnen** (zie BLE MIDI hierboven): PLAY, ECHO, CALL, FUSION en
CASCADE sturen nog wel jouw noten weg, maar spelen die van de ander niet. MUTATION, GRAFT en COLLECTIVE (niveaus,
karakter, tel) werken wel.

- **PLAY**: zijn noten klinken hier (uit sinds v0.9.9).
- **ECHO**: zijn noten klinken, en een tel later nog eens een kwint hoger en zachter.
- **CALL**: call & response: zijn frase wordt gehoord en na een pauze hier beantwoord, gespiegeld rond de eerste noot;
  het antwoord gaat ook naar hem.
- **MUTATION**: zijn zone-niveaus trekken aan de jouwe (sterkte: INFLUENCE).
- **GRAFT**: deze FM-1 neemt zijn karakter en niveaus over; zet je GRAFT uit, dan komen de jouwe terug.
- **FUSION**: zijn noten voegen zich in de harmonie die hier klinkt (naar de dichtstbijzijnde toon die hier klinkt).
- **COLLECTIVE**: één tel voor de groep: tempo en ritmeraster volgen de node met het laagste ID (alleen technisch:
  hij bepaalt niets aan de muziek).
- **CASCADE**: zijn noten klinken hier en gaan een kwart hoger door naar de andere peers.

Een DUET: de ene FM-1 op DEVICE, de andere op HOST en LINK naar "LIMINAL FM-1". Meer dan twee: het protocol stuurt
door via tussenliggende nodes, maar de BLE-stack van de FM-1 kan nu één verbinding tegelijk (zie docs/SYNAPTIC.md).

## DIAG (GLO 3×)

De meetwaarden voor de hardware-audit (`docs/engineering/FM1_HARDWARE_PROFILE.md`): de flashchip (JEDEC-ID), welke
opgeslagen toestand gevonden is, hoe lang een audioblok duurt (nu en maximaal, van de 2.901 µs), underruns (LATE),
CPU-piek, stemmen en de laagste CPU-limiet, de tweede core, RAM, gebruikte stack, tekenkosten van het scherm en
SYNAPTIC-verlies. KNOB 1 wist de pieken. Fotografeer het scherm na elke test uit de testmatrix.

## Veiligheid en grenzen

- **CPU-bewaking**: loopt de audio achter of de belasting boven 90 %, dan gaat eerst wat het minst mist: visuele
  details, dan rust de Behaviour Engine, dan gaat de wavefolder uit, en pas daarna mogen er minder stemmen klinken (tot
  4). Na 10 s onder 50 % komt alles stap voor stap terug.
- **Tweede core**: rekent elke tweede stem; valt hij uit, dan neemt de eerste het over (CORE 2 OFF op het scherm).
- **Note-off gaat voor**: een volle wachtrij laat nooit een noot hangen; een weggevallen peer laat zijn noten los.
  Per MIDI-bron (USB, TRS, BLE) wordt bijgehouden welke noten hij vasthoudt: een herhaalde note-on houdt één keer
  vast, een note-off van een andere bron beëindigt hem niet.
- **Opslaan**: SAVE schrijft één record met versie en CRC (LIM3). Een beschadigd record wordt genegeerd (de
  standaardwaarden klinken), instellingen van v0.1/v0.2 worden overgenomen.
- **Nog niet getest op de FM-1** (deze beta): de Morphic-engine (CPU), de speelmodellen, de werelden, SYNAPTIC tussen
  twee FM-1's. BLE zelf is dezelfde code die op HAWK CHUA werkt.
- **Nog niet gebouwd**: Collective Memory, synchronisatie van externe MIDI-klok, meerdere BLE-verbindingen tegelijk.
