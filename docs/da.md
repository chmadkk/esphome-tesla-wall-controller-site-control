# Kort dansk vejledning

Projektet bruger en LilyGO T-CAN485 som site-controller til en Tesla Wall Connector Gen 3. ESP’en læser alle tre fasestrømme direkte fra Shelly Pro 3EM og sender en midlertidig strømgrænse til laderen over RS-485 Function 100. Home Assistant bruges til indstillinger og visning, men er ikke mellemled for Shelly-målingerne.

Kopiér YAML-filen til ESPHomes konfigurationsmappe. Ved bygning henter ESPHome selv de tre `.h`-filer som én komponent fra GitHub. `refresh: 0s` tjekker for nye ændringer ved hver validering. Opret `secrets.yaml` ud fra `secrets.example.yaml`, og ret især Shelly-adresse, hovedsikring og netværksoplysninger. Ved opdatering af en eksisterende ESP skal `device_name` være dens nuværende navn. Ønsker du samme kode ved hver bygning, kan du skifte `@main` til et release-tag og `refresh` til `never`.

`TWC Site Control Enable` tænder den automatiske regulering. `TWC Site Stop Charging` beder laderen stoppe, og `TWC Site Start Charging` tænder reguleringen, bekræfter først 6 A og beder derefter laderen starte. De to knapper bruger TEDAPI 6/39 over FC100. Laderen skal have friske Shelly-tal og plads til mindst 6,5 A, før startknappen giver strøm igen.

Enhedens måleværdier er ikke en erstatning for sikringer eller laderens installationsgrænse. Den midlertidige 6/25-grænse udløber efter 15 sekunder uden fornyelse. En ESP- eller RS485-fejl kan derfor få laderen til at vende tilbage til sin egen installerede grænse.

Se [installationsvejledningen](install.md) og [testlisten](validation.md) før brug uden opsyn. Ejeren melder, at forbindelsen virker efter ESP-OTA, og at start/stop ser ud til at virke. En dokumenteret test af den fysiske laderespons og den automatiske stop/genstart mangler stadig.
