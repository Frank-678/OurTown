#pragma once
#include "ot/common.h"
namespace ot {
struct RuleError : runtime_error { using runtime_error::runtime_error; };
struct CommandError : runtime_error { using runtime_error::runtime_error; };
struct MarkedLegalError : CommandError { using CommandError::CommandError; };

enum class DoorState { Open, Closed, Locked, Destroyed };
enum class WindowState { Intact, Destroyed };
enum class KnifeMode { Normal, Flying };
enum class AmmoType { Normal, AP };
enum class ItemKind { Knife, Gun, Bullet, Wand };
enum class LocKind { HouseInside, HouseRoof, HouseOutside, TowerInside, TowerOutside, Tower, Open };
enum class Intent { Accidental, Deliberate };
enum class Phase { Compatibility, Standard };
enum class Throw { Rock, Paper, Scissors };

struct LanguageOptions {
    bool parameterDefaults=true;
};

struct PlayerSeed {
    string name;
    string team;
    double hp=4;
    LanguageOptions language;
    bool termsAccepted=true;
    // The player did not accept the term, but an administrator explicitly
    // waived the otherwise mandatory pre-match DQ.
    bool termsAdminOverride=false;
};


string doorName(DoorState);
string windowName(WindowState);
string knifeName(KnifeMode);
string ammoName(AmmoType);
string intentName(Intent);
string throwName(Throw);

struct Location {
    string key;
    LocKind kind{};
    int z=1;
    string house;
    int towerFloor=0;
    string projection;
    bool remoteAllowed() const { return kind != LocKind::HouseInside; }
};

struct Item {
    int id=0;
    ItemKind kind=ItemKind::Knife;
    KnifeMode knifeMode=KnifeMode::Normal;
    AmmoType ammoType=AmmoType::Normal;
    vector<AmmoType> loaded;

    string label() const {
        ostringstream o;
        if (kind==ItemKind::Knife) o << "knife#" << id << ":" << knifeName(knifeMode);
        else if (kind==ItemKind::Gun) {
            o << "gun#" << id << "[";
            for(size_t i=0;i<loaded.size();++i){if(i)o<<",";o<<ammoName(loaded[i]);}
            o << "]";
        } else if (kind==ItemKind::Bullet) o << "bullet#" << id << ":" << ammoName(ammoType);
        else o << "wand#" << id;
        return o.str();
    }
};

struct Aim {
    ItemKind weaponKind=ItemKind::Gun;
    int weaponId=0;
    string target;
    string penetrate; // "", "door", "window"
};

struct Player {
    string name;
    string team;
    double hp=4;
    double initialHp=4;
    string location;
    int stun=0;
    int stunCap=3;
    int violations=0;
    vector<Item> inventory;
    optional<Aim> aim;
    int cultivationCount=0;
    int prayer=0; // 1 after kneeling, 2/3 after first/second prayer
    bool alive=true;
    bool disqualified=false;
    bool absent=false;
    bool termsAccepted=true;
    bool termsAdminOverride=false;
    LanguageOptions language;
    string lastOwnAction;
    int knifeRun=0; // 0: ordinary, 1: forced flying, 2: player's choice (saturated)
    KnifeMode nextKnife(optional<KnifeMode> choice={}) const {
        if(knifeRun==0)return KnifeMode::Normal;
        if(knifeRun==1)return KnifeMode::Flying;
        return choice.value_or(KnifeMode::Normal);
    }

    bool raw() const { return inventory.empty(); }
};

struct DogWindow {
    bool active=false;
    string owner;
    string intruder;
    string house;
    int openedAfterTurn=0;
};

struct FlyWindow {
    bool active=false;
    string owner;
    int dogTurn=0;
};

struct CompatState {
    int step=0; // 0 small-knife, 1 rush-home, 2 pants, 3 finish
    string lastContributor;
};

struct WorldSnapshot {
    map<string,DoorState> doors;
    map<string,WindowState> windows;
    map<string,Player> players;
    map<string,vector<Item>> ground;
    int nextItemId=1;
    Phase phase=Phase::Standard;
    CompatState compat;
    DogWindow dogWindow;
    FlyWindow flyWindow;
    int peaceUntil=0,rainUntil=0;
};

struct PendingViolation {
    bool active=false;
    string accused;
    Intent intent=Intent::Deliberate;
    string type; // currently: self_teleport
    string beforeLocation;
    string afterLocation;
    bool canKeep=false;
    int turn=0;
    shared_ptr<WorldSnapshot> beforeWorld;
    bool effectApplied=false;
    string operation;
};

enum class Hearing { Pending, Admitted, Forfeit, ReporterWon, AccusedWon };

struct ReportCase {
    bool active=false;
    string reporter;
    string accused;
    Intent intent=Intent::Deliberate;
    PendingViolation violation;
    int rounds=0;
    int reporterWins=0;
    int accusedWins=0;
    bool deathMode=false;
    bool offering=false;
};

struct CallbackResult {
    string accused;
    Intent intent=Intent::Accidental;
};

enum class DqReviewReason { ThirdViolation };

enum class DqReviewDecision { Confirm, KeepPriorStep, RetryPriorStep };

struct PendingDqReview {
    bool active=false;
    DqReviewReason reason=DqReviewReason::ThirdViolation;
    string player;
    PendingViolation violation;
};

struct DqReviewResult {
    DqReviewDecision decision=DqReviewDecision::Confirm;
    string player;
    int triggeringTurn=0;
};

struct ActionCommand {
    string verb;
    vector<string> args;
    bool deliberate=false;
    string canonical() const {
        string out=verb;
        for(const auto& arg:args) out += " " + arg;
        return out;
    }
};


} // namespace ot
