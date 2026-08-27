#pragma once
#include "ot/common.h"
namespace ot {
struct AuditEntry {uint64_t sequence=0;string eventId;string timestampUtc;int turn=1;string message;bool publicVisible=true;};
class AuditLog {
    string matchId_; vector<AuditEntry> entries_; uint64_t nextSequence_=1; int currentTurn_=1;
public:
    AuditLog(); void setTurn(int turn); const string& matchId() const; void push_back(const string& message,bool publicVisible=true); size_t size() const; bool empty() const;
    bool isPublic(size_t i) const; string format(size_t i) const; string operator[](size_t i) const; string back() const; const vector<AuditEntry>& entries() const;
};
struct AuditOperation {uint64_t sequence=0;string operationId;string receivedAtUtc;string completedAtUtc;int turn=1;string promptContext;string actor;string rawInput;string normalizedInput;string classification="unclassified";string outcome="pending";string detail;bool actionRightConsumed=false;string beforeStateFingerprint;string afterStateFingerprint;vector<string> relatedEventIds;};
class OperationAudit {
    string matchId_; vector<AuditOperation> operations_; uint64_t nextSequence_=1;
public:
    explicit OperationAudit(string matchId); size_t begin(int turn,const string& prompt,const string& actor,const string& raw,const string& normalized,const string& beforeFingerprint);
    void complete(size_t index,const string& classification,const string& outcome,const string& detail,bool consumed,const string& afterFingerprint,const vector<string>& eventIds);
    const vector<AuditOperation>& operations() const; size_t size() const;
};
} // namespace ot
