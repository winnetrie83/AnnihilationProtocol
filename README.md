# Annihilation Protocol

**C++17 · raylib 5.5 · 2D top-down actie/strategie · LAN en singleplayer**

Annihilation Protocol is een in ontwikkeling zijnde tank- en infanteriegame voor het vak C++ binnen de opleiding Elektronica-ICT aan Hogeschool PXL. Je bestuurt zelf een soldaat of voertuig, werkt samen met je team, verovert bouwplaatsen, beheert grondstoffen en probeert het vijandelijke team uit te schakelen. De ingebouwde map editor maakt het mogelijk om eigen speelvelden en herbruikbare objecten te ontwerpen.

- **Auteur:** Timmy Verrept (Winnetrie)
- **Huidige codeversie:** 0.5.3 (Phantom en simulatieprestaties), toepasbaar op 0.5.2
- **Mapformaat:** 20 | **LAN-protocol:** 72
- **Repository:** [winnetrie83/AnnihilationProtocol](https://github.com/winnetrie83/AnnihilationProtocol)
- **Ontwikkelstatus:** speelbaar prototype; verdere balans, tests en afwerking gepland.

## Inhoud

- [Spelconcept en mogelijkheden](#spelconcept-en-mogelijkheden)
- [Installeren en compileren](#installeren-en-compileren)
- [Een spel starten](#een-spel-starten)
- [Bediening](#bediening)
- [Map editor](#map-editor)
- [Technische architectuur](#technische-architectuur)
- [UML-klassendiagram](#uml-klassendiagram)
- [Projectstructuur](#projectstructuur)
- [Beoordelingsvereisten](#beoordelingsvereisten)
- [Tests en beperkingen](#tests-en-beperkingen)
- [Planning en credits](#planning-en-credits)

## Spelconcept en mogelijkheden

### Gevechten en voertuigen

Het speelveld wordt van bovenaf weergegeven. Infanterie beweegt vrij, terwijl tanks vooruit/achteruit rijden, hun chassis draaien en onafhankelijk met hun koepel richten. De speler kan geschikte vriendelijke onbemande voertuigen betreden en verlaten. De meeste wapens hebben een magazijn, reservemunitie en een herlaadtijd. De Microwave Tank gebruikt een hittemeter. Vaste Gatling-, Cannon- en Rocket-turrets hebben onbeperkte reserve maar moeten nog steeds herladen. De draagbare sentry gun heeft 60 geladen en 540 reserveschoten zonder bevoorrading. Schade, projectielen, explosies en botsingen worden in de simulatie verwerkt; de grafische effecten en geluiden zijn daarvan gescheiden.

| Tank | Rol | Bijzonderheid |
|---|---|---|
| Light | Verkenning en mobiliteit | Snel en relatief licht gepantserd |
| Medium | Algemeen inzetbaar | Balans tussen mobiliteit en vuurkracht |
| Heavy | Zware aanval | Meer HP en een krachtig kanon |
| Mammoth | Zwaarste voertuig | Dubbele hoofdloop, secundaire MAG-koepel, optionele tweede bemanning |
| Flamethrower | Gevechten op korte afstand | Uitwaaierende vlammenstraal met 180 px bereik |
| Microwave | Afstandsaanval | Onbeperkte munitie, 520 px bereik, afnemende schade en een hittemeter |

Alle zes tanktypes gebruiken dezelfde abstracte basisklasse `Vehicles::Tank`. De concrete klasse levert voertuigstatistieken en `CombatUnit` bewaart de actuele toestand van iedere eenheid.

De Microwave Tank en de Flamethrower Tank richten tijdens het rijden één doorlopende straal vanuit de loop. Het voorste deel heeft tijd nodig om een doel te bereiken. Als je stopt met vuren, vliegt het laatste deel in de laatst gebruikte richting verder.

De simulatie in `src/world/area_beams.cpp` controleert per stap negen banen op botsingen. Zo kan een deel van de straal door een deuropening terwijl de rest op de muur stopt. Interne pulsen bepalen wanneer een doel schade krijgt. Elke puls kan hetzelfde doel maar één keer raken, ook als meerdere banen het raken.

**Microwave Tank**

De straal heeft een dunne witblauwe kern met twee bewegende golven binnen de breedte van de loop. De schade neemt af met de afstand. Je kunt onbeperkt vuren zolang je de straal laat afkoelen tussen salvo’s. De balk **Beam heat** en de boog rond het vizier tonen de hitte. Bij 75% worden beide oranje. Laat op dat moment de vuurknop los om af te koelen.

Na 6 seconden continu vuren vanuit koude toestand bereikt de tank 100% hitte. Een rood kruis in het vizier en een aftelling geven aan dat het wapen 4 seconden geblokkeerd is. Pas op 0% werkt de straal weer. Houd je de vuurknop ingedrukt, dan hervat de tank automatisch het vuren. De tank koelt ook af zonder bestuurder. Herladen, bevoorraden bij het HQ of van bestuurder wisselen kan de blokkering niet opheffen.

**Flamethrower Tank**

De vlammen vormen een smalle hete kern aan de loop en waaieren naar de uiteinden uit. Vlamtongen aan de buitenkant bewegen trager dan de kern. Rook en vonken volgen de straal.

**Shroud, Fog of War en dekking**

Shroud verbergt nog niet verkend terrein. Fog of War verduistert verkende gebieden buiten het huidige teamzicht. Beide volgen opnieuw het oorspronkelijke cirkelvormige zichtbereik uit 0.4.4, zonder extra schaduwen van huisjes, muren of barrières. De bestaande botsingen, fysieke blokkering van schoten en dakbedekking blijven onafhankelijk van deze mist werken.

Daken bedekken projectielen, stralen en inslagen. Ook als een teamgenoot een dak laat vervagen, blijft het stuk van een straal onder de daktiles voor de speler buiten verborgen. Wie zelf onder het doorzichtige dak staat, ziet dat stuk wel.

**Wapens en inslagen**

Schoten en vuurflitsen volgen de positie, richting en schaal van de afgebeelde loop. De dubbele Gatling- en raketkoepels wisselen van loop. De twee hoofdkanonnen van de Mammoth gebruiken de werkelijke opening van de gespiegelde lopen. Zit er een obstakel tussen de eenheid en de loopmond, dan stopt het schot bij dat obstakel en blijft de flits aan de andere kant weg.

Metaal geeft korte vonken. Steen geeft stof en brokjes, hout geeft splinters. Raketten laten een uitwaaierend rookspoor achter en explosies hebben een korte drukgolf. Deeltjes en lichtflitsen zijn visueel en veroorzaken geen extra schade.

De vijf infanterieklassen hebben sinds 0.4.1 dubbel zoveel HP.

| Klasse | HP | Specialiteit |
|---|---:|---|
| Crewman | 200 | Voertuigen besturen en vechten met het jachtgeweer |
| Engineer | 230 | Veroveren, herstellen, hacken, mijnen leggen en sentry guns ontmantelen |
| Assault | 240 | Automatisch geweer en een plaatsbare sentry gun |
| Anti-tank | 210 | Voertuigen beschieten met de bazooka |
| Phantom | 180 | Camouflage, zwaar gedempt pistool en drie C4-ladingen |

De klassen, eenheden en wapens staan in `src/infantry/infantry_classes.hpp`, `src/players/deployment.hpp`, `src/world/combat_units.hpp` en `src/weapons/`.

**Repareren met de Engineer**

Kies te voet de reparatiestraal met `2` en houd de vuurknop ingedrukt. Richt op een beschadigd gebouw, voertuig of een geschikte ondersteunende eenheid van je eigen team. De straal vertrekt aan het uiteinde van het wapen en loopt door het vizier. Het bereik blijft 160 px vanaf het middelpunt van de Engineer. De straal stopt bij het eerste obstakel en kleurt groen bij actief herstel. De energiebalk in de HUD en de ring rond het vizier tonen de persoonlijke voorraad.

Een volle lading van 100 energie herstelt in 20 seconden maximaal 1.000 HP. Elke 0,2 seconde herstelt de straal maximaal 10 HP voor 1 energie. Bij een blokkade, naast het doel of bij een volledig hersteld doel verbruik je niets. Je team behoudt zijn grondstoffen.

Na 3 seconden zonder herstel krijg je automatisch 1 energie per seconde terug, ook met het pistool in de hand of in een tank. Bij een volledig lege voorraad werkt de straal weer vanaf 5 energie. Zo voorkom je een knipperende straal als je de vuurknop ingedrukt houdt. Opnieuw een uitrusting kiezen bij het HQ vult de voorraad niet aan. Na een respawn begin je met een volle lading.

### Teams, economie en gebouwen

Er zijn maximaal **12 deelnemers** (mensen en AI samen), verdeeld over **2–4 teams** per wedstrijd. Er zijn 14 beschikbare teamkleuren; kleur en logisch teamnummer zijn afzonderlijke begrippen. Elk team heeft een eigen voorraad Credits, Metal, Electronics en Oil. Het bouwen en aankopen van eenheden kost grondstoffen. Sommige vernietigde objecten laten grondstoffen achter.

| Gebouw | Effect per actief gebouw (voorlopige balans) |
|---|---|
| Main Building / HQ | Deployment en respawn binnen 300 wereldpixels; 5 Credits/s; kleine Electronics-noodvoorraad per team |
| Radar Station | Toegang tot minimap en tactische kaart |
| Oil Refinery | 2.5 Oil/s; +10% voertuigsnelheid |
| Vehicle Repair Center | Passieve reparatie van voertuigen, extra lokaal effect |
| Hospital | Passieve genezing van infanterie, extra lokaal effect |
| Electronics Plant | 2 Electronics/s |
| Metal Processing Plant | 3 Metal/s |
| Energy Plant | +20% respawn- en verdedigingstorenfrequentie |

Numerieke gebouweffecten tellen maximaal vijf actieve exemplaren per soort mee. De actuele kosten, HP, bouwtijden en effecten staan in [structure_specs.hpp](src/world/structure_specs.hpp).

Alleen een levende Engineer te voet kan een bouwplatform of neutrale vaste verdediging veroveren. Bij het naderen ziet hij een amberkleurige ring met een straal van 125 px. Zodra het middelpunt van zijn personage binnen de ring ligt, wordt deze mintgroen. De rand is ononderbroken en blijft bij elke zoomstand twee schermpixels breed. De balk boven het gebouw of de koepel geeft de voortgang aan.

| Doel | Tijd |
|---|---:|
| Radar, olieraffinaderij, hospitaal, elektronica, metaal, Gatling- en kanonplatform, neutrale vaste verdediging of sentry | 36 s |
| Voertuigherstelcentrum, energiecentrale en raketplatform | 42 s |
| HQ-platform | 60 s |

Per doel loopt één timer. Extra Engineers versnellen de verovering niet. Vijandelijke infanterie in de zone pauzeert de voortgang. Als de laatste Engineer vertrekt en niemand het gebied betwist, loopt de voortgang terug. Vernietig een voltooid vijandelijk gebouw om het platform opnieuw te kunnen veroveren. De simulatie controleert eigendom, kosten en bouwstatus. Een team zonder operationeel HQ kan zich niet opnieuw inzetten. Voor uitschakeling tellen ook de resterende eenheden mee.

**Noodvoorraad voor engineers:** de klasse blijft 50 Credits en 10 Electronics kosten. Heeft een team een operationeel HQ maar geen actieve Electronics Plant, dan ontvangt het één Electronics per vijf seconden zolang de teamvoorraad lager dan 10 is. De productie is per team (niet per HQ), stopt bij de prijs van een engineer en begint opnieuw na uitgaven. Een Electronics Plant produceert normaal 2 Electronics/s per actief exemplaar, zonder deze noodlimiet. Hierdoor kan een team zelfs vanuit nul Electronics herstellen; het kan geen onbeperkte Electronics met alleen een HQ opbouwen.

### Gevechtsbalans en statuseffecten (0.5.0)

De deployment toont HP, snelheid, pantser, bereik, schietinterval en schade per projectiel/pellet/puls tegen een Rifle Soldier, Heavy Tank en operationeel gebouw. De getoonde schade is vóór afstandsverzwakking.

| Specialist | Infanterie | Zwaar pantser | Gebouw |
|---|---:|---:|---:|
| Flamethrower | 34 | 4 | 4 |
| Microwave | 24 | 30 | 2 |

De Microwave behoudt aan het einde van zijn bereik 40% van de pulssterkte. De bestaande hittecyclus en beperkte brandstofmunitie van de Flamethrower zijn behouden. Het kanon van de Light Tank heeft minder gebouwschade dan zwaardere tanks. Bazooka en kanonnen bevoordelen gepantserde doelen; de tabel en het werkelijke schadepad delen dezelfde regels.

- Brand bij een getroffen infanterist: 0,9 s, 4 HP per 0,3 s; nieuwe treffers verlengen het effect, ze stapelen geen afzonderlijke timers.
- Suppression: 0,7 s na treffers van Rifle, MAG of Gatling op infanterie; spreiding +35%.
- Microwave disruption op tanks en verdedigingstorens: 0,8 s; draaiende koepels zijn 20% trager.
- Kritieke tanks bij 25% HP of minder rijden 25% trager. Reparatie boven de drempel herstelt snelheid. Rook, vuur en vonken maken de condities zichtbaar; de HUD toont relevante status.
- Startvoorraad per team: 130 Credits, 30 Metal, 25 Electronics, 25 Oil. De HUD toont ook productie per seconde. Flamethrower kost 95 Credits, Mammoth 220, naast hun overige grondstoffen. HQ-bevoorrading kost 20 Credits + 5 Oil voor de Flamethrower, 20 Credits + 2 Metal per lege gangbare tankmunitiebank, 15 Credits + 2 Metal voor de Mammoth MAG en 10 Credits voor infanterie. Vanaf 0.5.1 kan elke geselecteerde, gedeeltelijk lege bank worden aangevuld; de kosten worden per ontbrekende fractie naar boven afgerond. Een volle bank kost niets. Elke betaalde bank wordt afzonderlijk gevuld; de Microwave blijft munitievrij. Het opnieuw selecteren van een klasse vult de mijnen niet gratis aan.
- Specialistische bots wegen het type bekende vijand hoger mee, proberen hun passende afstand te houden, prioriteren kritiek beschadigde voertuigen bij reparatie en wegen eigen voorraden en bestaande eenheden mee bij aankopen. Ze krijgen geen extra zicht of middelen.

### Phantom en simulatieprestaties (0.5.3)

Het gedempte pistool doet 85 schade per directe treffer op de vijf infanterieklassen. Tegen robots, voertuigen en gebouwen gelden de bestaande waarden. De Phantom behoudt 180 HP. Een schot verbreekt stealth tot tien seconden na het laatste schot.

Ga te voet tot vlak bij een vijandelijk gebouw, richt de cursor op de gevel en druk op **H** (of de ingestelde granaattoets). Het bereik is 56 wereldeenheden vanaf het midden van de soldaat tot het botsingsvlak. Een muur blokkeert de actie. De HUD toont de voorraad. Plaatsen verbreekt stealth niet. De markering en de aftelling verschijnen waar de lading zichtbaar is.

- Drie ladingen per leven. Een klassewissel of munitiebeurt vult ze niet aan.
- Na vijf seconden simulatietijd krijgt alleen het doelgebouw 500 schade. Eén lading per gebouw tegelijk. Een nieuw leven wist een eerder geplaatste lading niet.
- Functionele vijandelijke gebouwen inclusief HQ zijn geldige doelen. Decoratie, platformen en neutrale, bevriende of onverwoestbare gebouwen vallen af. Als het doel verdwijnt of bevriend wordt vervalt de lading.
- Het spel schrijft effectieve schade en een eventuele vernietiging bij de plaatser bij. Alle LAN-spelers hebben versie 0.5.3 nodig.

De AI hergebruikt de zichtcontrole van een tegelmiddelpunt binnen één teamobservatie voor alle kaartlagen. Afwijkende objectposities behouden hun eigen controle. Singleplayer slaat de LAN-historiek en de periodieke netwerkcontrolesom over. De simulatie blijft op 60 stappen per seconde draaien.

### Kaartselectie op de achtergrond (0.5.2)

De host kiest met de pijlen een andere kaart. Tijdens het lezen blijft de vorige preview zichtbaar en verschijnt LOADING MAP. De lobby blokkeert de startknop en beide pijlen zolang het resultaat onderweg is. Teruggaan annuleert de zoekopdracht tussen twee bestanden. Het lopende bestand kan nog even tijd vragen.

Het inlezen en valideren van de kandidaten gebeurt op één achtergrondthread via C++17 en Threads::Threads. De initiële bestandslijst, de definitieve LAN-controle, netwerkoverdracht en weergave blijven op de hoofdthread. Wie alleen ongeschikte ontwerpen heeft, behoudt de huidige kaart.

### Infanterie, teamplay en wedstrijdrapport (0.5.1)

- Alle vijf klassen lopen 15% sneller. Houd Left Shift ingedrukt om op 155% van de oude loopsnelheid te sprinten. Stamina bedraagt 100, daalt 25/s en herstelt 18/s; na uitputting kan je opnieuw sprinten vanaf 25. Richting, dekking en botsingen blijven gelden.
- Phantom begint in stealth, blijft verborgen tijdens lopen en sprinten en wordt pas zichtbaar bij een werkelijk afgevuurd schot. Na tien seconden zonder verder schot herstelt stealth. Een lege trekker onthult hem niet. Vijanden zien geen bewegend struik-sprite en er is geen nabijheids-onthulling; bots mikken niet op verborgen Phantoms. Vriendelijk zicht, fysieke collision en blind schieten blijven werken.
- Na ongeveer 0,45 s aaneengesloten Flamethrower-vuur kunnen maximaal 96 tijdelijke brandplekken ontstaan binnen het door botsingen begrensde vlambereik. Ze doven na drie seconden, veroorzaken 5 schade per 0,4 s op vijandelijke infanterie binnen 24 px, stapelen niet en gaan niet door muren. Zwartgeblakerde plekken vervagen daarna in zes seconden.
- Assault heeft twee fragmentatiegranaten en Engineer twee rookgranaten per leven, gedeeld kit-aantal bij vrijwillige klassewissel. H gooit tot maximaal 160 px langs een vrij traject. Na 0,65 s ontploft de frag (85 maximale infanterieschade, 20 tankschade; dekking blokkeert) of vormt de smoke een lokale zone van vijf seconden. Smoke verbergt vijandelijke eenheden voor gebruikers en bots buiten 65 px van een teamwaarnemer, zonder Shroud, Fog of War of projectielbotsing te wijzigen.
- Bazooka blijft nauwkeurig bij stilstand, spreidt licht bij bewegen. Crewman-interactie blijft onmiddellijk.
- C wisselt tussen zeven teambevelen, V verzendt het gekozen bevel op de cursorpositie in het speelveld. De markering blijft 15 seconden zichtbaar voor het eigen team op het veld en (indien radar actief) de tactische kaart. Eén actief bevel per speler, 1,5 s tussen bevelen. Bots volgen bevelen passend bij hun rol, met normale prioriteiten voor direct gevaar en herstel. Er wordt geen vijandelijk zicht onthuld.
- Scoreboard F3 en het eindrapport tonen kills/deaths, schade, ontvangen schade op gecontroleerde eenheden, vernietigde/gehackte tanks, vernielde gebouwen, captures, werkelijk gerepareerde HP, actieve resourceverzameling, directe hits per afgevuurd projectiel/pellet/puls en nauwkeurigheid. Extra teamtotalen worden onderaan getoond. Teamproductie en area-of-effect-schade tellen niet als afzonderlijke directe treffers.
- Combat Training Arena is bereikbaar vanuit het hoofdmenu en gebruikt een afzonderlijke in-memory kaart met alle zes vriendelijke voertuigen, testdoelen, dekking en een grote sandbox-voorraad. F2 herstart de arena. Geen gebruikersbestand wordt aangemaakt.
- Sinds 0.5.1 synchroniseert de LAN-code nieuwe acties, stamina, stealth, statistieken, brand/rook en teambevelen. LAN-browser herleest actieve broadcastinterfaces; ping wordt ook tijdens de wedstrijd weergegeven. Beperkte TCP-herverbinding bewaart dezelfde match bij korte netwerkonderbrekingen; het herstarten van de applicatie wordt niet ondersteund.
- AI herplant bij nieuwe teambevelen, gebruikt sprint, ontwijkt waargenomen grondvuur, gebruikt fraggranaten, steunt nabije tankbots en waardeert vijandelijke productielocaties. De navigatiecache gebruikt een lijst van bekende obstakels in plaats van telkens alle kaartcellen te doorlopen. Geen nieuwe zichtvoordelen.

### Fog of war en AI

Een team deelt zichtinformatie van zijn eigen eenheden en gebouwen. Niet-waargenomen vijanden worden niet live op de kaart getoond. De tactische kaart onthoudt eerder verkende informatie; wrakken verdwijnen na verloop van tijd. De huidige zichtberekening is radiaal, met aparte regels voor camouflage en concealment; het is geen volledig zichtlijnmodel door muren.

AI-tegenstanders draaien uitsluitend op de host. Elke bot krijgt één van zeven profielen en een onafhankelijk moeilijkheidsniveau (Easy, Normal, Hard of Expert). De host deelt de resulterende normale invoer en commando's met de clients; bots krijgen geen gratis middelen, extra HP, schade of zichtbereik.

| Profiel | Voorkeur |
|---|---|
| Infantry | Infanterie, verkenning en waar mogelijk Phantom |
| Armor | Voertuigaankopen afgestemd op het bekende vijandelijke leger, bestaande eigen tanks en betaalbaarheid |
| Defense | HQ-verdediging, hulp bij noodsignalen en escorte |
| Balanced | Aanval, verkenning en teamtaken zonder uitgesproken specialisatie |
| Aggressive | Actiever aanvallen en dichterbij vechten |
| Engineer | Engineer-deployment, capture, reparatie, mijnen en lege sentries recupereren |
| Economic | Loot, salvage, schaarse grondstoffen en economische bouwplaatsen |

Easy reageert en plant langzamer; hogere niveaus herplannen vaker, voorspellen waargenomen beweging, verdelen teamtaken strikter en reageren sneller. De AI gebruikt gedeelde waarnemingen met tijdsbegrensd contactgeheugen. Per team worden taken verdeeld, één Engineer krijgt voorrang bij schaarse middelen, en constructiekeuze weegt onder andere voorraden, aanwezige gebouwen, beschadigde eenheden en HQ-noodsignalen mee. A* gebruikt fijnere navigatiecellen voor infanterie dan voor tanks, houdt rekening met bekende statische obstakels, plant omwegen naar bruikbare schietposities en combineert begrensde routezoekopdrachten met lokale botsingsvermijding. De bot kan normale lootinteractie, salvage, ontmanteling, reparatie, escorte, terugtrekken, munitiebevoorrading, tankkeuze, Mammoth-koepelwisseling en Microwave-afkoeling gebruiken. Autonome map-eenheden hebben eenvoudiger lokale uitwijking.

De host kan met de bestaande Debug-toets (standaard F10) de actuele taken, HP, resterende routepunten en vastloopindicator van vriendelijke bots zien (alle bots wanneer fog uitgeschakeld is). Shroud, Fog of War, dakfade, kaartgeheugen en projectielrendering zijn ongewijzigd ten opzichte van 0.4.5a. De AI blijft een heuristisch systeem: nauwe doorgangen, dynamische blokkades, balans en tactische keuze kunnen nog verder worden verbeterd.

### Geluid en opstartscherm

Het opstartscherm toont de laadstap, de voortgang en één van zes speltips. De illustratie wordt na het laden vrijgegeven. De game voegt geen wachttijd toe.

Open **Settings → Audio** en gebruik **Test voice** om het stemvolume van ARGUS te beluisteren. Met **ARGUS voice** schakel je de Engelstalige radioberichten uit of in. De interfacegeluiden blijven afzonderlijk instelbaar. **Mute audio** dempt alles. Met **Save & back** bewaar je de wijzigingen. Oudere profielen behouden hun naam, toetsen en geluidsinstellingen.

| Regelaar | Wat je hoort |
|---|---|
| Master volume | Het gezamenlijke volume van alle kanalen |
| Music | Achtergrondmuziek van het menu, de editor en de wedstrijd |
| Weapons | Schoten, naderende raketten, vlammenwerper en microgolfstraal |
| Impacts and explosions | Inslagen, schade, explosies, interacties, koepels en reparaties |
| Vehicle engines | Motorgeluid per tanktype, inclusief starten, stoppen en motorschade |
| Movement | Voetstappen, uitrusting, rupsbanden en remmen |
| Ambience | Wind en activiteit rond zichtbare gebouwen |
| Interface | Menu, grondstoffen, mijnstatus, camouflage en deployment |
| ARGUS voice | Gesproken meldingen voor de speler en het team |

ARGUS meldt onder meer betwiste posities, de bouw van gebouwen, radarwijzigingen en aanvallen op het eigen HQ. Dringende berichten krijgen voorrang. Een waarschuwing voor hetzelfde aanhoudende gevaar wordt tijdelijk onderdrukt. Je hoort het afhaalsignaal voor grondstoffen alleen bij een werkelijke toename van de voorraad.

Elk van de veertien wapengeluiden heeft drie varianten. De Mammoth geeft één knal per afgevuurde loop. Inslagen op staal en steen klinken verschillend. Het volume van een inslag volgt de regelaar **Impacts and explosions**. De geluiden van de speciale tankstralen gebruiken hun bestaande doorlopende audiokanalen.

De volgende meldingen zijn persoonlijk. In een Mammoth krijgt de schutter van het lege wapen de waarschuwing.

| ARGUS | Wanneer |
|---|---|
| Out of ammo | Je probeert te schieten met een leeg wapen zonder reserve. Tijdens normaal herladen blijft de stem stil. |
| Heat critical | De Microwave Tank bereikt 75% hitte. |
| Overheated | De straal blokkeert bij 100% hitte. |
| Weapon ready | De oververhitte straal is volledig afgekoeld. |
| Energy depleted | De Engineer heeft de laatste energie voor de reparatiestraal verbruikt. |
| Emergency ejection | Je wordt uit een vernietigd voertuig geslingerd. |
| Ammunition replenished | Je hebt bij het HQ munitie aangekocht voor een leeg wapen. Gewoon herladen geeft geen melding. |
| Mine armed | Je eigen mijn staat op scherp. |
| Sentry recovered | Je hebt een bevriende sentry ontmanteld. |

De waarschuwing voor een leeg wapen klinkt hoogstens eenmaal zolang je de vuurknop ingedrukt houdt. Snel opnieuw klikken herhaalt de melding niet meteen. Je bedient deze meldingen met de bestaande ARGUS-instellingen.

### Soundtrack

Open in het hoofdmenu **Settings → Audio** en klik op **Next track** om de vijf instrumentale nummers te beluisteren. **Now playing** toont de titel. Het standaardvolume voor **Music** is 38%. Met **Music: on/off** schakel je uitsluitend de muziek aan of uit. Het volume en die keuze worden opgeslagen met **Save & back**. Instellingen uit versies 1 tot en met 8 van het profiel blijven leesbaar. Het nieuwe profiel heeft versie 9.

| Nummer | Duur | Waar je het hoort |
|---|---:|---|
| Iron Dawn | 1 min 36 s | Hoofdmenu en lobby |
| Redline Convoy | 1 min 59 s | Eerste nummer van de wedstrijd |
| Cold Front | 2 min 06 s | Wedstrijd en editor |
| Breach Vector | 1 min 58 s | Wedstrijd |
| Relay Zero | 1 min 59 s | Wedstrijd en editor |

Tijdens een wedstrijd wisselen de vier nummers elkaar in deze volgorde af. De afspeellijst loopt door bij het openen van de tactische kaart, het klassement en de instellingen. Tijdens het kiezen van een klasse, in het pauzemenu, op de kaart, op het klassement en bij de uitslag gaat de muziek zachter. Zodra ARGUS spreekt, zakt het volume tijdelijk verder. Met **Test voice** kun je dit ook in het audiomenu horen.

De nummers staan lokaal in `assets/Annihilation Protocol Sounds/Music/` als stereo Ogg Vorbis op 48 kHz. De speler leest maximaal twee bestanden tegelijk voor een vloeiende overgang. De keuze van de muziek is lokaal en heeft geen invloed op de LAN-simulatie. Als een bestand ontbreekt of niet leesbaar is, zoekt de speler eerst een alternatief in dezelfde afspeellijst.

## Installeren en compileren

### Vereiste 20: 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)

### Portable Windows-release (voor testers)

Testers hebben **geen Qt Creator, compiler, CMake, raylib of internetverbinding** nodig voor singleplayer. Als een volledige portable release beschikbaar is, pak de volledige map uit en start `AnnihilationProtocol.exe`. De portable release is bedoeld voor 64-bit Windows 10/11. Voor LAN moet de speler zo nodig de Windows Firewall-toegang voor het vertrouwde privénetwerk toestaan. Alle spelers gebruiken protocol 72. De executable is niet digitaal ondertekend.

**Release maken (op de ontwikkel-pc, vanuit Windows CMD in de projecthoofdmap):**

```bat
packaging\build_release.cmd
```

Het script configureert een afzonderlijke MinGW Release-build in `build-portable/`, bouwt raylib statisch mee, controleert de 64-bit PE-imports op niet-toegestane DLL-afhankelijkheden en maakt een versiegebonden ZIP in `dist/`. Dit gebeurt alleen als de build en controle slagen. De broncode, buildbestanden en persoonlijke instellingen komen niet in de ZIP. De assets (inclusief de meegeleverde licentieteksten), JSON-kaarten en prefab-objecten, korte speelhandleiding en raylib-licentie zijn inbegrepen. Alle JSON-bestanden in maps/custom/ en maps/objects/ worden meegenomen, behalve LAN-cachebestanden (lan_<hash>.json). Controleer dus vóór verspreiding welke eigen kaarten je deelt. Voor de eerste build kan internet nodig zijn om raylib op te halen.

Het script gebruikt een MinGW x64-kit uit PATH of een enkele standaardkit onder `C:\Qt\Tools\`, en CMake uit PATH of `C:\Qt\Tools\CMake_64\bin`. Bij afwijkende paden of meerdere kits kunnen beide bin-mappen expliciet worden meegegeven:

```bat
packaging\build_release.cmd "C:\Qt\Tools\mingw1310_64\bin" "C:\Qt\Tools\CMake_64\bin"
```

Pas het voorbeeldpad aan je eigen kit aan. Verwijder bij een kitwissel alleen de gegenereerde `build-portable/`-map en voer het script opnieuw uit. `dist/` en buildmappen worden genegeerd door Git. De ZIP kan rechtstreeks aan testers worden gegeven; een installer is niet vereist.

In de portable versie staan assets en de standaardkaarten naast de executable. Bij de start worden ontbrekende meegeleverde kaarten en prefab-objecten naar `%LOCALAPPDATA%\AnnihilationProtocol\maps\custom` en `maps\objects` gekopieerd. Bestaande bestanden worden nooit overschreven; een verwijderde meegeleverde kaart kan bij het volgende opstarten opnieuw worden toegevoegd. Instellingen, eigen kaarten, prefab-objecten en LAN-downloads blijven in de schrijfbare app-data-map bij updates. De ontwikkelbuild blijft de repositorykaarten gebruiken.

**Verificatie voor verspreiding:** test de gegenereerde ZIP op een tweede Windows x64-pc zonder ontwikkelsoftware (ook offline), start vanuit een andere werkmap, laad een kaart en prefab, sla een eigen kaart op, herstart, en test een LAN-match. De importcontrole is geen vervanging van deze native test. Het ZIP-bestand dat de ontwikkel-pc genereert is de speelbare release; de incrementele broncode-update is dat niet.

### Benodigdheden

| Onderdeel | Versie / opmerking |
|---|---|
| C++-compiler | C++17-compatibel; Windows: Desktop MinGW/GCC aanbevolen |
| CMake | 3.20 of nieuwer |
| Qt Creator | Aanbevolen IDE; de game gebruikt **geen Qt-framework** |
| raylib | 5.5; CMake zoekt een bestaande installatie of haalt raylib op via FetchContent |
| Git | Voor het klonen van de repository |
| Internet | Nodig voor de eerste configure indien raylib nog niet geïnstalleerd is |

### Methode 1 — Qt Creator op Windows

1. Installeer Qt Creator met een werkende Desktop MinGW-kit (C++-compiler, CMake en geschikte buildtool). Een bestaande installatie uit de opleiding mag worden gebruikt.
2. Clone de repository of download de volledige repository als ZIP. Pak deze uit in een schrijfbare map. Zorg dat `assets/`, `maps/`, `src/` en `CMakeLists.txt` aanwezig zijn.
3. Open `CMakeLists.txt` als project in Qt Creator. Kies de Desktop MinGW-kit en een nieuwe builddirectory.
4. Configureer het project. CMake haalt raylib 5.5 op als er geen geschikt geïnstalleerd target is gevonden.
5. Bouw het target **AnnihilationProtocol** en start het. Het project heeft één eigen executable-target; de afhankelijkheid raylib kan eigen interne buildtargets toevoegen.

### Methode 2 — Windows CMD

Open CMD met `git`, `cmake`, `g++` en `mingw32-make` in PATH. Controleer indien nodig met `where cmake` en `where g++`.

```bat
git clone https://github.com/winnetrie83/AnnihilationProtocol.git
cd AnnihilationProtocol
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
build\AnnihilationProtocol.exe
```

Als de repository privé is, moet Git eerst toegang tot de repository hebben. Bij een reeds bestaande lokale kopie zijn de eerste twee commando's niet nodig. Gebruik geen andere generator in een reeds geconfigureerde builddirectory; kies een nieuwe directory of verwijder alleen de gegenereerde builddirectory.

### Assets, kaarten en updates

CMake kopieert `assets/` na het bouwen naar de uitvoermap. De ontwikkelbuild kent daarnaast de paden van de bronmap en kaarten. Kaarten worden in een ontwikkelomgeving opgeslagen in `maps/custom/`, herbruikbare objecten in `maps/objects/`; voor verpakte builds wordt zo nodig een schrijfbare app-data-map gebruikt.

Pak de **bronupdate 0.5.3** uit over **0.5.2**, naast `CMakeLists.txt`. Overschrijf uitsluitend de meegeleverde bestanden, laat CMake opnieuw configureren en bouw de game. Alle assets, eigen kaarten, prefabs en instellingen blijven ongemoeid. De bronupdate bevat geen executable. Gebruik 0.5.3 op de host en alle clients. LAN-protocol 72 is vereist. Kaartformaat 20 blijft behouden.

**Kaartselectie:** de lobby slaat in beide richtingen kaarten over die niet geschikt zijn voor een wedstrijd (onder meer minder dan twee teams met elk een HQ, of een onleesbaar bestand). De editor blijft deze kaarten bewaren en kan geldige trainingskaarten openen. De ingebouwde Team template blijft altijd beschikbaar.

**Problemen oplossen:** controleer bij ontbrekende textures of de volledige assetmap aanwezig is; bouw daarna opnieuw. Als FetchContent faalt, controleer internettoegang/GitHub of installeer raylib 5.5 lokaal. Bij linkerfouten controleer de compilerkit en de CMake-cache. Bij Windows LAN-problemen controleer de firewall en hetzelfde protocolnummer op alle computers.

## Een spel starten

1. Vul in het hoofdmenu je commander-naam in (maximaal tien toegelaten tekens).
2. Kies **Host LAN / Singleplayer - Game**. Selecteer een geldige kaart. Een competitieve kaart heeft minstens twee verschillende teams met een HQ, maximaal vier teams.
3. Voor lokaal spelen: activeer Singleplayer en voeg AI-spelers toe. Voor LAN: laat Singleplayer uitgeschakeld; andere spelers kiezen Join LAN Game.
4. Kies teamkleuren, AI-profielen, AI-moeilijkheid per bot en beschikbare/gesloten slots. De host kan startgrondstoffen, fog of war en willekeurige of handmatige spawnverdeling kiezen.
5. Clients installeren indien nodig de kaart via de Download Map-functie. Een checksum controleert de kaartinhoud. Alle teams moeten vertegenwoordigd zijn; spelers moeten klaar zijn voordat de match start.
6. Kies bij deployment een infanterierol en, indien toegestaan en betaalbaar, een tank. Eenheden verschijnen nabij een veilig, vriendelijk HQ.
7. Verzamel grondstoffen, verover bouwplatformen, bouw ondersteunende gebouwen en schakel het vijandelijke team uit.

### LAN-verbinding

| Protocol | Poort | Functie |
|---|---:|---|
| TCP | 27643 | Lobby, kaarttransfer, chat en wedstrijdcommando's |
| UDP | 27644 | Automatische hostdetectie op het lokale netwerk |

Gebruik hetzelfde vertrouwde lokale IPv4-netwerk en dezelfde gameversie. Sta de poorten of applicatie toe in Windows Firewall voor het privénetwerk. Bij geblokkeerde UDP-broadcast kan de client rechtstreeks verbinden via het IPv4-adres van de host (`ipconfig` in CMD). Voor een test op één pc kan `127.0.0.1` gebruikt worden.

De host ordent de commando's en bepaalt de vaste simulatieticks; clients voeren dezelfde commando's uit. Dit is een trusted-LAN lockstepmodel, geen aparte dedicated server of internetbestendig anti-cheatsysteem. Er is geen late join. Bij een korte TCP-onderbreking pauzeert de host de wedstrijd zodra een ontbrekende deelnemer gedetecteerd is. De oorspronkelijke client probeert maximaal 25 seconden opnieuw te verbinden met een sessietoken. Maximaal 240 gemiste simulatieticks worden herhaald; de host vergelijkt daarna opnieuw de digest. Een herstart van de clientapp, hostverlies of een te grote achterstand kan niet hersteld worden.

## Bediening

Standaardbindingen uit [`src/settings/game_settings.hpp`](src/settings/game_settings.hpp). De meeste toetsen zijn aanpasbaar via Settings; toetsen kunnen verschillen naargelang de toetsenbordindeling. Niet iedere actie is in elke spelmodus of voor elke eenheid toegestaan.

| Toets / actie | Functie |
|---|---|
| W / A / S / D | Infanterie bewegen; tank vooruit/achteruit en chassis draaien |
| Muis | Richten |
| Linkermuisknop | Vuren of geldig UI-/gebouwcommando |
| Rechtermuisknop | Gebouwinspectie/selectie |
| E | Interactie / geschikt voertuig betreden of verlaten |
| R | Herladen of aanvullen bij het HQ, ook als voorraad nog niet leeg is. Heeft geen invloed op de hitte van de Microwave Tank. |
| Q / B | Sentry gun / mijn plaatsen indien beschikbaar |
| 1 / 2 | Hoofdwapen of secundaire koepel / repairmodus |
| Left Shift | Sprinten te voet |
| H | Fragmentatiegranaat (Assault), rookgranaat (Engineer) of C4 plaatsen (Phantom) |
| C / V | Teambevel kiezen / verzenden op cursorpositie |
| M | Tactische kaart (radar vereist in competitieve match) |
| P | Testpassagier (waar toegestaan) |
| Pijltjestoetsen | Richten secundaire koepel in lokale passagierstest |
| Rechter Ctrl / Shift | Passagier vuren / herladen in lokale test |
| F3 | Scoreboard |
| F5 | Deploymentmenu (onder HQ-voorwaarden) |
| Muiswiel | Camera in-/uitzoomen |
| Esc | Menu / terug; lokale match kan pauzeren |
| F11 | Volledig scherm |
| F2 / F4 | Training reset / team wisselen (test) |
| G / F6 / F7 / F8 / F10 / F12 | Grid, colliders, entiteit-ID's, spatial grid, debug overlay, fog-test |

## Map editor

Open Map Editor vanuit het hoofdmenu. Gebruik de assetbibliotheek en de rechter inspector om het speelveld te ontwerpen. De editor en het spel delen dezelfde kaartgegevens en assets.

| Mogelijkheid | Werkwijze |
|---|---|
| Terrein en objecten | Schilder tegels; plaats props, eenheden en gebouwen met een transparante preview |
| Selectie | Klik; Ctrl+klik voor meervoudige selectie; Shift+slepen of slepen vanaf lege grond voor rechthoekselectie |
| Verplaatsen | Sleep de selectie; schakel Object Snap uit voor vrije objectplaatsing |
| Eigenschappen | Inspector: grootte, rotatie, team, toepasselijke collision/control, link groups en prefabinstellingen |
| Verwijderen | Delete of rechtermuisknop; de terreinlaag blijft afzonderlijk bewerkbaar |
| Kopiëren | Ctrl+C / Ctrl+V voor objecten, multiselecties, terrein en complete prefabgroepen; Ctrl+D om een kopie klaar te zetten |
| Rotatie | R of Inspector: 90°; groepsrotatie rond gezamenlijk draaipunt |
| Lagen | Inspector: actieve tekenlaag, laag hoger/lager, verbergen en vergrendelen; opacity per object |
| Geschiedenis | Ctrl+Z / Ctrl+Y voor undo/redo, begrensd geheugen (30 snapshots en 64 MiB per stapel) |
| Grid | 64/32 px weergave en snap; terrein blijft op 64 px tegelgrid |
| BarrierBlocks | Aparte barrierlaag: rasterblokken van 8/16/32/64 px; klik/sleep, rechtswissen; exacte samenvoeging |
| Object Creator | Ontwerp met echte selecteerbare lagen; sla op en stempel via Custom in kaarten |
| Opslaan en testen | Save/Load, Playtest of Match; controleer HQ's en teamconfiguratie |

Kaartafmetingen liggen tussen 8 en 128 tegels per as. Objecten en volledige prefabs kunnen op dezelfde plaats staan. De kaart ondersteunt maximaal 16 objectankers per fysieke 64px-cel, onafhankelijk van de tekenvolgorde. Bij het plaatsen van een prefab behouden de onderdelen hun onderlinge tekenvolgorde en komt de nieuwe instantie boven eerder geplaatste instanties. Collision is geen plaatsingsverbod in de editor.

### Object Creator — lagen

De creator begint met vier lagen, met maximaal 64 logische lagen per object. Selecteer een laag in de rechterzijbalk; alleen die laag is bewerkbaar. Tiles worden daar als aparte sprites geplaatst, niet als vervanging van de kaartondergrond. Props mogen eroverheen liggen. Je kunt lagen toevoegen, omhoog/omlaag verplaatsen, verwijderen (undoable), tijdelijk verbergen en vergrendelen.

| Laagtype | Gameplay |
|---|---|
| Floor (Ground) | Expliciete vloerlaag onder de spelers; geen collision |
| Solid | Normale sprite-alpha-collision, zoals gewone blokkerende scenery |
| Walk under | Niet-solid; altijd boven de spelers; optionele transparantie wanneer een bevriend levend unit onder een onderdeel staat |
| Interactive | Individuele collision en lootinstellingen per voorwerp; geen gedeelde visuele eigenschappen |

Solid uitschakelen maakt een laag automatisch Walk under; kies desgewenst expliciet Floor voor een vloer die onder spelers getekend wordt. Layer opacity geldt voor de volledige laag. Bij Walk under maakt Fade under friendly units de volledige laag van die ene prefabinstantie tijdelijk 45% zichtbaar (vermenigvuldigd met de ingestelde opacity). Andere instanties blijven ongewijzigd. Functionele HQ's, gebouwen en gevechtseenheden behouden hun bestaande gameplayregels. De bestaande zicht- en camouflagebehandeling blijft behouden.

### Assetbibliotheek en daken

- Kies Tiles/Props/Units/Bases/Custom en vervolgens een categorie in de keuzelijst. Zoek op naam, categorie of originele bestandsnaam. De originele genummerde shooter-tiles zijn per type ingedeeld aan de hand van de tilesheet in de repository, met behoud van hun vaste kaart-ID's.
- Klik op + of * in een miniatuur om een asset te markeren of te verwijderen uit Favorites. Favorieten blijven opgeslagen in het lokale instellingenpad; Recently used bewaart de laatste 80 gekozen assets tijdens de editorsessie. Custom prefabs hebben een zoekbare namenlijst (geen thumbnails of favorieten).
- In de creator: kies Tiles > Roofs en schilder de gewenste dakdelen. De editor kiest of maakt een niet-vergrendelde Walk under-laag. Er zijn 45 transparante PNG-tiles: terracotta, leisteen, staal en plat dak, met passende middenstukken, randen, hoeken en nokstukken.
- Voor een los dakdeel in de map editor: kies Roofs in Tiles of Props; het wordt geplaatst als een niet-solid overheadobject, niet als vervanging van de grondtegel.

### Lootkisten in gebouwen

1. Open Object Creator. Gebruik Props > Loot crates en kies een houten of metalen kist. De editor selecteert een Interactive-laag of maakt er een aan. Zet het dak desgewenst tijdelijk uit via Hide layer.
2. Stel in de inspector in: loot aan/uit, Break by shooting, Open with interact of Open or shoot; Credits, Metal, Electronics of Oil; een vast bedrag of minimum/maximum; optionele respawn (15/30/60/120/300/600 seconden); individuele collision en explosies bij kapotschieten. Wijzigingen aan een geplaatste kist gelden voor die kist, ook bij het plaatsen van de prefab in een map via Edit individual parts.
3. Sla het gebouw op en plaats het via Custom. Iedere prefabinstantie bevat zijn eigen kisten. Kisten zijn onafhankelijk van de vernietigingslinks van andere onderdelen; standaard leveren nieuw geplaatste kisten 20 credits op, met zowel interactie als kapotschieten en zonder respawn.
4. Tijdens het spel: ga te voet naar een kist die geopend kan worden, gebruik de ingestelde Interact-toets (standaard E). De inhoud gaat rechtstreeks naar de teamvoorraad. Een gewone kapotgeschoten kist spat uiteen en laat de inhoud als salvage achter. Bij een explosieve kist die wordt kapotgeschoten, gaat de volledige inhoud verloren. Muren en barrier-blokken blokkeren interactie. Een respawnende solid kist wacht zo nodig totdat de plaats vrij is. Een exploderende kist ontploft alleen bij vernietiging, niet wanneer deze veilig geopend wordt.

Reguliere kaarten en objecten uit oudere versies behouden hun vorige instellingen. Lootrollen en respawn worden deterministisch verwerkt in de bestaande LAN-lockstep.

### Barrier layer

Kies Barrier layer in de creator of map editor. Kies de vaste blokgrootte (8, 16, 32 of 64 wereldpixels), plaats blokjes met links en verwijder met rechts. Slepen plaatst alleen rasteruitgelijnde blokjes. Bij het loslaten worden aangrenzende en overlappende blokken per prefab samengevoegd tot een exacte verzameling niet-overlappende rechthoeken. Dat is één logische collisionlaag, geen grote rechthoek die gaten of deuren dichtmaakt. Barrières worden alleen in de editor getoond; ze blokkeren beweging en projectielen in de game.

**Ingangen markeren:** selecteer in Props de categorie Entrances. Plaats de Entrance Marker op de rand van het dak (eventueel vrij plaatsen in plaats van grid snap) en draai de pijl naar binnen. Deze marker ligt altijd boven het dak, is niet solid en wordt met het custom object opgeslagen, verplaatst en geroteerd. De marker opent zelf geen muur: laat bij het tekenen van de barrier grid een echte doorgang vrij.

**Loot tijdens het spel:** een kapotgeschoten houten of metalen crate spat uiteen in korte materiaalspecifieke effecten en verdwijnt volledig. Handmatig openen toont een korte lid-animatie en levert de volledige ingestelde buit op, ook bij een explosieve kist. Gewone beschoten kisten laten salvage achter; exploderende kisten leveren geen grondstoffen of pickups. De bestaande respawn blijft gelden. Een crate zonder respawn blijft weg, een solid crate respawnt zodra de plek vrij is.

**Verdedigingsinstallaties:** een engineer op de grond kan met Interact een nabije, zichtbare friendly sentry ontmantelen voor 12 Metal en 5 Electronics. De sentry verdwijnt zonder kill of explosie en kan maar één keer worden gerecycleerd. Een vrijwillige klassewijziging aan het HQ vult de eenmaal gebruikte sentry-kit niet opnieuw aan; bij een daadwerkelijke respawn komt de kit terug.

**Destructie:** alle vier soorten barrels verdwijnen bij vernietiging en krijgen materiaalspecifieke gekleurde metaalfragmenten. Ingestelde explosies, schade en salvage blijven gelden. Tanks krijgen een visuele explosie die groeit met de voertuiggrootte; delen van de bestaande body-, turret- en barreltextures vliegen uiteen, branden en roken tijdelijk en lossen na 17–21,5 seconden op. Fragmenten zijn alleen grafisch en blokkeren geen doorgangen. Er is geen extra explosieschade toegevoegd. Crewleden (driver en Mammoth-passenger) overleven de vernietiging, verliezen 75% van hun actuele infanterie-HP (minimaal 1 HP over) en worden uitgeworpen. Ze bewegen kort door de kracht van de explosie; botsingen stoppen deze beweging. De nooduitstap gebeurt na de schade van dezelfde simulatietick, zodat diezelfde explosie niet nog eens schade aan de uitgeworpen crew veroorzaakt. Daarna zijn ze weer normaal kwetsbaar.

**Overlijden en respawn:** wie nog geen klasse gekozen heeft, is niet op het slagveld aanwezig. Bij een echte dood verschijnt ongeveer 2,5 seconden YOU DIED; daarna start de bestaande drie seconden respawntijd, met de bestaande energiebonus. De wedstrijd loopt door. Soldaten krijgen gestileerde bloedspetters, bij zware explosies soms verspreide uitrustingsdeeltjes; robots vonken en voertuigen gebruiken tijdelijke brandende wrakstukken. Fog of War en zichtberekening blijven ongewijzigd.

Custom objects hebben een prefab-ID; ze kunnen als groep verplaatst, gekopieerd, geroteerd, geschaald en verwijderd worden. Edit individual parts blijft beschikbaar in de map editor. Destruction links werken onafhankelijk. Kaartformaat 20 bewaart de lootinstellingen en de laaginstellingen (ook lege lagen), de individuele onderdelen en de samengevoegde barrières. Bestaande objectbestanden worden bij het openen in de creator of de Custom-bibliotheek omgezet naar afzonderlijke onderdelen. Oude geplaatste prefabtegels worden bij het laden in de editor waar plaats beschikbaar is omgezet; oude kaarten zonder opgeslagen ondergrond vallen terug op gras. Een volledig bezette legacy-cel blijft ongewijzigd. Bewaar belangrijke kaarten onder een afzonderlijke naam voordat je ze migreert. De bestaande assets blijven ongewijzigd.


## Technische architectuur

### Verantwoordelijkheden

| Namespace / onderdeel | Verantwoordelijkheid |
|---|---|
| `AnnihilationProtocol` | `GameApplication`, applicatielevensduur, hoofdlus en vectormath |
| `Battlefield` | `World`, kaart, entiteittoestand, gevechten, gebouwen, deployment, AI |
| `Entities` / `Players` | Stabiele IDs, centrale registry, player roster, spelerstatus en matchstatistieken |
| `Vehicles` / `Weapons` | Tankhiërarchie, turretbemanning, munitie en projectielen |
| `Economy` | Teamvoorraden en gevalideerde grondstoffentransacties |
| `Physics` | Colliders, alpha-maskers, quadtree en spatial grid |
| `Engine` | Vaste tijdstap (60 Hz), simulatiewijzigingen en metrics |
| `Network` | UDP-discovery, TCP, lobby, kaarttransfer en lockstep |
| `MapEditor` | Kaartbewerking, prefabs, selectie en undo/redo |
| `Rendering` / `Resources` | Textures, render queue, particles, fog overlay en audio-resourcebeheer |
| `UI` / `Settings` | Menu's, HUD, lobby, tactical intel, invoer en instellingen |

### Uitvoeringsstroom

`main()` maakt een `GameApplication` en roept `execute()` aan. Deze initialiseert raylib en audio, start de applicatielus via `run()` en sluit de apparaten na afloop. De lokale objecten in `run()` beheren hun resources en worden vernietigd voordat de apparaten worden afgesloten.

`World` bezit twee kaarten (actuele en oorspronkelijke kaart), de centrale `Registry`, `Roster`, het spatial grid, projectielen, mijnen, events en teamvoorraden. Spelers verwijzen naar hun soldaat of voertuig via entiteit-ID's, niet via aparte gekopieerde tankobjecten. De registry bezit de feitelijke `CombatUnit`-toestand. `Vehicles::model()` kiest een concrete stateless tankklasse en geeft een `const Tank&` terug. De virtuele `stats()` levert de eigenschappen die bij het concrete tanktype horen. Dit is dynamisch polymorfisme.

In singleplayer stuurt de applicatie de simulatie aan; in LAN ordent `Network::Lan` de frames en voert de host de AI-planning uit. Rendering, geluid en UI gebruiken de simulatie-output; zij vormen geen onafhankelijke autoriteit voor gezondheid, schade of resourcebetalingen. `TextureCache` en `AudioCache` beheren de levensduur van resources. Een `Discovery` of `Tcp` bezit een socket en mag niet gekopieerd worden. `MaskCatalog` bewaart gedeelde, onveranderlijke sprite-maskers; `World` leent een verwijzing naar deze catalogus.

## UML-klassendiagram

### Vereiste 1: 1. UML diagram of the entire planned project

Het overkoepelende UML-klassendiagram uit een eerdere versie behandelt de projectarchitectuur: applicatie, wereld, map editor, spelers/entiteiten, zes tanks, wapens, economie, physics, netwerken, AI, rendering/audio, UI en settings. Het toont 76 echte UML-elementen (klassen, structs en enkele enumeraties) en 110 relaties, met de voornaamste attributen en methodes. Niet elke interne hulpfunctie, private implementatiestruct of cataloguswaarde staat in het diagram: die zijn in de broncode terug te vinden. Toekomstige uitbreidingen zonder bestaande klasse zijn afzonderlijk beschreven bij de planning en worden niet als reeds geïmplementeerde klassen voorgesteld.

![UML-klassendiagram Annihilation Protocol](uml/AnnihilationProtocol.png)

- [UML Studio JSON — bewerkbaar klassendiagram](uml/AnnihilationProtocol.json)
- [UML-afbeelding op volledige grootte](uml/AnnihilationProtocol.png)

**Controle voor v0.5.3** — Vergelijk het bestaande diagram met de huidige code voor AI, netwerk, kaartlagen en wedstrijdrapporten. Werk de JSON bij in [UML Studio](https://winnetrie.be/techlab/uml_studio.php) en exporteer daarna de bijbehorende PNG. De volledigheid is nog niet bevestigd.

**UML-notatie:** `+` is public, `-` is private. Een lege driehoek wijst naar de basisklasse; de gevulde ruit staat bij het bezittende geheel; een lege ruit stelt gedeeld bezit voor; een gewone lijn is een structurele associatie; een gestippelde pijl stelt afhankelijkheid voor. Multipliciteiten tonen hoeveel onderdelen bij een relatie horen. `GameApplication` gebruikt voornamelijk lokale objecten in `run()`; daarom zijn deze als dependencies weergegeven, niet als fictieve membervariabelen. De C++ structs verschijnen als UML-klassen met publieke attributen. Namespaces maken de concrete typen makkelijk vindbaar. Lange types kunnen in de editor visueel worden afgekapt; de volledige tekst blijft in de JSON beschikbaar. `RenderQueue` is een lokale helper van de vrije renderfunctie `drawWorld()`; zijn eigen onderdeel staat los van de directe klasse-relaties.

## Projectstructuur

```text
AnnihilationProtocol/
├── CMakeLists.txt          # Eén eigen executable-target; raylib dependency
├── README.md               # Dit document
├── CHANGELOG.md            # Versiegeschiedenis
├── assets/                 # Sprites, UI, geluiden, fonts en licenties
├── maps/
│   ├── custom/             # Speelkaarten
│   └── objects/            # Herbruikbare objecten/prefabs
├── tests/               # Reproduceerbare headless regressies
├── uml/
│   ├── AnnihilationProtocol.json
│   └── AnnihilationProtocol.png  # Bestaande UML-export
└── src/
    ├── main.cpp
    ├── application/        # GameApplication
    ├── common/             # Gedeelde math
    ├── economy/            # Grondstoffen
    ├── editor/             # Map editor
    ├── engine/             # Fixed step en events
    ├── entities/           # Entiteit-ID's en registry
    ├── infantry/           # Klassen en rollen
    ├── map/                # MapData, MapFile, catalogus en prefabs
    ├── network/            # TCP, UDP, LAN
    ├── physics/            # Collisions, masks, grid
    ├── players/            # Roster, deployment, state
    ├── rendering/          # Grafische weergave
    ├── resources/          # Audio- en texturebeheer
    ├── settings/           # Instellingen en keyboard layout
    ├── tanks/              # Abstracte en concrete tankmodellen
    ├── ui/                 # Menu's, HUD en tactische kaart
    ├── weapons/            # Munitie en projectielen
    └── world/              # Simulatie, AI en gebouwen
```

## Beoordelingsvereisten

De officiële Engelse beschrijvingen worden behouden zodat de docent de vereisten makkelijk kan terugvinden. Gebruik **Ctrl+Shift+F** in Qt Creator om het volledige project te doorzoeken; zoek bijvoorbeeld letterlijk op `Vereiste 5:`. Gebruik Ctrl+F voor het huidige bestand of deze README. De groen gemarkeerde vereisten 1, 20, 54 en 55 horen in de README; voor de rode vereisten 10–12 en 14–19 is geen broncodemarker vereist. De overige punten moeten bij de relevante implementatie aangetoond worden.

### Controle van v0.5.3 op 2 januari 2027

**42 aanwezig, 12 deels en 6 open.** Aanwezig betekent dat een concreet voorbeeld is gevonden. Deels vraagt bijkomend bewijs, een correctie of interpretatie door de docent. Open betekent dat het gevraagde bewijs ontbreekt. De aantallen vormen geen cijfer. De opgave kent verschillende gewichten toe.

Van de 47 vereisten die in de code horen, hebben 42 een vindplaats met uitleg, inclusief gedeeltelijke voorbeelden. Voor 41, 51, 52, 57 en 59 ontbreekt een overtuigend voorbeeld. De bronlinks verwijzen naar de regels van deze versie. Gebruik de zoekterm als de code later verschuift.

Werk eerst de UML bij. Controleer daarna de build op een schone pc en test met twee LAN-spelers. Vraag voor 26, 41, 42 en 57 welke interpretatie geldt voordat je de implementatie wijzigt. Behoud veilig geheugenbeheer.

### Basisvereisten (1–10)

| Zoekterm | Officiële omschrijving | Status | Bewijs / locatie |
|---|---|---|---|
| Vereiste 1: | 1. UML diagram of the entire planned project | Deels | JSON en PNG staan op GitHub. Controleer het diagram tegen de huidige klassen en relaties. |
| Vereiste 2: | 2. useful and correct abstraction (explain why) | Aanwezig | [`game_application.hpp`](src/application/game_application.hpp) – execute verbergt lifecycle en hoofdlus |
| Vereiste 3: | 3. useful and correct encapsulation (explain why) | Aanwezig | [`world.hpp`](src/world/world.hpp) – private simulatiestatus, const views en commando's; ook `ammunition.hpp` |
| Vereiste 4: | 4. useful and correct inheritance (explain why) | Aanwezig | [`medium_tank.hpp`](src/tanks/medium_tank.hpp) en de vijf andere tankheaders – erfenis van Tank |
| Vereiste 5: | 5. useful and correct polymorphism (explain why) | Aanwezig | [`tank.cpp`](src/tanks/tank.cpp) – concrete tank via const Tank& en virtuele stats() |
| Vereiste 6: | 6. useful and correct object composition (explain why) | Aanwezig | [`world.hpp`](src/world/world.hpp) – World bezit Registry, Roster, SpatialGrid en kaart |
| Vereiste 7: | 7. useful and correct base class | Aanwezig | [`tank.hpp`](src/tanks/tank.hpp) – gedeelde tankbewegingslogica |
| Vereiste 8: | 8. useful and correct abstract base class | Aanwezig | [`tank.hpp`](src/tanks/tank.hpp) – pure virtuele stats() en type() |
| Vereiste 9: | 9. useful and correct virtual function | Aanwezig | [`tank.hpp`](src/tanks/tank.hpp) – stats(), type(), virtuele destructor; override in tankheaders |
| Vereiste 10: | 10. no mistake in object-oriented programming | Deels | Gerichte OOP-review; Discovery is niet-kopieerbaar gemaakt in `tcp.hpp`. Volledige foutloosheid niet bewezen |

### Aanvullende vereisten (11–60)

| Zoekterm | Officiële omschrijving | Status | Bewijs / locatie |
|---|---|---|---|
| Vereiste 11: | 11. clean main (i.e. nothing in the main that should be in a class) | Aanwezig | `src/main.cpp` |
| Vereiste 12: | 12. no globals, but statics if needed | Aanwezig | De teamkleuren zijn een private statische tabel met validatie. De gedeelde fonthandle is lokaal statisch en wordt gewist wanneer Skin sluit. [team_color.hpp](src/tanks/team_color.hpp#L13) · [ui_skin.cpp](src/ui/ui_skin.cpp#L7) |
| Vereiste 13: | 13. correct protections (for header files) | Aanwezig | Alle gecontroleerde .hpp-bestanden gebruiken #pragma once. Zie bijvoorbeeld [tank.hpp](src/tanks/tank.hpp#L1). |
| Vereiste 14: | 14. maintainability by clean uniform code style and good function naming and/or comments everywhere | Deels | De testvolgorde, movePrefab en twee editorblokken zijn verduidelijkt. Andere compacte functies zoals de LAN-berichtverwerking vragen nog een leesbaarheidscontrole.  |
| Vereiste 15: | 15. separate header files | Aanwezig | `src/` en CMake-bronnenlijst |
| Vereiste 16: | 16. one complete project that compiles and does not crash | Deels | De Linux-regressies slagen. Verifieer een schone Windows-build met alle assets en test opstarten, spelen en afsluiten. |
| Vereiste 17: | 17. fully working project | Deels | Test ook interactief de mapkeuze, editor, bediening, audio en een LAN-wedstrijd op twee computers. |
| Vereiste 18: | 18. sufficient git commits (+/- weekly) | Deels | De [historiek](https://github.com/winnetrie83/AnnihilationProtocol/commits/main/) bevat 48 gevonden commits met een onderbreking van 9 tot 31 december 2026. Wekelijkse regelmaat blijft onzeker. |
| Vereiste 19: | 19. correct files on git | Deels | Controleer de inhoud van een verse clone, inclusief vereiste assets, testbestanden en uitsluiting van buildbestanden. De gecontroleerde main vermeldde nog 0.5.0. |
| Vereiste 20: | 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC) | Deels | Volg de buildhandleiding hierboven op een schone pc en noteer compiler, CMake-versie en resultaat. |
| Vereiste 21: | 21. at least 2 default constructors | Aanwezig | World() maakt de trainingswereld aan en MapData() gebruikt standaardafmetingen. [map_data.hpp](src/map/map_data.hpp#L146) · [world.hpp](src/world/world.hpp#L57) |
| Vereiste 22: | 22. at least 2 parameterized constructors | Aanwezig | `map_data.hpp`, `map_file.hpp` [map_data.hpp](src/map/map_data.hpp#L149) · [map_file.hpp](src/map/map_file.hpp#L10) |
| Vereiste 23: | 23. at least 2 copy constructors | Aanwezig | MapData en Registry declareren elk een kopieconstructor met = default. Hun vectoren worden onafhankelijk gekopieerd. checkCppOwnership controleert beide kopieën en de ID-grenzen. [entity_registry.hpp](src/entities/entity_registry.hpp#L14) · [map_data.hpp](src/map/map_data.hpp#L196) |
| Vereiste 24: | 24. at least 2 destructors | Aanwezig | `texture_cache.hpp`, `audio_cache.hpp` [audio_cache.hpp](src/resources/audio_cache.hpp#L11) · [texture_cache.hpp](src/resources/texture_cache.hpp#L12) |
| Vereiste 25: | 25. member initialization in constructors (the stuff behind a colon) | Aanwezig | `world.cpp` [world.cpp](src/world/world.cpp#L27) |
| Vereiste 26: | 26. constructor forwarding | Deels | MapData() delegeert aan MapData(int, int). Laat bevestigen of deze vorm van delegatie volstaat voor forwarding. [map_data.cpp](src/map/map_data.cpp#L22) |
| Vereiste 27: | 27. useful proven (dynamic) polymorphism | Aanwezig | `tank.cpp` – model() / stats() [tank.cpp](src/tanks/tank.cpp#L16) |
| Vereiste 28: | 28. useful usage of "this" (if the code does not work without it) | Aanwezig | movePrefab gebruikt *this voor de volledige kaart en neemt de kopie pas over na alle controles. [prefab.cpp](src/map/prefab.cpp#L143) |
| Vereiste 29: | 29. useful member function | Aanwezig | `game_application.cpp`, `spatial_audio.hpp` [game_application.cpp](src/application/game_application.cpp#L466) · [spatial_audio.hpp](src/resources/spatial_audio.hpp#L93) · [combat_units.cpp](src/world/combat_units.cpp#L88) · [object_damage.cpp](src/world/object_damage.cpp#L18) · [repair.cpp](src/world/repair.cpp#L6) |
| Vereiste 30: | 30. default values in function definition | Aanwezig | sprite gebruikt standaard hoek 0 en tint WHITE. [world_renderer.cpp](src/rendering/world_renderer.cpp#L16) · [combat_balance.hpp](src/world/combat_balance.hpp#L19) |
| Vereiste 31: | 31. useful member variabel | Aanwezig | `entity_registry.hpp` – next [entity_registry.hpp](src/entities/entity_registry.hpp#L7) |
| Vereiste 32: | 32. useful getters and setters for member variables | Aanwezig | `map_data.hpp` [map_data.hpp](src/map/map_data.hpp#L203) · [world.hpp](src/world/world.hpp#L139) |
| Vereiste 33: | 33. correct usage of inline function | Aanwezig | `common/math.hpp` [math.hpp](src/common/math.hpp#L9) |
| Vereiste 34: | 34. useful template function or class | Aanwezig | `fixed_step.hpp`, `spatial_grid.hpp` [fixed_step.hpp](src/engine/fixed_step.hpp#L8) |
| Vereiste 35: | 35. useful friend function or class | Aanwezig | PreviewPalette heeft toegang tot de private kleurentabel voor het bewaren en herstellen van de vorige indeling, ook bij een uitzondering. [team_color.hpp](src/tanks/team_color.hpp#L31) |
| Vereiste 36: | 36. everything in one or more self-made useful namespace(s) | Aanwezig | `world.hpp` en andere eigen namespaces [world.hpp](src/world/world.hpp#L53) |
| Vereiste 37: | 37. 2 useful unsigned chars or other better usage of memory efficient type | Aanwezig | `map_data.hpp` – compacte enumtypes; `team_color.hpp` [map_data.hpp](src/map/map_data.hpp#L14) · [team_color.hpp](src/tanks/team_color.hpp#L7) |
| Vereiste 38: | 38. at least 4 useful const references for variables | Aanwezig | s in Tank::step en cell, viewer, c in drawWorld. [world_renderer.cpp](src/rendering/world_renderer.cpp#L110) · [tank.cpp](src/tanks/tank.cpp#L39) |
| Vereiste 39: | 39. at least 4 useful const references for functions | Aanwezig | world in Tank::step en world, assets, debug in drawWorld. [world_renderer.cpp](src/rendering/world_renderer.cpp#L87) · [tank.cpp](src/tanks/tank.cpp#L36) |
| Vereiste 40: | 40. 2 useful and correct smart pointers | Aanwezig | Exclusief bezit van Mixer via unique_ptr en gedeeld bezit van SpriteMask via shared_ptr. [game_assets.cpp](src/rendering/game_assets.cpp#L147) · [battlefield_loops.cpp](src/resources/battlefield_loops.cpp#L308) |
| Vereiste 41: | 41. dynamic memory allocation (new) | Open | make_unique en make_shared reserveren dynamisch geheugen. Expliciete new ontbreekt. Vraag of de moderne vorm meetelt. |
| Vereiste 42: | 42. dynamic memory removing (delete or kill children) | Deels | De destructor van BattlefieldLoops ruimt de Mixer automatisch op. Expliciete delete ontbreekt. Vraag of RAII volstaat. [battlefield_loops.cpp](src/resources/battlefield_loops.cpp#L313) |
| Vereiste 43: | 43. 2 useful (modern) call-by-references | Aanwezig | settingsMenu wijzigt zowel settings als state via referenties. [menus.cpp](src/ui/menus.cpp#L27) |
| Vereiste 44: | 44. useful string class usage (c++ functionality) | Aanwezig | `game_assets.cpp` [game_assets.cpp](src/rendering/game_assets.cpp#L25) |
| Vereiste 45: | 45. useful container class | Aanwezig | `entity_registry.hpp`, `editor_history.cpp` [editor_history.cpp](src/editor/editor_history.cpp#L3) · [entity_registry.hpp](src/entities/entity_registry.hpp#L9) · [commander_ai.cpp](src/world/commander_ai.cpp#L31) |
| Vereiste 46: | 46. useful usage of nullptr | Aanwezig | `player_interaction.cpp` [player_interaction.cpp](src/world/player_interaction.cpp#L11) |
| Vereiste 47: | 47. useful usage of (modern) file-I/O | Aanwezig | `map_file.cpp` [map_file.cpp](src/map/map_file.cpp#L23) |
| Vereiste 48: | 48. useful exception handling | Aanwezig | Fouten bij het laden van assets worden gelogd. Fouten van de kaartzoeker worden via future::get doorgegeven aan de lobby. [game_application.cpp](src/application/game_application.cpp#L468) · [lan_lobby.cpp](src/ui/lan_lobby.cpp#L42) |
| Vereiste 49: | 49. useful usage of a lambda function | Aanwezig | `world.cpp`, `game_application.cpp` [combat_units.cpp](src/world/combat_units.cpp#L122) · [world.cpp](src/world/world.cpp#L489) |
| Vereiste 50: | 50. useful usage of threads | Aanwezig | MatchMapSearch gebruikt std::launch::async voor het lezen en valideren van kaarten. De hoofdthread controleert zonder wachten of het resultaat klaar is. Annuleren wacht op het laatste bestand voor de stopvlag wordt hergebruikt. [match_map_selection.hpp](src/map/match_map_selection.hpp#L45) |
| Vereiste 51: | 51. useful Qt class (self made) | Open | raylib-game; Qt Creator is alleen IDE |
| Vereiste 52: | 52. useful usage of signals/slots | Open | Niet aangetoond; engine-events zijn geen Qt-signals/slots |
| Vereiste 53: | 53. test-driven development (= written test plan or unit tests) | Aanwezig | Voer bash tests/run_headless.sh of tests/run_headless.cmd uit. De tests controleren ook kopieën, kleuren en het sluiten van de kaartzoeker. [headless_regression.cpp](tests/headless_regression.cpp#L270) · [headless_regression.cpp](tests/headless_regression.cpp#L787) · [headless_regression.cpp](tests/headless_regression.cpp#L1807) |
| Vereiste 54: | 54. solve bug ticket (with pull request or commit message issue link and issue branch) | Open | Zie de bewijsstukken hieronder. |
| Vereiste 55: | 55. report a bug ticket on another project | Open | Zie de bewijsstukken hieronder. |
| Vereiste 56: | 56. meaningful usage of a GUI (not just a screen that shows some text and a textfield) | Aanwezig | Het hoofdmenu verwerkt tekstinvoer en muisklikken en geeft de gekozen actie door. [menus.cpp](src/ui/menus.cpp#L9) |
| Vereiste 57: | 57. usage of OpenGL or other 3D engine | Deels | De 2D-weergave gebruikt raylib. Rechtstreeks gebruik van OpenGL of een 3D-engine is niet aangetoond. |
| Vereiste 58: | 58. useful (non trivial) usage of an external library (not Qt) | Aanwezig | raylib, rendering, invoer, audio [world_renderer.cpp](src/rendering/world_renderer.cpp#L85) |
| Vereiste 59: | 59. project that communicates (e.g. UART, BT) with hardware | Open | Niet aangetoond |
| Vereiste 60: | 60. a nice extra that you think that should deserve grading (stuff you put time in and is not rewarded by an item above) | Deels | De editor verplaatst een volledig gebouw met terrein en botsingsgrenzen in één bewerking. Test ook een ongeldige bestemming. De docent beoordeelt de meerwaarde los van de GUI. [prefab.cpp](src/map/prefab.cpp#L135) |

### Vereiste 54: 54. solve bug ticket (with pull request or commit message issue link and issue branch)

Nog geen gekoppelde issue met bijbehorende branch en commit of pull request. Documenteer hier de links na een echte bugfix.

### Vereiste 55: 55. report a bug ticket on another project

Voeg hier een link toe naar een eigen reproduceerbare bugmelding bij een ander project.

## Tests en beperkingen

Voor 0.5.3 zijn 53 headless controles uitgevoerd onder Linux. Het [testplan](tests/README.md) beschrijft de regressies voor de Phantom, lokaal netwerk, singleplayer en de prestatiemeting. Grafische controles op Windows en tests met twee fysieke computers blijven nodig.

Onder Linux zijn voor 0.5.2 alle 48 headless controles geslaagd. De nieuwe gevallen controleren onder meer de levensduur van een zoekopdracht, kopieën en het herstel van teamkleuren. Zie [het testplan](tests/README.md) voor de aanvullende Windows- en LAN-controles op twee pc’s.

Deze release breidt de reproduceerbare C++17-tests uit in [tests/headless_regression.cpp](tests/headless_regression.cpp). Start de tests vanuit de repository met `bash tests/run_headless.sh` (Linux) of `tests\run_headless.cmd` (Windows CMD met MinGW). Raylib is niet vereist voor deze tests; het project behoudt één eigen CMake-target.

De headless tests voor 0.5.1 zijn geslaagd onder Linux, inclusief de onveranderde test voor Shroud, Fog of War zonder gebouwschaduwen, teamzicht en kaartgeheugen. Ze controleren ook de looppositie, het richten met de Engineer, effecten per materiaal, rooksporen, bewegende en draaiende stralen, muurcontact, schade tijdens en na een salvo, de hitteopbouw, volledige afkoeling, uitstappen en opnieuw instappen, persoonlijke waarschuwingen voor lege wapens, de tien bestaande kaarten en prefabs, de HP van alle infanterieklassen, herstel van tanks en gebouwen, energieverbruik, laadtijden, verovering met een of twee Engineers, loot, AI en lokale TCP/UDP-synchronisatie. Alle 52 C++17-bronbestanden zijn afzonderlijk gecompileerd met de raylib 5.5-header. De editor geeft twee bestaande waarschuwingen voor inspringing.

De AI-regressies omvatten Engineer-budget, reparatie door alle zeven profielen, schaarsteprioriteit, route rond een muur met volledige capture, veilige loot, salvage, sentry-recuperatie, uitwijken voor een schietpositie, tankhacking, Mammoth-koepelwisseling, Microwave-koeling, 1.800 ticks met twaalf bots en 720 gesynchroniseerde LAN-ticks met een Expert-bot.

De 0.5.0-regressies controleren specialistische schade en doelkeuze, muurdekking, brandduur en schade-attributie, suppression, disruption, kritieke mobiliteit, productie, atomaire bevoorrading, afzonderlijke Mammoth-munitiebanken, behoud van mijnen en LAN-synchronisatie van statuseffecten.

Nieuwe tests voor 0.5.1 controleren daadwerkelijke loop- en sprintsnelheid, stamina, Phantom-onthulling bij een schot, gedeeltelijke bevoorradingskosten, brandschade, grenades, bevelen en AI-reactie, arena-inhoud, en een echte lokale TCP-herverbinding met drie gemiste frames. Alle headless regressies zijn geslaagd; native grafiek, Windows-installatie, fysieke LAN-herverbinding en langetermijnbalans blijven doel-PC-tests.

Aanvullende ontwikkeltests voor 0.4.5a met gesimuleerde tekenfuncties controleerden 56 combinaties voor het veroveringsgebied op zeven zoomstanden en 180 situaties met daken, met alle oorspronkelijke dakopaciteiten en effecten onder het dak. Bij een eerdere release speelde een virtuele raylib 5.5-audiouitgang de 50 nieuwe geluidsfragmenten en de vier nieuwe ARGUS-meldingen af. De radiotests controleerden onder meer de ontvanger, wachtrij, prioriteit en volume. Deze tijdelijke controles vallen buiten het headless script. Eerdere tests controleerden het laden, de hittebalk en het afspelen van alle vijf nummers via een virtuele audio-uitgang. De geluidsbalans op luidsprekers, native rendering, de Windows-release en LAN tussen fysieke machines vragen een test op de doelhardware.

### Praktische acceptatietest (nog uit te voeren op de doel-pc)

| Test | Verwacht resultaat |
|---|---|
| Verse clone en clean build | Configuratie, compilatie, startup zonder ontbrekende verplichte assets |
| Hoofdmenu en settings | Scherm, audio en herbindbare toetsen werken; instellingen blijven bewaard |
| Muziek | Next track doorloopt de vijf nummers vanuit het hoofdmenu. Controleer de overgangen naar editor en wedstrijd en de volumeverlaging tijdens Test voice. |
| ARGUS | Test voice werkt, de stem is afzonderlijk regelbaar en een aanval op het HQ veroorzaakt geen stroom meldingen |
| Beweging en wapens | Stilstaan stopt voetstappen, de beloopbare laag bepaalt de klank en speciale wapens vallen stil bij loslaten |
| Singleplayer met AI | Lobby start, juiste teams, deployment, gevecht en matchresultaat |
| Twee pc's op LAN | Discovery of directe IP-join, chat, kaarttransfer, ready en gesynchroniseerde match |
| Map editor | Terrain, overlap, prefab verplaatsen, undo/redo, save/load en playtest |
| Rijdend schieten | Rijd dwars op de schietrichting en draai de koepel. Controleer bij beide tanks of de straal zonder verspringende stukken aansluit op de loop en aan de rand van een deur stopt. |
| Microwave Tank | Na 6 seconden vuren blokkeert de straal 4 seconden. Controleer de hittebalk, het vizier en de meldingen bij 75%, 100% en 0%. |
| Persoonlijke stemmeldingen | Probeer een leeg wapen af te vuren en gebruik de reparatiestraal tot de energie op is. Controleer in LAN dat alleen de juiste speler de melding hoort. |
| Alle zes tanks | Beweging, koepel, munitie en schieten; specialiststralen hebben correcte vorm en schade |
| Dekking | Van buitenaf blijft het deel onder het dak verborgen, ook bij een teamgenoot binnen. Controleer kogels, microwave, vlammen en reparatiestraal vanuit beide posities. |
| Engineer | Controleer de doorlopende ring bij 125 px en de voortgangsbalk boven het doel. Draai rond een tank en controleer de reparatiestraal vanaf de loop tot het vizier. Test energieverbruik, herstel en automatisch opladen. |
| Gevechtseffecten | Schiet op hout, steen en metaal. Controleer het verschil in beeld en geluid en volg een raket van loop tot inslag. |
| ARGUS | Test bevoorraden bij het HQ, een mijn plaatsen, een sentry ontmantelen en uit een vernietigde tank geslingerd worden. |
| Gebouwen en economie | Eén of meer Engineers (36, 42 of 60 s), HQ-noodvoorraad bij nul EL, bouwkosten, passief effect, vernietiging, opnieuw veroveren |
| Lootkisten | Explosieve kist: veilig openen geeft loot, vernietiging geeft geen loot; gewone kist laat salvage achter; respawn werkt |
| Fog en botsingen | Verborgen vijanden niet live zichtbaar; muren/barrières blokkeren volgens regels |
| Herstart/exit | Resources worden vrijgegeven; geen onverwachte crash |

Bekende beperkingen: AI-navigatie gebruikt begrensde A* en heuristieken; complexe doorgangen, botsingsvermijding tussen voertuigen en balans blijven aandachtspunten; native raylib-rendering, audio en Windows-LAN moeten op de doelhardware getest worden. Geen internetmatchmaking, dedicated server, late join of herstel na hostverlies. Beperkte TCP-herverbinding werkt alleen binnen dezelfde draaiende client en host, met maximaal 240 gemiste ticks. De README vormt geen garantie dat alle beoordelingsvereisten foutloos zijn. Voor de exacte geschiedenis zie [CHANGELOG.md](CHANGELOG.md).

## Planning en credits

### Planning

- Voor 0.4.x staan editor- en multiplayertests op de doelhardware en verdere verbeteringen van de bediening en stabiliteit op de planning. UML en beoordelingsvereisten bijwerken op basis van de werkende versie.
- Basisvereisten demonstreren en OOP-review afronden; aanvullende criteria één voor één auditen.
- Native clean build en multiplayeracceptatietests uitvoeren; eventuele echte bugtickets oplossen.
- AI, gevechtsbalans, performance, geluid en gebruikersinterface verder verfijnen.
- Packaging/standalone distributie en toekomstige gameplay-uitbreidingen pas na verificatie verder ontwikkelen.

Deze planning beschrijft doelen, geen reeds gerealiseerde klassen of beloofde functies.

### Credits en disclaimer

De vijf instrumentale nummers voor 0.4.0 zijn met generatieve hulpmiddelen voor Annihilation Protocol gecomponeerd en vervolgens gemonteerd en op elkaar afgestemd.

De 42 schotvarianten en acht inslaggeluiden in `Effects/Combat/` zijn voor dit spel gemonteerd en gemixt met bestaand en gegenereerd geluidsmateriaal. De vier aanvullende radioberichten gebruiken dezelfde bewerkte synthetische ARGUS-stem als de vijf wapenmeldingen uit 0.4.2.

Voor 0.3.6 zijn de illustratie, de synthetische stem van ARGUS en specifieke geluidsopnamen met generatieve hulpmiddelen gemaakt en voor het spel bewerkt. De aanvullende Foley-geluiden komen uit het meegeleverde Kenney-pakket. De oorspronkelijke licentie staat in `assets/Foley Sounds/License.txt`. De stappen op zand en metaal en de klank bij het vallen combineren bewerkte opnamen met Kenney-geluiden.

Ontwikkeld door Timmy Verrept als educatief C++-project. Het project gebruikt [raylib](https://www.raylib.com/) en game-assets van [Kenney](https://kenney.nl/) (onder meer Topdown Tanks Remastered, Topdown Shooter, Tower Defense, RTS Sci-fi, UI, particles, icons en audio). De originele assetlicenties blijven bij de betreffende packs; raadpleeg ze bij hergebruik of distributie. Overige aangepaste assets en geluiden bevinden zich in `assets/`. UML Studio is de eigen webtool van Winnetrie, met [broncode](https://github.com/winnetrie83/WinnetrieWebsite).

Bij de ontwikkeling is AI-ondersteuning gebruikt voor onder meer codevoorstellen, documentatie, analyse en tests. De auteur blijft verantwoordelijk voor het begrijpen, testen en verdedigen van de ingediende code. Het project is een leer- en ontwikkelproject, geen afgewerkt commercieel product. De documentatie pretendeert geen officiële beoordeling of gegarandeerde foutloosheid.


