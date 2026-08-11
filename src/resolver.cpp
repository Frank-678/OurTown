#include "ot/resolver.h"

namespace ot {

string resolvePlayerToken(const Game& game, string token) {
    token = trim(token);
    if (!token.empty() && token[0] == '@') token = token.substr(1);
    if (game.players.count(token)) return token;
    const string folded = lower(token);
    for (const auto& [name, _] : game.players)
        if (lower(name) == folded) return name;
    throw CommandError("Unknown player: " + token);
}

string resolveHouseToken(const Game& game, string token) {
    token = trim(token);
    if (!token.empty() && token[0] == '^') token = token.substr(1);
    string folded = lower(token);
    for (const string suffix : {".door", "/door", ".house", "/house"}) {
        if (folded.size() > suffix.size() && folded.rfind(suffix) == folded.size() - suffix.size()) {
            token = token.substr(0, token.size() - suffix.size());
            folded = lower(token);
            break;
        }
    }
    if (game.players.count(token)) return token;
    for (const auto& [name, _] : game.players)
        if (lower(name) == folded) return name;
    throw CommandError("Unknown house: " + token);
}

string resolveLocationToken(const Game& game, string token) {
    token = trim(token);
    if (!token.empty() && token[0] == '^') token = token.substr(1);
    string folded = lower(token);
    replace(folded.begin(), folded.end(), '/', ':');
    if (game.locations.count(token)) return token;
    if (game.locations.count(folded)) return folded;
    if (folded == "t1" || folded == "tower1" || folded == "tower.1" || folded == "tower:1") return Game::tower(1);
    if (folded == "t2" || folded == "tower2" || folded == "tower.2" || folded == "tower:2") return Game::tower(2);
    if (folded == "t3" || folded == "tower3" || folded == "tower.3" || folded == "tower:3") return Game::tower(3);
    if (folded == "arena" || folded == "church") return folded;
    for (const auto& [house, _] : game.players) {
        const string base = lower(house);
        const set<string> inside = {base, base + ":in", base + ":inside", base + ".in", base + ".inside"};
        const set<string> outside = {base + ":out", base + ":outside", base + ".out", base + ".outside", base + "-out"};
        const set<string> roof = {base + ":roof", base + ".roof", base + ":r", base + ".r"};
        if (inside.count(folded)) return Game::inside(house);
        if (outside.count(folded)) return Game::outside(house);
        if (roof.count(folded)) return Game::roof(house);
    }
    throw CommandError("Unknown location: " + token + ". Use 'map'.");
}

} // namespace ot
