#include "Team.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>

Team::Team() {}

Team::Team(std::string name)
{
    m_name = name;
}

std::string Team::getName()
{
    return m_name;
}

void Team::setName(std::string name)
{
    m_name = name;
}

// CSV line format: name,position,jersey,rating
void Team::loadTeam(std::ifstream& fin)
{
    m_roster.clear();

    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string name, posStr, jerseyStr, ratingStr;

        std::getline(ss, name, ',');
        std::getline(ss, posStr, ',');
        std::getline(ss, jerseyStr, ',');
        std::getline(ss, ratingStr, ',');

        if (name.empty() || posStr.empty() ||
            jerseyStr.empty() || ratingStr.empty()) {
            continue;
        }

        PlayerPosition pos = PlayerPosition::NUM_POSITIONS;
        if (posStr == "QB")      pos = PlayerPosition::QB;
        else if (posStr == "RB") pos = PlayerPosition::RB;
        else if (posStr == "WR") pos = PlayerPosition::WR;
        else if (posStr == "TE") pos = PlayerPosition::TE;
        else                     pos = PlayerPosition::NUM_POSITIONS;

        int jersey = std::stoi(jerseyStr);
        int rating = std::stoi(ratingStr);

        m_roster.emplace_back(name, pos, m_name, jersey, rating);
    }
}

Player* Team::getQB()
{
    for (auto& p : m_roster) {
        if (p.m_position == PlayerPosition::QB) return &p;
    }
    return nullptr;
}

Player* Team::getPlayer(Play play, int seed)
{
    std::vector<Player*> candidates;

    if (play == Play::PASSING) {
        for (auto& p : m_roster) {
            if (p.m_position == PlayerPosition::WR ||
                p.m_position == PlayerPosition::TE)
                candidates.push_back(&p);
        }
    } else {
        for (auto& p : m_roster) {
            if (p.m_position == PlayerPosition::RB ||
                p.m_position == PlayerPosition::QB ||
                p.m_position == PlayerPosition::TE)
                candidates.push_back(&p);
        }
    }

    if (candidates.empty()) return nullptr;

    int idx = observeUniformInt(0,
        static_cast<int>(candidates.size()) - 1, seed);
    return candidates[idx];
}

// probability of calling a PASSING play
double Team::calcPlayProb()
{
    double passRating = 0.0;
    double rushRating = 0.0;
    int passCount = 0;
    int rushCount = 0;

    for (auto& p : m_roster) {
        if (p.m_position == PlayerPosition::WR ||
            p.m_position == PlayerPosition::TE) {
            passRating += p.m_rating;
            passCount++;
        }
        if (p.m_position == PlayerPosition::RB ||
            p.m_position == PlayerPosition::QB ||
            p.m_position == PlayerPosition::TE) {
            rushRating += p.m_rating;
            rushCount++;
        }
    }

    if (passCount == 0 || rushCount == 0) return 0.5;

    passRating /= passCount;
    rushRating /= rushCount;

    return passRating / (passRating + rushRating);
}

// simulate a single possession for this team
void Team::simulatePossession(Scoreboard* sb)
{
    if (!sb) return;

    Player* qb = getQB();
    if (!qb) return;

    sb->current_down = 1;
    sb->yards_to_go  = 10;   // start 10 yards from end zone

    int seed = 100;          // deterministic base

    while (sb->current_down <= 4 && sb->yards_to_go > 0) {

        double p_pass = calcPlayProb();
        bool choosePass = observeBernoulli(p_pass, seed++);

        if (choosePass) {
            Player* receiver = getPlayer(Play::PASSING, seed++);
            if (receiver) {
                qb->execPassingPlay(receiver, sb, seed++);
            }
        } else {
            Player* runner = getPlayer(Play::RUSHING, seed++);
            if (runner) {
                qb->execRushingPlay(runner, sb, seed++);
            }
        }

        // if touchdown scored, yards_to_go will be 0
        if (sb->yards_to_go <= 0) break;

        sb->current_down++;
    }
}

void Team::displayTeamStats() const
{
    for (const auto& p : m_roster) {

        std::cout << p.m_name
                  << " | TD=" << p.m_game_stats.num_touchdowns
                  << ", Pass=" << p.m_game_stats.num_pass_completions
                  << "/" << p.m_game_stats.num_pass_attempts
                  << ", PY=" << p.m_game_stats.yards_passing
                  << ", RushAtt=" << p.m_game_stats.num_rush_attempts
                  << ", RY=" << p.m_game_stats.yards_rushing
                  << "\n";
    }
}

// choose an opponent name from team_names that is not this team
std::string Team::chooseOpponent(std::vector<std::string>& team_names,
                                 int seed)
{
    std::vector<std::string> candidates;
    for (const auto& n : team_names) {
        if (n != m_name) candidates.push_back(n);
    }
    if (candidates.empty()) return "";

    int idx = observeUniformInt(
        0, static_cast<int>(candidates.size()) - 1, seed);
    return candidates[idx];
}

// print players; return error if nothing to show
Error Team::displayPlayers() const
{
    if (m_roster.empty()) {
        return Error::MISSING;
    }

    for (const auto& p : m_roster) {
        std::string posStr;
        switch (p.m_position) {
        case PlayerPosition::QB: posStr = "QB"; break;
        case PlayerPosition::RB: posStr = "RB"; break;
        case PlayerPosition::WR: posStr = "WR"; break;
        case PlayerPosition::TE: posStr = "TE"; break;
        default: posStr = "NA"; break;
        }

        std::cout << p.m_name << "," << posStr << ","
                  << p.m_jersey_number << "," << p.m_rating << "\n";
    }

    return Error::SUCCESS;
}

// add a player through user commands
Error Team::addPlayer(const std::string& name,
                      const std::string& str_position,
                      int jersey_number,
                      int rating)
{
    if (name.empty() || jersey_number < 0 || rating < 0)
        return Error::INVALID;

    PlayerPosition pos;
    if (str_position == "QB")      pos = PlayerPosition::QB;
    else if (str_position == "RB") pos = PlayerPosition::RB;
    else if (str_position == "WR") pos = PlayerPosition::WR;
    else if (str_position == "TE") pos = PlayerPosition::TE;
    else                           return Error::INVALID;

    // jersey must be unique
    for (const auto& p : m_roster) {
        if (p.m_jersey_number == jersey_number)
            return Error::UNAVAILABLE;
    }

    // enforce roster limits: 1 QB, 2 RB, 2 WR, 1 TE
    int qb = 0, rb = 0, wr = 0, te = 0;
    for (const auto& p : m_roster) {
        switch (p.m_position) {
        case PlayerPosition::QB: qb++; break;
        case PlayerPosition::RB: rb++; break;
        case PlayerPosition::WR: wr++; break;
        case PlayerPosition::TE: te++; break;
        default: break;
        }
    }

    if (pos == PlayerPosition::QB  && qb >= 1) return Error::UNAVAILABLE;
    if (pos == PlayerPosition::RB  && rb >= 2) return Error::UNAVAILABLE;
    if (pos == PlayerPosition::WR  && wr >= 2) return Error::UNAVAILABLE;
    if (pos == PlayerPosition::TE  && te >= 1) return Error::UNAVAILABLE;

    m_roster.emplace_back(name, pos, m_name, jersey_number, rating);
    return Error::SUCCESS;
}


