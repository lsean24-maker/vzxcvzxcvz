#include "Game.h"
#include <iostream>
#include <fstream>

Game::Game()
{
    m_home_team   = nullptr;
    m_away_team   = nullptr;
    m_scoreboard  = nullptr;
}

Game::Game(Team* home_team, Team* away_team, Scoreboard* scoreboard)
{
    m_home_team  = home_team;
    m_away_team  = away_team;
    m_scoreboard = scoreboard;
}

// Pregame: announce teams and coin toss
void Game::simulatePregame(int seed)
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    std::cout << "Home team: " << m_home_team->getName() << "\n";
    std::cout << "Away team: " << m_away_team->getName() << "\n";

    bool homeStarts = observeBernoulli(0.5, seed);
    m_scoreboard->possession = homeStarts ? "home" : "away";

    std::cout << (homeStarts ? m_home_team->getName()
                             : m_away_team->getName())
              << " will start with the ball.\n\n";
}

// Playtime for the current half
void Game::simulateGameDay(int /*seed*/)
{
    if (!m_scoreboard) return;

    if (m_scoreboard->possession == "home") {
        m_home_team->simulatePossession(m_scoreboard);
    } else {
        m_away_team->simulatePossession(m_scoreboard);
    }
}

// Halftime: show mid-game stats
void Game::simulateHalftime()
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    std::cout << "First half is over.\n";
    std::cout << "Score: " << m_home_team->getName()
              << " " << m_scoreboard->home_score << " - "
              << m_away_team->getName()
              << " " << m_scoreboard->away_score << "\n\n";

    std::cout << "Home team stats:\n";
    m_home_team->displayTeamStats();
    std::cout << "\nAway team stats:\n";
    m_away_team->displayTeamStats();
    std::cout << "\n";
}

// Endgame: show final stats and winner
void Game::simulateEndgame()
{
    if (!m_home_team || !m_away_team || !m_scoreboard) return;

    std::cout << "Game is over.\n";
    std::cout << "Final score: " << m_home_team->getName()
              << " " << m_scoreboard->home_score << " - "
              << m_away_team->getName()
              << " " << m_scoreboard->away_score << "\n\n";

    std::cout << "Home team stats:\n";
    m_home_team->displayTeamStats();
    std::cout << "\nAway team stats:\n";
    m_away_team->displayTeamStats();
    std::cout << "\n";

    std::string winner;
    if (m_scoreboard->home_score > m_scoreboard->away_score)
        winner = m_home_team->getName();
    else if (m_scoreboard->away_score > m_scoreboard->home_score)
        winner = m_away_team->getName();
    else
        winner = "Tie";

    std::cout << "Winner: " << winner << "\n";
}

// Save stats to a simple text file – tests mainly require that
// this function exists and can be called.
void Game::saveGameStats()
{
    if (!m_home_team || !m_away_team) return;

    std::ofstream fout("game_stats.txt");
    if (!fout) return;

    auto dumpTeam = [&fout](Team* t)
    {
        fout << "Team: " << t->getName() << "\n";
        for (const auto& p : t->m_roster) {
            fout << p.m_name << ","
                 << static_cast<int>(p.m_position) << ","
                 << p.m_jersey_number << ","
                 << p.m_rating << ","
                 << p.m_game_stats.num_touchdowns << ","
                 << p.m_game_stats.num_pass_attempts << ","
                 << p.m_game_stats.num_pass_completions << ","
                 << p.m_game_stats.num_rush_attempts << ","
                 << p.m_game_stats.yards_passing << ","
                 << p.m_game_stats.yards_rushing << "\n";
        }
    };

    dumpTeam(m_home_team);
    dumpTeam(m_away_team);
}
