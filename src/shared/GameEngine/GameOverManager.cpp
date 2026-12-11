//
// Created by plt on 12/3/26.
//
#include "GameOverManager.h"
#include "RuleEngine.h"

#include "state/GameState.h"
#include "state/Player.h"
#include "state/Stone.h"
#include "state/PlayablePawn.h"

#include <iostream>


namespace GameEngine
{
    using namespace state;

    Player* GameOverManager::get_winner(GameState& state)
    {
        const Position stone_pos = state.get_stone().get_position();
        auto color_winner = state::Board::camp_color_at(stone_pos);
        if (color_winner){
            for (Player& player : state.get_players()) {
                if (player.getColor() == color_winner) {
                    return &player;
                };
            }
        }
        return nullptr;
    }

    bool GameOverManager::is_game_over(GameState& state) {
        return get_winner(state) != nullptr;
    }

    void GameOverManager::end_game(GameState& state)
    {
        Player* winner = get_winner(state);

        if (winner != nullptr)
        {
            std::cout << "\n==============================================" << std::endl;
            std::cout << "             VICTOIRE            " << std::endl;
            std::cout << " Le joueur de couleur [" << static_cast<int>(winner->getColor())
                      << "] a ramené la Pierre à son Camp !" << std::endl;
            std::cout << "                          0                         Θ                                      " << std::endl;
            std::cout << "      Θ           ░░░░░░                                  º                      Θ  0      " << std::endl;
            std::cout << "    ▒▒▒▒▒▒▒▒▒     ▒▒▒▒▒░░    ▒▒▒▒░░░▒▒▒▒▒░  ▒▒▒▒▒▒▒▒▒▒░           0    º                   " << std::endl;
            std::cout << "    ╔══════╗▒ 0   ╔══╗▒▒░    ╔═╗▒▒░▒▒╔═╗▒░ ô╔═══════╗▒░                        ▒▒▒   ▒▒    " << std::endl;
            std::cout << "    ║▒░    ║▒    ╔╝░ ╚╗▒░░   ║▒╚╗▒▒▒╔╝ ║▒░  ║▒░     ╝▒░         Θ  ▓▓▓▓▓▓     ▒▒▒   ▒▒     " << std::endl;
            std::cout << "    ║▒░    ╝▒    ║▒░  ║▒░░   ║▒░╚╗ ╔╝  ║▒░  ║▒░  Θ      0           ▓▒▒▒▓▓▓▓▓▒▒▒▓▓▓▓▒     ô" << std::endl;
            std::cout << " 0  ║▒░ Θ        ║▒░  ║▒▒░   ║▒░ ╚═╝   ║▒░  ║▒░                     ▓▒░▒▓▓░░▒▒░░░░░░▓      " << std::endl;
            std::cout << "    ║▒░        0╔╩════╩╗▒░   ║▒░  º    ║▒░  ║═══════▒      0    ▓▓▓▓▓▒░░░░░░░░░██░░░▓▓▓    " << std::endl;
            std::cout << "    ║▒░  ╔═╗▒   ║▒░ Θ  ║▒░   ║▒░       ║▒░  ║▒░                 ▓▓▒▒▒▒░░░░░░░░░░█░░░░░▓▓▓  " << std::endl;
            std::cout << "    ║▒░    ║▒   ║▒░    ║▒░   ║▒░     Θ ║▒░  ║▒░     ▒▒░       Θ  ▓▓▓▒░░░░░░░░░░░░░░░░░░░▓  " << std::endl;
            std::cout << "    ║▒░░░  ║▒   ║▒░    ║▒░   ║▒░Θ      ║▒░  ║▒░     ╗▒░          ▓▓▒▒░░░░░░░░░▓░░░░░░░░▓▓  " << std::endl;
            std::cout << "    ╚══════╝    ╚░░    ╝▒░   ╚         ╝    ╚═══════╝▒░  ▓▓▓▓▓  ▓▓▒▒░░░░░░░░░░▓▓▓▓▓▓░░▓▓Θ  " << std::endl;
            std::cout << "   ô  ▒▒▒▒▒▒▒░░    ô          ▒▒▒▒▒▒▒▒▒▒░   ▒▒▒▒▒▒▒░░   ▓▓▒▒▒▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░▓▓▓▓    " << std::endl;
            std::cout << "º    ╔═════╗▒▒░ ║▒░░     ║▒░  ╔═══════╗▒░   ╔════╗▒▒▒░ ▓▓▒▒░░░░▓▓▒▒░░░░░░░▒▓▓▓▓▓▓▓▓▓       " << std::endl;
            std::cout << "    ╔╝▒░░  ╚╗▒░ ║▒░░     ║▒░  ║▒░     ╝▒░ Θ ║    ╚═╗▒░▓▓▒▒░░░░░░▓▓▒░░░░░░░▒▒▒▒▓▓▓        Θ " << std::endl;
            std::cout << "    ║▒░░    ║▒░ ║▒░░     ║▒░º ║▒░           ║      ║▒░▓░░░▓░░▓░░░░░░▒▒▓░░░▒▒▓▓      ô      " << std::endl;
            std::cout << "    ║▒░     ║▒░ ║▒░░  Θ  ║▒░  ║▒░ Θ         ║   º╔═╝   ▓░▓░░▓░░▓▓░░░▒▒▓▓░░▒▓▓▓▓           " << std::endl;
            std::cout << "    ║▒░     ║▒░ ║▒▒░░    ║▒░  ║═══════▒     ╠══╦═╝░░    ▓▒░▓░░▓░▓░░░░▒▒▓░░▒▓██▓▓▓          " << std::endl;
            std::cout << "    ║▒░     ║▒░ ╚╗▒▒░   ╔╝▒░  ║▒░        0  ║▒░║▒▒▒▒░   ▓▒▒▓░░▓░▓░░▒▒▒▓░░░░▓█████▓       0 " << std::endl;
            std::cout << "Θ   ║▒░░    ║▒░  ╚╗▒░  ╔╝▒▒░  ║▒░     ▒▒░   ║▒░╚══╗▒░  ▒▒▓▓░░▓░▓▓░░▓▓▓░░░░▓▓▓▓▓▓▓▓▓        " << std::endl;
            std::cout << "    ╚╗▒░░  ╔╝▒░   ╚╗  ╔╝▒▒░   ║▒░     ╗▒░   ║▒▒░  ║▒░  ▒▒▒▒░░░░░░▓▓▓░░░░░▓▒▒▒▒▒▒▒▒▓    º   " << std::endl;
            std::cout << " 0   ╚═════╝▒░░    ╚══╝▒░     ╚═══════╝▒░   ╚ ▒░  ╝      ▒▒▒░░░░▓░▓░▓▓░░░░░░▓▓▓▓▓▓   Θ     " << std::endl;
            std::cout << "      Θ                              ô                  Θ   ░░░░░░░▓░░░░▒▒▒▒▒▒▓▓▓          " << std::endl;
            std::cout << "                0         ô    Θ     Θ            0             ░▒▒▒▒▒▒▒▒▒▒▒▒▓▓           Θ" << std::endl;
            std::cout << "                                                      0                          º         " << std::endl;
            std::cout << "==============================================\n" << std::endl;


        }
    }
}