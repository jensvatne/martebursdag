#pragma once

enum class SpecialEffect {
    None,
    Protect,
    //claude: more moves
    // Fire Red effects the Simulator handles itself (data/test_movesv2.txt, column special_effect)
    MultiHit, DoubleHit,                        // 2-5 hits / 2 hits
    FixedDamage, LevelDamage, SuperFang,        // power = damage / damage = user's level / half the target's HP
    Endeavor, OHKO, FalseSwipe,
    Flail, Magnitude, LowKick, Revenge,         // power worked out in battle
    Explosion, CrashOnMiss, TriAttack, Recharge,
    Rampage, TwoTurn, SkullBash, SemiInvulnerable, // moves that take over the next turn(s)
    FocusEnergy, Trap, LeechSeed, Disable, Rest, Haze,
    LightScreen, Reflect, Mist, Safeguard,
    BellyDrum, DreamEater, Curse, Foresight, FakeOut, Yawn, Spite,
    ChargeUp, MudSport, WaterSport, Refresh, HealBell, Ingrain,
    Teleport, Roar, Transform, Splash,
    Fail                                        // only works in double battles (Helping Hand, Follow Me)
    //claude: more moves done
};

class Pokemon;

bool protectConsecutiveChance (Pokemon& pokemon);
