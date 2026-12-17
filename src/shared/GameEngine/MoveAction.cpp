#include "GameEngine/MoveAction.h"
#include "state/Pawn.h"
#include "state/PlayablePawn.h"
#include "state/GameState.h"
#include "state/Board.h"
#include "state/DrawDice.h"
#include "GameEngine/RuleEngine.h"
#include <algorithm>

namespace GameEngine {
using namespace state;

namespace {


// détermine le dé requis pour un pion
Dice get_required_die_for(Pawn* pawn) {
    if (auto* playable = pawn->as_playable()) {
        if (auto die = playable->class_dice()) {
            return *die;
        }
    }
    return TRISKELL; // Pions non jouables (Dragon) ou par défaut
}

// Vérifie si une case est déjà occupée par un autre pion
bool occupied_by_other_pawn(Pawn* moving_pawn,
                            const Position& destination,
                            GameState& state)
{
    for (Player& player : state.get_players()) {
        PlayablePawn* pawns[] = {
            &player.get_warrior(),
            &player.get_sorcerer()
        };
        for (PlayablePawn* other : pawns) {
            if (other != moving_pawn
                && other->get_place() == Place::Arena
                && other->get_position() == destination) {
                return true;
            }
        }
    }

    Dragon& dragon = state.get_dragon();
    return &dragon != moving_pawn && dragon.get_position() == destination;
}

// Sortir du Camp vers l'Arène
bool is_camp_exit_valid(PlayablePawn* playable,
                        const Position& destination,
                        GameState& state)
{
    const auto entries = state::Board::camp_info_for(playable->get_color()).entries;
    const bool is_entry = std::any_of(
        entries.begin(), entries.end(),
        [&destination](const Position& entry) {
            return destination == entry;
        });

    return is_entry
        && destination.is_in_radius(5)
        && state.get_board().get_tile_from(destination) != nullptr
        && !occupied_by_other_pawn(playable, destination, state);
}

// Rentrer au Camp depuis l'Arène
bool is_camp_entry_valid(PlayablePawn* playable)
{
    const auto entries = state::Board::camp_info_for(playable->get_color()).entries;

    // Le pion ne peut rentrer que s'il est actuellement posé sur une de ses 4 entrées
    return std::any_of(
        entries.begin(), entries.end(),
        [playable](const Position& entry) {
            return playable->get_position() == entry;
        });
}

// ouvement standard d'une case dans l'Arène (Pions et Dragon)
bool is_standard_arena_move_valid(Pawn* pawn,
                                  const Position& destination,
                                  GameState& state)
{
    // Adjacence hexagonale
    if (!pawn->get_position().is_adjacent_to(destination)) {
        return false;
    }

    // Limites du plateau (rayon 5)
    if (!destination.is_in_radius(5)) {
        return false;
    }

    // La tuile doit réellement exister sur le plateau
    const auto tile = state.get_board().get_tile_from(destination);
    if (!tile) {
        return false;
    }

    // Le Dragon n'a pas le droit d'aller sur les StarTiles
    const bool dragon_move = (pawn == &state.get_dragon());
    if (dragon_move && tile->is_star_tile()) {
        return false;
    }

    // Case libre pour les pions jouables
    if (pawn->as_playable() && occupied_by_other_pawn(pawn, destination, state)) {
        return false;
    }

    return true;
}

} // namespace anonymous

MoveAction::MoveAction(Pawn* pawn, Position destination, bool move_stone)
    : pawn(pawn), destination(destination), move_stone(move_stone)
{
}

MoveAction::~MoveAction() = default;

// Vérification du pion
bool MoveAction::is_pawn_eligible() const
{
    if (!pawn) {
        return false;
    }

    auto* playable = pawn->as_playable();
    if (playable) {
        // seulement s'il est dans l'Arène ou dans son Camp
        return (playable->get_place() == Place::Arena || playable->get_place() == Place::Camp);
    }

    return true; // Pions neutres (Dragon)
}

bool MoveAction::is_destination_valid(GameState& state) const
{
    if (!pawn) {
        return false;
    }

    if (auto* playable = pawn->as_playable())
    {
        // Sortir du Camp vers l'Arène
        if (playable->get_place() == Place::Camp) {
            return is_camp_exit_valid(playable, destination, state);
        }

        // Rentrer dans le Camp depuis l'Arène
        const auto camp_pos = state::Board::camp_info_for(playable->get_color()).cell;
        if (playable->get_place() == Place::Arena && destination == camp_pos) {
            return is_camp_entry_valid(playable);
        }

        // S'il n'est ni au camp ni dans l'arène (ex: hôpital/cimetière) -> aucun mouvement
        if (playable->get_place() != Place::Arena) {
            return false;
        }
    }

    // Mouvement standard dans l'Arène (pions ou dragon)
    return is_standard_arena_move_valid(pawn, destination, state);
}

// Vérification de la réserve de dés
bool MoveAction::has_required_die(GameState& state) const
{
    Dice required_die = get_required_die_for(pawn);
    return state.get_draw_dice().has_dice(required_die);
}

bool MoveAction::can_apply(GameState& state) const
{
    return is_pawn_eligible()
        && (!move_stone || pawn->get_position() == state.get_stone().get_position())
        && is_destination_valid(state)
        && has_required_die(state);
}

void MoveAction::execute(GameState& state)
{
    if (can_apply(state))
    {
        bool carrying_stone = (pawn->get_position() == state.get_stone().get_position());

        // Consommation du dé dans la boîte de dés
        Dice required_die = get_required_die_for(pawn);
        state.get_draw_dice().consume_dice(required_die);

        // Mise à jour de la Place (Camp / Arène)
        if (auto* playable = pawn->as_playable())
        {
            const auto camp_pos = state::Board::camp_info_for(playable->get_color()).cell;

            if (playable->get_place() == Place::Camp) {
                playable->set_place(Place::Arena);
            }
            else if (destination == camp_pos) {
                playable->set_place(Place::Camp);
            }
        }

        // Déplacement du pion
        pawn->set_position(destination);

        // Déplacement de la Pierre si elle est transportée
        if (carrying_stone && move_stone) {
            state.get_stone().set_position(destination);
        }

        // Effet d'écrasement par le Dragon
        const bool dragon_move = (pawn == &state.get_dragon());
        if (dragon_move) {
            const auto tile = state.get_board().get_tile_from(destination);
            const bool in_nest = tile && tile->is_nested_tile();
            const Place destination_place = in_nest ? Place::Cimetery : Place::Hospital;

            for (Player& player : state.get_players()) {
                PlayablePawn* pawns[] = {
                    &player.get_warrior(),
                    &player.get_sorcerer()
                };
                for (PlayablePawn* target : pawns) {
                    if (target->get_place() == Place::Arena
                        && target->get_position() == destination) {
                        target->set_place(destination_place);
                    }
                }
            }
        }
    }
}

Position MoveAction::get_destination() {
    return destination;
}

state::Pawn* MoveAction::get_pawn() const {
    return pawn;
}

bool MoveAction::moves_stone() const {
    return move_stone;
}

} // namespace GameEngine