#pragma once

#include "ot/game.h"

namespace ot {

inline constexpr int kExtensionApiVersion = 1;

struct ExtensionMetadata {
    string id;
    string name;
    string version;
    int apiVersion = kExtensionApiVersion;
    int priority = 0;
    vector<string> dependencies;
};

enum class ExtensionStatus {
    Applied,
    AppliedRetainActionRight,
    CommandError,
    RuleError
};

struct ExtensionResult {
    ExtensionStatus status = ExtensionStatus::Applied;
    string message;
};

class IActionExtension {
public:
    virtual ~IActionExtension() = default;
    virtual ExtensionMetadata metadata() const = 0;
    virtual vector<string> verbs() const = 0;
    virtual bool violationTolerant(const string& verb) const { (void)verb; return false; }

    // Pre-hooks are read-only and may reject an action before any mutation.
    virtual optional<ExtensionResult> beforeAction(const Game&, const string&, const ActionCommand&) const { return nullopt; }

    // Called only when this extension owns command.verb.
    virtual ExtensionResult execute(Game& game, const string& actor, const ActionCommand& command) const = 0;

    // Optional deterministic effect for a rule-illegal, violation-tolerant command.
    virtual bool applyIllegalEffect(Game&, const string&, const ActionCommand&, const string&) const { return false; }

    // Post-hooks observe the committed/provisional result without mutating it.
    virtual void afterAction(const Game&, const string&, const ActionCommand&, bool) const {}
};

class ExtensionRegistry {
    vector<shared_ptr<IActionExtension>> ordered_;
    map<string, shared_ptr<IActionExtension>> commandOwners_;
public:
    void registerExtension(shared_ptr<IActionExtension> extension);
    const vector<shared_ptr<IActionExtension>>& ordered() const;
    bool handles(const string& verb) const;
    bool violationTolerant(const string& verb) const;
    optional<ExtensionResult> beforeAction(const Game& game,const string& actor,const ActionCommand& command) const;
    ExtensionResult execute(Game& game,const string& actor,const ActionCommand& command) const;
    bool applyIllegalEffect(Game& game,const string& actor,const ActionCommand& command,const string& reason) const;
    void afterAction(const Game& game,const string& actor,const ActionCommand& command,bool violation) const;
};

} // namespace ot
