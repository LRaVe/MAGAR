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

MoveAction::MoveAction(Pawn* pawn, Position destination,bool move_stone)
    : pawn(pawn), destination(destination), move_stone(move_stone)
{
}

MoveAction::~MoveAction() = default;

    bool same_position(const Position& lhs, const Position& rhs)
    {
        return lhs.q == rhs.q && lhs.r == rhs.r;
    }

    bool occupied_by_other_pawn(
        Pawn* moving_pawn,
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
                    && same_position(other->get_position(), destination)) {
                    return true;
                    }
            }
        }

        Dragon& dragon = state.get_dragon();
        return &dragon != moving_pawn
            && same_position(dragon.get_position(), destination);
    }

// identifier le dé nécessaire
static Dice get_required_die_for(Pawn* pawn) {
    if (auto* playable = pawn->as_playable()) {
        if (auto die = playable->class_dice()) {
            return *die;
        }
    }
    return TRISKELL; // Pions non jouables (Dragon) ou par défaut
}

// méthodes de verification

// 1. Vérification du pion
bool MoveAction::is_pawn_eligible() const
{
    if (!pawn) {
        return false;
    }

    auto* playable = pawn->as_playable();
        if (playable)
        {
            // Le pion est éligible s'il est dans l'Arène ou dans son Camp
            return (playable->get_place() == Place::Arena || playable->get_place() == Place::Camp);
        }

    return true;
}

// 2. Vérification spatiale (Adjacence + Rayon 5 + Existence de la case)
bool MoveAction::is_destination_valid(GameState& state) const
{
    if (!pawn) {
        return false;
    }

    if (auto* playable = pawn->as_playable()) {
        if (playable->get_place() == Place::Camp) {
            const auto entries =
                RuleEngine::camp_entries_for(playable->get_color());
            const auto camp_pos =
                RuleEngine::camp_position_for(playable->get_color());

            // cas 1 sortir du camp (camp -> arène)
            if (playable->get_place() == Place::Camp)
            {
                const bool is_entry = entries && std::any_of(
                entries->begin(),
                entries->end(),
                [this](const Position& entry) {
                    return same_position(destination, entry);
                });
                return is_entry
                && destination.is_in_radius(5)
                && state.get_board().get_tile_from(destination) != nullptr
                && !occupied_by_other_pawn(pawn, destination, state);
            }

            if (playable->get_place() == Place::Arena && camp_pos && same_position(destination, *camp_pos))
            {
                // Le pion ne peut rentrer que s'il est actuellement posé sur une de ses 4 entrées
                const bool is_currently_on_entry = entries && std::any_of(
                    entries->begin(), entries->end(),
                    [playable](const Position& entry) {
                        return same_position(playable->get_position(), entry);
                    });

                return is_currently_on_entry; // c'est validé donc pas besoin de vérifier le rayon 5 pour le camp
            }
        }
        if (playable->get_place() != Place::Arena) {
            return false;
        }
    }

    // Adjacence hexagonale
    if (!pawn->get_position().is_adjacent_to(destination)) {
        return false;
    }

    // Limites du plateau (ne doit pas sortir du rayon 5)
    if (!destination.is_in_radius(5)) {
        return false;
    }

    // La tuile doit réellement exister sur le plateau
    const auto tile = state.get_board().get_tile_from(destination);
    if (!tile) {
        return false;
    }

    const bool dragon_move = pawn == &state.get_dragon();
    if (dragon_move && tile->is_star_tile()) {
        return false;
    }

    if (pawn->as_playable()
        && occupied_by_other_pawn(pawn, destination, state)) {
        return false;
    }

    return true;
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
        && (!move_stone || same_position(pawn->get_position(),
                                         state.get_stone().get_position()))
        && is_destination_valid(state)
        && has_required_die(state);
}

void MoveAction::execute(GameState& state)
{
    // On se déplace si can_apply (les conditions) sont valides
    if (can_apply(state))
    {
        // on vérifie avant de bouger si le pion est sur la Pierre

        bool carrying_stone = same_position(pawn->get_position(),state.get_stone().get_position());

        // Consommation du dé dans la boîte de dés
        Dice required_die = get_required_die_for(pawn);
        state.get_draw_dice().consume_dice(required_die);

        // Si le pion sort du camp, il rentre dans l'arène
        if (auto* playable = pawn->as_playable())
        {
            const auto camp_pos = RuleEngine::camp_position_for(playable->get_color());

            if (playable->get_place() == Place::Camp)
            {
                playable->set_place(Place::Arena);
            }
            else if (camp_pos && same_position(destination, *camp_pos))
            {
                playable->set_place(Place::Camp);
            }
        }

        // Déplacement du pion
        pawn->set_position(destination);

        //déplacement de la pierre si elle est avec le pion
        if (carrying_stone && move_stone)
        {
            state.get_stone().set_position(destination);
        }
        const bool dragon_move = pawn == &state.get_dragon();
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
                        && same_position(target->get_position(), destination)) {
                        target->set_place(destination_place);
                    }
                }
            }
        }
    }
}

state::Place MoveAction::get_place() {
    return place;
}

void MoveAction::set_place(state::Place place) {
        this->place = place;
}

Position MoveAction::get_destination() {
        return destination;
}

state::Pawn* MoveAction::get_pawn() const {
    return pawn;
}

bool MoveAction::moves_stone() const
{
return move_stone;
}

} // namespace GameEngine