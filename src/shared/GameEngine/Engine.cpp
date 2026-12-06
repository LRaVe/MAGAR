#include "GameEngine/Engine.h"
#include "state/GameState.h"
#include "GameEngine/RuleEngine.h"
#include "GameEngine/Action.h"
#include "GameEngine/EndTurnAction.h"
#include "GameEngine/GameOverManager.h"


namespace GameEngine {

Engine::Engine() : state(state::GameState()) {};

Engine::~Engine() = default;

void Engine::start_game() {
    // Implementation of starting the game
    
}

void Engine::start_turn() {
    // Si la partie est déjà gagnée on ne commence pas un nouveau tour
    if (is_game_over()) return;
    // Implementation of starting a turn
    state.get_draw_dice().roll(3);
    state.get_current_player().get_sorcerer().reset_can_action();
    state.get_current_player().get_warrior().reset_can_action();

    auto_end_if_stuck();
}

bool Engine::submit_action(Action& action) {
    // si la partie est gagnée, on refuse toute nouvelle action
    if (is_game_over()) return false;
    // Implementation of submitting an action
     if (!rules.is_valid(state, action)) return false;
    //execution
    action.execute(state);
    //Une action a été executée donc l'état du jeu a pu être changé, on recheck si le jeu est maintenant fini
    if (is_game_over()) {
        return true; // Victoire déclenchée, on s'arrête là
    }
    //Sinon, gestion de fin de tour classique
    if (typeid(action) == typeid(EndTurnAction)) end_turn();      // EndTurnAction
    else auto_end_if_stuck();
    return true;

}

void Engine::end_turn() {
    if (is_game_over()) return; // si la partie est finie, on passe pas au joueur/tour suivant
    state.next_turn();
    start_turn();
}

bool Engine::is_game_over() {
    // Un joueur a t'il ramené la pierre dans son camp ?
    if (GameOverManager::is_game_over(state))
    {
        static bool victory_announced = false; // flag pour annoncer la victoire (une seule fois)
        if (!victory_announced) {
            GameOverManager::end_game(state); // GGs
            victory_announced = true;
        }

        return true; // La partie est terminée
    }

    return false; // La partie continue
}

void Engine::auto_end_if_stuck() {
    if (is_game_over()) return;
    // Implementation of auto-ending the turn if the player is stuck
    if (rules.possible_actions(state).size() == 1) end_turn();
}

std::vector<std::shared_ptr<Action>> Engine::possible_actions() {
    if (is_game_over()) return {};

    return rules.possible_actions(state);
}

state::GameState& Engine::get_state() {
    return state;
}
}
