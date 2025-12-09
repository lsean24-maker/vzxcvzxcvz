#include "Player.h"
#include <random>

// Default constructor – all defaults already in header
Player::Player() {}

// Full constructor
Player::Player(std::string name,
               PlayerPosition position,
               std::string team_name,
               int jersey_number,
               int rating)
{
    m_name         = name;
    m_position     = position;
    m_team_name    = team_name;
    m_jersey_number = jersey_number;
    m_rating       = rating;
    // m_game_stats already value-initialized
}

// Passing play:
//  - this = QB
//  - receiver = WR/TE
//  - updates both players' stats and the scoreboard
bool Player::execPassingPlay(Player* receiver, Scoreboard* sb, int seed)
{
    if (!receiver || !sb) return false;

    // Bernoulli parameter
    double p_pass = (m_rating + receiver->m_rating) / 300.0;
    if (p_pass < 0.0) p_pass = 0.0;
    if (p_pass > 1.0) p_pass = 1.0;

    bool success = observeBernoulli(p_pass, seed);

    // attempts
    m_game_stats.num_pass_attempts++;
    receiver->m_game_stats.num_pass_attempts++;

    if (!success) {
        // unsuccessful pass: no yards, no TD
        return false;
    }

    // completions
    m_game_stats.num_pass_completions++;
    receiver->m_game_stats.num_pass_completions++;

    // yards 1–10 (uniform)
    int yards = observeUniformInt(1, 10, seed + 1);
    if (yards < 0) yards = 0;

    m_game_stats.yards_passing   += yards;
    receiver->m_game_stats.yards_passing += yards;

    // touchdown if we gained enough yards
    if (yards >= sb->yards_to_go) {
        int& team_score = (sb->possession == "away") ? sb->away_score
                                                     : sb->home_score;
        team_score += 6;
        m_game_stats.num_touchdowns++;
        receiver->m_game_stats.num_touchdowns++;
    }

    // reduce yards_to_go but keep non-negative
    if (yards > sb->yards_to_go) yards = sb->yards_to_go;
    sb->yards_to_go -= yards;
    if (sb->yards_to_go < 0) sb->yards_to_go = 0;

    return true;
}

// Rushing play:
//  - this = QB (play-caller)
//  - back = RB / QB / TE who actually rushes
bool Player::execRushingPlay(Player* back, Scoreboard* sb, int seed)
{
    if (!back || !sb) return false;

    double p_run = (m_rating + back->m_rating) / 300.0;
    if (p_run < 0.0) p_run = 0.0;
    if (p_run > 1.0) p_run = 1.0;

    bool success = observeBernoulli(p_run, seed);

    back->m_game_stats.num_rush_attempts++;

    if (!success) {
        return false;
    }

    // yards 1–5 (uniform)
    int yards = observeUniformInt(1, 5, seed + 1);
    if (yards < 0) yards = 0;

    back->m_game_stats.yards_rushing += yards;

    if (yards >= sb->yards_to_go) {
        int& team_score = (sb->possession == "away") ? sb->away_score
                                                     : sb->home_score;
        team_score += 6;
        back->m_game_stats.num_touchdowns++;
    }

    if (yards > sb->yards_to_go) yards = sb->yards_to_go;
    sb->yards_to_go -= yards;
    if (sb->yards_to_go < 0) sb->yards_to_go = 0;

    return true;
}

// ====== Helper RNG functions (free functions) ======

bool observeBernoulli(double p, int seed)
{
    // simple deterministic RNG with <random>
    std::mt19937 gen(static_cast<unsigned>(seed));
    std::bernoulli_distribution dist(p);
    return dist(gen);
}

int observeUniformInt(int min, int max, int seed)
{
    if (max < min) std::swap(min, max);
    std::mt19937 gen(static_cast<unsigned>(seed));
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

