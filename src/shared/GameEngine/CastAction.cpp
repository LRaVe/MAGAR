//
// Created by plt on 11/13/26.
//

#include "GameEngine/CastAction.h"
#include "state/PlayablePawn.h"
#include "state/Sorcerer.h"
#include "state/Tile.h"
#include "state/GameState.h"
#include "state/Board.h"
#include "state/AttackDice.h"
#include "GameEngine/RuleEngine.h"
#include <memory>

namespace GameEngine
{
    using namespace state;

    CastAction::CastAction(PlayablePawn* caster, Spell* spell) : caster(caster), spell(spell)
    {

    }

    CastAction::~CastAction() = default;

    PlayablePawn* CastAction::get_caster() const
    {
        return caster;
    }

    Spell* CastAction::get_spell() const
    {
        return spell;
    }

    bool CastAction::isOnStarTile(GameState& state) const
    {
        if (!caster) return false;

        Position caster_pos = caster->get_position();

        std::shared_ptr<Tile> current_tile = state.get_board().get_tile_from(caster_pos);

        return current_tile && current_tile->is_star_tile();

    }

    int CastAction::countSuccesses(const std::vector<bool>& draw)
    {
        int count = 0;
        for (bool hit : draw)
        {
            if (hit)
            {
                count++;
            }
        }
        return count;
    }

    void CastAction::execute(GameState& state)
    {
        if (!can_apply(state)) {
            return; // conditions non remplies
        }

        auto* sorcerer = dynamic_cast<Sorcerer*>(caster);
        sorcerer->can_spell = false;

        //Déterminons le nombre de dés à lancer
        int nb_dice = spell->get_nb_of_dice(state);

        //Lancer de dés
        AttackDice dice;
        dice.roll(nb_dice);
        std::vector<bool> result = dice.get_draw();
        state.set_attack_dice_draws({result});

        //On ne souhaite obtenir que des succès
        resolve_draw(result, state);
    }

    bool CastAction::resolve_draw(const std::vector<bool>& draw, GameState& state)
    {
        if (!spell) {
            return false;
        }

        const int nb_dice = spell->get_nb_of_dice(state);

        if (countSuccesses(draw) != nb_dice) {
            return false;
        }

        spell->execute(state);
        return true;
    }

    bool CastAction::can_apply(GameState& state) const
    {
        auto* sorcerer = dynamic_cast<Sorcerer*>(caster);
        if (!sorcerer || !spell) {
            return false;
        }

        RuleEngine rules;
        return rules.can_cast(*sorcerer, *spell, state);
    }
}


