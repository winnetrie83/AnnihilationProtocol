// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once

namespace AnnihilationProtocol {
// Vereiste 2: 2. useful and correct abstraction (explain why)
// Main roept alleen execute() aan om het spel te starten.
// De details van raylib, audio, het laden van assets en de game-loop
// zitten in GameApplication. Daardoor hoeft main die details niet te kennen
// en kunnen we de uitvoering aanpassen zonder main te wijzigen.
class GameApplication {
public:
    int execute();
private:
    int run();
};
} // namespace AnnihilationProtocol
