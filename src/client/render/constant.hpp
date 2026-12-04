#pragma once
#include <array>
#include <string>
#include <SFML/System.hpp>
#include "state/Color.h"
#include "client.h"

typedef struct  {
    sf::Vector2f position;
    float rotation;
    state::Color color;
} Placement;

typedef struct {
    sf::FloatRect bounds;
    client::ActionType action;
    std::string label;
    sf::Color fill_color;
    sf::Color fill_color_available;
    sf::Color fill_color_selected;
} Button;

namespace render {
    // Font path
    const std::string MAIN_FONT_PATH = "/assets/fonts/PirataOne.ttf";

    // Pawn Constant
    constexpr float SIZE_PAWN = 25.f;
    const std::string PAWN_ASSET_PATH = "assets/img/pawn/";

    // Tile Constant
    constexpr float SIZE_HEXA = 35.f;

    // Board Constant
    const std::string BOARD_ASSET_PATH = "assets/img/board/";
    const float SLOT_OFFSET = 15.f;
    constexpr float CAMP_SIZE = 150;
    const Placement CAMP_RED_PLACEMENT = {{-270,-300},-45, state::Color::Red};
    const Placement CAMP_BLUE_PLACEMENT = {{270,-300},45, state::Color::Blue};
    const Placement CAMP_GREEN_PLACEMENT = {{-270,300},225, state::Color::Green};
    const Placement CAMP_YELLOW_PLACEMENT = {{270,300},-225, state::Color::Yellow};
    const inline std::array ALL_CAMP_PLACEMENT = {
        CAMP_RED_PLACEMENT,
        CAMP_BLUE_PLACEMENT,
        CAMP_GREEN_PLACEMENT,
        CAMP_YELLOW_PLACEMENT,
    };

    constexpr float HOSPITAL_SIZE = 100;
    const Placement HOSPITAL_RED_PLACEMENT = {{-375,-100},180, state::Color::Red};
    const Placement HOSPITAL_BLUE_PLACEMENT = {{375,-100},180, state::Color::Blue};
    const Placement HOSPITAL_GREEN_PLACEMENT = {{-375,100},0, state::Color::Green};
    const Placement HOSPITAL_YELLOW_PLACEMENT = {{375,100},0, state::Color::Yellow};
    const inline std::array ALL_HOSPITAL_PLACEMENT = {
        HOSPITAL_RED_PLACEMENT,
        HOSPITAL_BLUE_PLACEMENT,
        HOSPITAL_GREEN_PLACEMENT,
        HOSPITAL_YELLOW_PLACEMENT,
    };

    constexpr float CEMETERY_SIZE = 100;
    const Placement CEMETERY_RED_PLACEMENT = {{-120,-350},90, state::Color::Red};
    const Placement CEMETERY_BLUE_PLACEMENT = {{120,-350},-90, state::Color::Blue};
    const Placement CEMETERY_GREEN_PLACEMENT = {{-120,350},90, state::Color::Green};
    const Placement CEMETERY_YELLOW_PLACEMENT = {{120,350},-90, state::Color::Yellow};
    const inline std::array ALL_CEMETERY_PLACEMENT = {
        CEMETERY_RED_PLACEMENT,
        CEMETERY_BLUE_PLACEMENT,
        CEMETERY_GREEN_PLACEMENT,
        CEMETERY_YELLOW_PLACEMENT
    };

    // UI State - UI Layer Constant
    constexpr float BUTTON_WIDTH = 125.f;
    constexpr float ACTOR_BUTTON_WIDTH = 110.f;
    constexpr float BUTTON_HEIGHT = 40.f;
    constexpr float BUTTON_GAP = 10.f;

    constexpr float ACTION_BUTTON_X = 480.f;
    constexpr float ACTION_BUTTON_Y = -120.f;

    constexpr float SPELL_BUTTON_X = -580.f;
    constexpr float SPELL_BUTTON_Y = -120.f;

    constexpr float ACTOR_BUTTON_X = 620.f;
    constexpr float ACTOR_BUTTON_Y = -100.f;

    constexpr float END_TURN_Y = 320.f;

    constexpr float STATUS_Y = 220.f;

    constexpr float PAWN_HIT_RADIUS = SIZE_PAWN + 8.f;

    constexpr std::array<client::ActionType, 4> ACTION_TYPES = {
        client::ActionType::Move,
        client::ActionType::Attack,
        client::ActionType::Heal,
        client::ActionType::Revive,
    };
    constexpr const char* ACTION_LABELS[] = {
        "Deplacer",
        "Avec pierre",
        "Attaquer",
        "Soigner",
        "Ressusciter",
        "Sort: Soin",
        "Sort: Resurrection",
        "Sort: Telekinesie"
    };
    constexpr const char* ACTOR_LABELS[] = {
        "Guerrier",
        "Mage",
        "Dragon"
    };
}
