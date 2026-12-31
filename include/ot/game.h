#pragma once
#include "ot/audit.h"
#include "ot/model.h"
#include "ot/util.h"
namespace ot {
class Game {
public:
    map<string,Location> locations;
    map<string,DoorState> doors;
    map<string,WindowState> windows;
    map<string,Player> players;
    map<string,vector<Item>> ground;
    AuditLog log;
    int nextItemId=1;
    int turn=1;
    Phase phase=Phase::Standard;
    CompatState compat;
    DogWindow dogWindow;
    FlyWindow flyWindow;
    int peaceUntil=0,rainUntil=0;
    bool peaceActive() const{return turn<=peaceUntil;}
    bool rainActive() const{return turn<=rainUntil;}
    bool highGround(const string& at) const;
    void kneel(const string& name);
    void pray(const string& name,const string& effect);
    void applyPrayer(Player& q,const string& effect);
    PendingViolation pendingViolation;
    PendingDqReview pendingDqReview;
    ReportCase reportCase;
    bool administratorDqReviewEnabled=false;
    bool automaticThirdStrikeResolved=false;

    Game() = default;
    static vector<PlayerSeed> uniformRoster(const vector<pair<string,string>>& roster,double hp);
    static vector<PlayerSeed> seededRoster(const vector<tuple<string,string,double>>& roster);
    Game(const vector<PlayerSeed>& roster);
    Game(const vector<tuple<string,string,double>>& roster);
    Game(const vector<pair<string,string>>& roster,double hp=4);

    WorldSnapshot worldSnapshot() const;
    void restoreWorld(const WorldSnapshot& s);

    static string inside(const string& h);
    static string roof(const string& h);
    static string outside(const string& h);
    static string tower(int f);
    static string towerOutside();

    Item makeItem(ItemKind k);

    Player& p(const string& n);
    const Player& p(const string& n) const;
    const Location& loc(const string& k) const;

    vector<string> playerNames() const;

    void addHouse(const string& h);
    void addTower();

    void requireAlive(Player& q);
    void requireAwake(Player& q);

    void breakAimUnlessCompatible(Player& q, const string& action);
    Player& beginAction(const string& name, const string& action, bool allowStunned=false);
    void finishAction(Player& q, const string& action);

    void checkDeath(Player& q);

    void disqualifyIfThird(Player& q);

    void addViolation(Player& q);

    Item& item(Player& q, int id);
    const Item& item(const Player& q, int id) const;
    void eraseItem(Player& q, int id);

    vector<string> damagePositions(const string& attacker,const vector<string>& targets,double damage=1);
    vector<string> damagePosition(const string& attacker,const string& target,double damage=1);
    bool hasDamageablePlayersAt(const string& attacker,const string& target) const;

    void applyStun(Player& q, int d);

    bool groundAccessible(const Location& a,const Location& b) const;
    bool canMove(const string& a,const string& b) const;
    optional<string> walkDestination(const string& from,const string& requested) const;
    void expireReactions(const string& actor);
    bool canJump(const string& a,const string& b) const;

    void requireNearDoor(const Player& q,const string& h) const;

    void openDoor(const string& name,const string& h);
    void closeDoor(const string& name,const string& h);
    void lockDoor(const string& name,const string& h);

    void moveImpl(const string& name,const string& dst,optional<Intent> violationIntent);
    void move(const string& name,const string& dst);
    void ordinaryMove(const string& name,const string& dst);
    void deliberateMove(const string& name,const string& dst);
    void jump(const string& name,const string& dst);
    void recordRevokedViolation(const string& name,Intent intent,const string& operation,const string& reason);
    void recordPositionViolation(const string& name,Intent intent,const string& operation,const string& before,const string& after,shared_ptr<WorldSnapshot> snapshot=nullptr);
    void recordProvisionalViolation(const string& name,Intent intent,const string& operation,const WorldSnapshot& before,bool selfPositionOnly,const string& reason);
    void jump31(const string& name);
    void wake(const string& name);

    Item& getKnife(const string& name,optional<KnifeMode> choice={});
    Item& getGun(const string& name);
    Item& getBullet(const string& name);

    void convertKnife(const string& name,int id);

    Item& combineAP(const string& name,int a,int b);

    void loadGun(const string& name,int gid,int bid);

    void dropItems(const string& name,const vector<int>& ids);
    void pickupAll(const string& name);
    void steal(const string& name,const string& target,int id);

    void cultivate(const string& name,optional<KnifeMode> reward);

    void knifeAttack(const string& name,int id);
    void selfAttack(const string& name,int id);
    void suplex(const string& name);
    void pullDown(const string& name,const string& target);

    bool remoteGeometry(ItemKind k,const Location& s,const Location& d) const;
    bool houseEntryPath(const Location& dst, ItemKind k, const string& pen) const;

    void aim(const string& name,int wid,const string& target,const string& pen="");

    void aimStructure(const string&,int,const string&,const string&);

    void consumeAmmo(Item& g,AmmoType a);

    void fireGun(const string& name,int gid,AmmoType ammo);

    void fireKnife(const string& name,int kid);

    void dog(const string& name);
    void fly(const string& name,const string& destination);

    void rollbackPendingEffect(const PendingViolation& v);

    bool finalizeThirdStrikeIfNeeded();

    DqReviewResult resolvePendingDqReview(DqReviewDecision decision);

    bool settleViolationEffect(const PendingViolation& v);
    optional<CallbackResult> exOfficioIfNeeded();

    bool eligibleBeforeCorrection(const string& player) const;
    void falseReport(const string& reporter,const string& accused);

    void report(const string& reporter,const string& accused);
    void claimReport(optional<string> challenger);
private:
    void judgeReport(const string& filer,const string& accused,const string& reporter);
public:

    static int rps(Throw a,Throw b);

    void resolveReport(bool reporterWon);

    Hearing answerReport(const string& response);

    Hearing adjudicationRound(int res,const string& reporterGesture,const string& accusedGesture);

    Hearing pointRound(Throw reporterThrow,Throw accusedThrow);

    string compatExpected() const;
    void compatAction(const string& actor,const string& token);
    void refuseCompat(const string& actor);

    optional<string> winnerTeam() const;

    string aimText(const Player& q) const;

    string publicState() const;
};
} // namespace ot
