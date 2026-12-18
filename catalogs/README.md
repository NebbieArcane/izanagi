I cataloghi flag/tipi Nebbie Arcane sono incorporati in `core/src/catalog.cpp`.

Fonte di verita' attuale: Server branch `feature/comandi-immortali`
(`src/autoenums.hpp`, `src/constants.cpp`, `shutils/enums.json`).

`develop` e' un subset: stessi bit 0..17 per le immunita' e stesso wire format
dei file mondo. I bit RADIANT/PSYCHIC/THUNDER e le etichette rinominate
(LIGHTNING, FORCE, …) sono allineati alla feature; un `.mob` con i bit nuovi
resta leggibile su develop (flag sconosciuti ignorati).

La cartella puo' ospitare in futuro override esterni (stile `Muds/*.ini` di Eleutheria).
