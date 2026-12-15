#ifndef LB1_CONSOLEAPP_H
#define LB1_CONSOLEAPP_H

#include "ConsoleInput.h"
#include "GameSave.h"
#include "FilePalette.h"
#include "Renderer.h"

#include <filesystem>
#include <variant>

class ConsoleApp {
private:
    ConsoleInput input;
    std::variant<Renderer<>, Renderer<FilePalette>> renderer;
    std::filesystem::path levelsPath;
    GameSave gameSave;
    std::optional<SavedGame> loadedGame;

    void enableConsoleColors();
    int readChoice(int optionCount, int firstOption = 1);
    std::vector<std::unique_ptr<Ability>> createAbilities();
    std::unique_ptr<Ability> chooseStartingAbility();
    bool useInventoryItem(Game& game);
    bool chooseRankRewards(Game& game);
    void switchPalette();
    std::string render(const Game& game) const;
    void showControls(const Robot& player) const;
    void movePlayer(Game& game, int dx, int dy);
    bool useAbility(Game& game, std::size_t index);
    bool playLevel(Game& game, int level, GameMode mode, unsigned seed);
    bool loadGame(std::string& notice);

    void startCampaign(GameMode mode, std::unique_ptr<Ability> startingAbility, SavedGame* saved = nullptr);

    template <class LevelGenerator>
    void runCampaign(LevelGenerator levelGenerator, std::unique_ptr<Ability> startingAbility, GameMode mode,
                     unsigned seed, SavedGame* saved);

public:
    explicit ConsoleApp(const std::filesystem::path& levelsPath);
    void run();
};

#endif
