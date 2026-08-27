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
    const set<string> towerOneInside = {
        "t1", "t1:in", "t1:inside", "t1.in", "t1.inside",
        "tower1", "tower1:in", "tower1:inside", "tower1.in", "tower1.inside",
        "tower.1", "tower.1.in", "tower.1.inside", "tower:1", "tower:1:in", "tower:1:inside"
    };
    const set<string> towerOneOutside = {
        "t1:out", "t1:outside", "t1.out", "t1.outside", "t1-out",
        "tower1:out", "tower1:outside", "tower1.out", "tower1.outside",
        "tower.1.out", "tower.1.outside", "tower:1:out", "tower:1:outside"
    };
    if (towerOneInside.count(folded)) return Game::tower(1);
    if (towerOneOutside.count(folded)) return Game::towerOutside();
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

string resolveMovementTargetToken(const Game& game, const string& actor, string token) {
    const string direction=lower(trim(token));
    if(direction!="up"&&direction!="down"&&direction!="in"&&direction!="out")
        return resolveLocationToken(game,std::move(token));

    const Player& player=game.p(actor);
    const Location& here=game.loc(player.location);
    if(direction=="in"){
        if(here.kind==LocKind::HouseOutside)return Game::inside(here.house);
        if(here.kind==LocKind::TowerOutside)return Game::tower(1);
    }else if(direction=="out"){
        if(here.kind==LocKind::HouseInside)return Game::outside(here.house);
        if(here.kind==LocKind::TowerInside)return Game::towerOutside();
    }else if(direction=="up"){
        if(here.kind==LocKind::HouseInside)return Game::roof(here.house);
        if(here.kind==LocKind::TowerInside)return Game::tower(2);
        if(here.kind==LocKind::Tower&&here.towerFloor==2)return Game::tower(3);
    }else{
        if(here.kind==LocKind::HouseRoof)return Game::inside(here.house);
        if(here.kind==LocKind::Tower&&here.towerFloor==3)return Game::tower(2);
        if(here.kind==LocKind::Tower&&here.towerFloor==2)return Game::tower(1);
    }
    throw RuleError("Relative movement '"+direction+"' has no destination from "+player.location+".");
}

} // namespace ot
