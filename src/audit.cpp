#include "ot/audit.h"
#include "ot/util.h"
namespace ot {
AuditLog::AuditLog():matchId_(newMatchId()){}
void AuditLog::setTurn(int turn){currentTurn_=turn;} const string& AuditLog::matchId() const{return matchId_;}
void AuditLog::push_back(const string& message,bool publicVisible){uint64_t seq=nextSequence_++;ostringstream id;id<<matchId_<<"-EVT-"<<setw(8)<<setfill('0')<<seq;entries_.push_back({seq,id.str(),utcTimestampNow(),currentTurn_,message,publicVisible});}
size_t AuditLog::size() const{return entries_.size();} bool AuditLog::empty() const{return entries_.empty();}
bool AuditLog::isPublic(size_t i) const{return entries_.at(i).publicVisible;}
string AuditLog::format(size_t i) const{const auto& e=entries_.at(i);ostringstream o;o<<'['<<e.timestampUtc<<"] [match_id="<<matchId_<<"] [event_id="<<e.eventId<<"] [turn_id=TURN-"<<setw(6)<<setfill('0')<<e.turn<<"] "<<e.message;return o.str();}
string AuditLog::operator[](size_t i) const{return format(i);} string AuditLog::back() const{return format(entries_.size()-1);} const vector<AuditEntry>& AuditLog::entries() const{return entries_;}
OperationAudit::OperationAudit(string matchId):matchId_(std::move(matchId)){}
size_t OperationAudit::begin(int turn,const string& prompt,const string& actor,const string& raw,const string& normalized,const string& beforeFingerprint){uint64_t seq=nextSequence_++;ostringstream id;id<<matchId_<<"-OP-"<<setw(8)<<setfill('0')<<seq;operations_.push_back({seq,id.str(),utcTimestampNow(),"",turn,prompt,actor,raw,normalized,"unclassified","pending","",false,beforeFingerprint,"",{}});return operations_.size()-1;}
void OperationAudit::complete(size_t index,const string& classification,const string& outcome,const string& detail,bool consumed,const string& afterFingerprint,const vector<string>& eventIds){auto& op=operations_.at(index);if(!op.completedAtUtc.empty())return;op.completedAtUtc=utcTimestampNow();op.classification=classification;op.outcome=outcome;op.detail=detail;op.actionRightConsumed=consumed;op.afterStateFingerprint=afterFingerprint;op.relatedEventIds=eventIds;}
const vector<AuditOperation>& OperationAudit::operations() const{return operations_;} size_t OperationAudit::size() const{return operations_.size();}
} // namespace ot
