#include "ot/game.h"
namespace ot {

void Game::recordRevokedViolation(const string& name,Intent intent,const string& operation,const string& reason){
        Player& q=p(name);
        pendingViolation={true,name,intent,"no_effect_attempt",q.location,q.location,false,turn,nullptr,false,operation};
        log.push_back(name+" issues "+(intent==Intent::Deliberate?"cheat ":"")+operation+"; "+intentName(intent)+" violation recorded. No deterministic effect could be applied. Rule: "+reason);
        finalizeThirdStrikeIfNeeded();
    }

void Game::recordPositionViolation(const string& name,Intent intent,const string& operation,const string& before,const string& after,shared_ptr<WorldSnapshot> snapshot){
        if(!snapshot)snapshot=make_shared<WorldSnapshot>(worldSnapshot());
        Player& q=p(name);q.location=after;
        pendingViolation={true,name,intent,"self_teleport",before,after,before!=after,turn,std::move(snapshot),true,operation};
        log.push_back(name+" issues "+(intent==Intent::Deliberate?"cheat ":"")+operation+"; "+intentName(intent)+" self-position effect provisionally applied: "+before+" -> "+after+".");
        finalizeThirdStrikeIfNeeded();
    }

void Game::recordProvisionalViolation(const string& name,Intent intent,const string& operation,const WorldSnapshot& before,bool selfPositionOnly,const string& reason){
        Player& q=p(name);bool positionChanged=before.players.at(name).location!=q.location;
        pendingViolation={true,name,intent,selfPositionOnly?"self_teleport":"provisional_operation",before.players.at(name).location,q.location,positionChanged,turn,make_shared<WorldSnapshot>(before),true,operation};
        log.push_back(name+" issues "+(intent==Intent::Deliberate?"cheat ":"")+operation+"; "+intentName(intent)+" violation effect is provisional. Rule: "+reason);
        finalizeThirdStrikeIfNeeded();
    }

void Game::rollbackPendingEffect(const PendingViolation& v){
        if(!v.active||!v.effectApplied)return;
        if(v.beforeWorld){restoreWorld(*v.beforeWorld);log.push_back("Provisional illegal effect rolled back from snapshot: "+v.operation+".");return;}
        if(v.type=="self_teleport"&&players.count(v.accused)){Player& q=players[v.accused];q.location=v.beforeLocation;log.push_back("Illegal self-teleport effect rolled back: "+v.accused+" -> "+v.beforeLocation+".");}
    }

bool Game::finalizeThirdStrikeIfNeeded(){
        if(!pendingViolation.active||pendingDqReview.active||p(pendingViolation.accused).violations!=2)return false;
        if(!administratorDqReviewEnabled){
            PendingViolation violation=pendingViolation;pendingViolation={};
            rollbackPendingEffect(violation);Player& accused=p(violation.accused);addViolation(accused);disqualifyIfThird(accused);
            log.push_back("Automatic third-strike DQ: administrator DQ review is disabled; "+violation.accused+" reaches V=3, is disqualified, and the triggering operation is rolled back.");
            automaticThirdStrikeResolved=true;
            return true;
        }
        pendingDqReview={true,DqReviewReason::ThirdViolation,pendingViolation.accused,pendingViolation};
        log.push_back("Administrator DQ review required: "+pendingViolation.accused+" committed a third-strike candidate while V=2. No DQ, V increment, rollback, Report, or CALLBACK occurs until the administrator decides.");
        return true;
    }

DqReviewResult Game::resolvePendingDqReview(DqReviewDecision decision){
        if(!pendingDqReview.active)throw RuleError("No administrator DQ review is pending.");
        PendingDqReview review=pendingDqReview;
        if(review.reason!=DqReviewReason::ThirdViolation)throw RuleError("Unsupported administrator DQ review reason.");
        if(!pendingViolation.active||pendingViolation.accused!=review.player)throw RuleError("DQ review no longer matches the pending violation.");
        const PendingViolation violation=pendingViolation;
        pendingDqReview={};
        if(decision==DqReviewDecision::Confirm){
            pendingViolation={};
            rollbackPendingEffect(violation);
            Player& accused=p(review.player);
            addViolation(accused);
            disqualifyIfThird(accused);
            log.push_back("Administrator CONFIRMED DQ: "+review.player+" reaches V=3, is disqualified, and the triggering operation remains rolled back. Report/Point-RPS are bypassed.");
        }else if(decision==DqReviewDecision::KeepPriorStep){
            pendingViolation={};
            expireReactions(review.player);
            log.push_back("Administrator DECLINED DQ and accepted the triggering operation as valid: "+review.player+" remains at V=2; its applied effect remains and no Report/CALLBACK follows.");
        }else{
            pendingViolation={};
            rollbackPendingEffect(violation);
            log.push_back("Administrator DECLINED DQ and invalidated the triggering operation: state was restored, "+review.player+" remains at V=2, and must re-enter that action.");
        }
        return {decision,review.player,violation.turn};
    }

optional<CallbackResult> Game::exOfficioIfNeeded(){
        if(pendingDqReview.active)throw RuleError("Administrator DQ review is pending; winner submission and CALLBACK are suspended.");
        if(!pendingViolation.active)return nullopt;
        PendingViolation v=pendingViolation;pendingViolation={};rollbackPendingEffect(v);expireReactions(v.accused);Player& a=p(v.accused);addViolation(a);
        log.push_back("CALLBACK "+intentName(v.intent)+": factual violation counted; no Report HP penalty; violating action right remains spent (forced skip). Submitted next-contest winner remains applicable if eligible.");
        return CallbackResult{v.accused,v.intent};
    }

bool Game::eligibleBeforeCorrection(const string& name) const{
    const auto& v=pendingViolation;
    if(v.active&&v.beforeWorld)return v.beforeWorld->players.at(name).alive;
    return p(name).alive;
}

void Game::falseReport(const string& reporter,const string& accused){
    if(!eligibleBeforeCorrection(reporter))throw RuleError("Reporter is ineligible.");
    // A false accusation against a third party is independent of the pending
    // action. Charge it in both timelines, without mutating an undo snapshot.
    if(pendingViolation.active&&pendingViolation.beforeWorld){
        Game corrected;
        corrected.restoreWorld(*pendingViolation.beforeWorld);
        Player& r=corrected.p(reporter);
        r.hp-=0.5;
        corrected.checkDeath(r);
        pendingViolation.beforeWorld=make_shared<WorldSnapshot>(corrected.worldSnapshot());
    }
    Player& r=p(reporter);
    r.hp-=0.5;
    log.push_back("False Report by "+reporter+" against "+accused+": reporter loses 0.5 HP; this is not a violation.");
    checkDeath(r);
}

void Game::report(const string& reporter,const string& accused){
        if(pendingDqReview.active)throw RuleError("Administrator DQ review is pending; Report adjudication is suspended.");
        if(reportCase.active) throw RuleError("A Report adjudication is already active.");
        if(!eligibleBeforeCorrection(reporter))throw RuleError("Reporter is ineligible.");
        if(!players.count(accused)) throw RuleError("Unknown accused player.");
        if(reporter==accused)throw CommandError("Self-report is not allowed.");
        if(!pendingViolation.active||pendingViolation.accused!=accused){falseReport(reporter,accused);return;}
        Intent in=pendingViolation.intent;
        reportCase={true,reporter,accused,in,pendingViolation,0,0,0,false};
        pendingViolation={};
        log.push_back(reporter+" Reports "+accused+". Adjudication begins (intent="+intentName(in)+").");
    }

int Game::rps(Throw a,Throw b){if(a==b)return 0;if((a==Throw::Rock&&b==Throw::Scissors)||(a==Throw::Paper&&b==Throw::Rock)||(a==Throw::Scissors&&b==Throw::Paper))return 1;return -1;}

void Game::resolveReport(bool reporterWon){
        if(!reportCase.active)throw RuleError("No active Report.");
        ReportCase c=reportCase;reportCase={};
        if(reporterWon){rollbackPendingEffect(c.violation);if(c.intent==Intent::Deliberate)expireReactions(c.accused);Player& acc=p(c.accused);addViolation(acc);if(acc.alive){double penalty=c.intent==Intent::Accidental?1.0:2.5;acc.hp-=penalty;ostringstream o;o<<"Reporter wins factual adjudication: "<<c.accused<<" loses "<<penalty<<" HP; original action right "<<(c.intent==Intent::Accidental?"is restored.":"remains spent.");log.push_back(o.str());checkDeath(acc);}if(c.intent==Intent::Accidental&&acc.alive){restoredActionRight=acc.name;turn=c.violation.turn;} }
        else {
            rollbackPendingEffect(c.violation);
            expireReactions(c.accused);
            if(c.violation.canPreserveIfAccusedWins){
                p(c.accused).location=c.violation.afterLocation;
                log.push_back("C-class partial preservation: only the accused's position remains -> "+c.violation.afterLocation+".");
            }
            Player& accNow=p(c.accused);Player& repNow=p(c.reporter);addViolation(accNow);if(repNow.alive){repNow.hp-=0.5;log.push_back("Accused wins C-class adjudication: accused gets no violation HP penalty; reporter loses 0.5 HP.");checkDeath(repNow);}
        }
    }

Hearing Game::answerReport(const string& response){
    if(!reportCase.active)throw RuleError("No active Report.");
    auto& c=reportCase;
    if(c.intent==Intent::Accidental){
        if(response=="admit"){
            log.push_back(c.accused+" admits the accidental violation.");
            resolveReport(true);
            return Hearing::Admitted;
        }
        if(response!="contest")throw CommandError("Choose admit or contest.");
        c.intent=Intent::Deliberate;
        c.violation.intent=Intent::Deliberate;
        log.push_back(c.accused+" contests the Report. Deliberate stakes now apply.");
        return Hearing::Pending;
    }
    if(response!="forfeit")throw CommandError("Play point or forfeit. A contest cannot be downgraded.");
    log.push_back(c.accused+" forfeits the deliberate case.");
    resolveReport(true);
    return Hearing::Forfeit;
}

Hearing Game::adjudicationRound(int res,const string& reporterGesture,const string& accusedGesture){
    auto& c=reportCase;
    if(!c.active)throw RuleError("No active Report.");
    if(c.intent==Intent::Accidental)throw CommandError("Choose admit or contest before playing point.");
    ++c.rounds;
    log.push_back("point round "+to_string(c.rounds)+": reporter="+reporterGesture+", accused="+accusedGesture+".");
    if(res>0){
        resolveReport(true);
        return Hearing::ReporterWon;
    }
    if(res<0)++c.accusedWins;
    if(c.rounds>=3){
        if(c.accusedWins){
            resolveReport(false);
            return Hearing::AccusedWon;
        }
        if(!c.deathMode)log.push_back("First three rounds tied. First non-tie wins.");
        c.deathMode=true;
    }
    return Hearing::Pending;
}

Hearing Game::pointRound(Throw reporterThrow,Throw accusedThrow){
    return adjudicationRound(rps(reporterThrow,accusedThrow),throwName(reporterThrow),throwName(accusedThrow));
}

} // namespace ot
