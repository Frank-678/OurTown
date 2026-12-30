#pragma once
#include "ot/auth.h"
#include "ot/extension.h"
#include "ot/game.h"
#include "ot/version.h"
namespace ot {
class Terminal {
    Game game;
    OperationAudit operationAudit;
    optional<string> actionActor;
    vector<Game> undoStack;
    bool quit=false;
    string lastActionOutcome="unknown";
    string lastActionDetail;
    shared_ptr<ExtensionRegistry> extensions;
    optional<UserSession> userSession;
    bool administratorReviewOpen=false;

    struct ActiveInputAudit {size_t index=0;size_t eventStart=0;};
    struct CheckResult {string outcome;string detail;};

    void spendRight(const Game& beforeAction,const Game& undoState,const string& actor);
    string auditStateFingerprint() const;

    ActiveInputAudit beginAuditedInput(const string& prompt,const string& actor,const string& raw);

    void completeAuditedInput(const ActiveInputAudit& active,const string& classification,const string& outcome,const string& detail,bool consumed);

    static optional<string> checkPayload(const string& line);

    CheckResult runCheck(const string& expression,optional<string> contextualActor) const;
    bool isViolationTolerantVerb(const string& verb) const;
    static bool isAdministratorReviewRequest(const vector<string>& parts);
    void openAdministratorReview();
    void printAdministratorReviewHelp() const;
    void printUserHistory(int n=20) const;
    filesystem::path saveUserHistory() const;
public:
    explicit Terminal(Game g,optional<string> initialActor=nullopt,shared_ptr<ExtensionRegistry> extensionRegistry={},optional<UserSession> authenticatedUser=nullopt);
    const Game& inspectGame() const;
    optional<string> currentActionActor() const;
    const vector<AuditOperation>& inspectOperations() const;

    static bool isMeta(const string& c);
    static bool isViolationVerb(const string& c);
    const shared_ptr<ExtensionRegistry>& extensionRegistry() const;

    string resolvePlayer(string t) const;
    string resolveHouse(string t) const;

    string resolveLocation(string t) const;

    string resolveMovementTarget(const string& actor,string t) const;

    static AmmoType parseAmmo(string t);
    static KnifeMode parseKnifeMode(string t);
    static Throw parseThrow(string t);

    int resolveItem(const string& actor,string tok,optional<ItemKind> kind=nullopt,optional<KnifeMode> km=nullopt,optional<AmmoType> at=nullopt) const;

    string adjacentHouse(const string& actor) const;

    int defaultAimedWeapon(const string& actor) const;

    vector<int> firstItems(const string& actor,ItemKind kind,int count,optional<KnifeMode> km=nullopt,optional<AmmoType> at=nullopt) const;

    string defaultPullTarget(const string& actor) const;

    void requireParameterDefaults(const string& actor,const string& omitted) const;

    static bool isCompatWord(const string& t);
    static string compatWord(string t);

    ActionCommand normalizeAction(string line) const;

    void printHelp() const;

    void printLanguage() const;

    void printMap() const;
    void printDefaultSettings() const;
    void printMe(const string& a) const;
    void printLog(int n=20) const;
    void printQuery(const vector<string>& parts) const;

    bool meta(const vector<string>& parts);

    bool grant(const string& actor);
    string boardInput(const string& input,bool preview);

    bool forceViolationEffect(const string& actor,const ActionCommand& command);

    bool executeAction(const string& actor,string line);

    void resolveAdministratorDqReview(string line);

    Hearing parseReportGlobal(string line);

    void applyRestoredActionRight();

    void showCompleteAuditLog() const;

    filesystem::path saveAuditLog(filesystem::path target) const;

    void offerEndLogActions();

    void run();
};
} // namespace ot
