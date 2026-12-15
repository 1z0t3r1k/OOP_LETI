#ifndef LB1_CAMPAIGN_H
#define LB1_CAMPAIGN_H

#include "Game.h"

#include <functional>
#include <utility>

enum class CampaignResult { WON, LOST, MENU };

template <class LevelGenerator> class Campaign {
private:
    LevelGenerator levelGenerator;

    using PlayLevel = std::function<bool(Game&, int)>;

public:
    explicit Campaign(LevelGenerator levelGenerator)
        : levelGenerator(std::move(levelGenerator)) {}

    CampaignResult run(std::unique_ptr<Ability> startingAbility, const PlayLevel& playLevel) {
        int level = 1;
        auto [width, height] = levelGenerator.getLevelSize(level);
        Game game(width, height, std::move(startingAbility));

        levelGenerator.setupLevel(game, level);
        return resume(game, level, playLevel);
    }

    CampaignResult resume(Game& game, int level, const PlayLevel& playLevel) {
        while (true) {
            if (!playLevel(game, level)) {
                return CampaignResult::MENU;
            }

            if (game.getStatus() == GameStatus::LOST) {
                return CampaignResult::LOST;
            }
            if (game.getStatus() != GameStatus::WON) {
                return CampaignResult::MENU;
            }
            if (!levelGenerator.hasLevel(level + 1)) {
                return CampaignResult::WON;
            }

            ++level;
            auto [nextWidth, nextHeight] = levelGenerator.getLevelSize(level);
            game.startNextLevel(nextWidth, nextHeight);
            levelGenerator.setupLevel(game, level);
        }
    }
};

#endif
