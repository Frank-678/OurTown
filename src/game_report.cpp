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
        pendingViolation={true,name,intent,"self_teleport",before,after,before!=after&&!(rainActive()&&highGround(after)),turn,std::move(snapshot),true,operation};
        log.push_back(name+" issues "+(intent==Intent::Deliberate?"cheat ":"")+operation+"; "+intentName(intent)+" self-position effect provisionally applied: "+before+" -> "+after+".");
        finalizeThirdStrikeIfNeeded();
    }

void Game::recordProvisionalViolation(const string& name,Intent intent,const string& operation,const WorldSnapshot& before,bool selfPositionOnly,const string& reason){
        Player& q=p(name);
        // Classify the complete effect before independent false reports or
        // adjudication penalties. This also catches collateral damage.
        bool allowed=!(rainActive()&&highGround(q.location));
        if(peaceActive()&&(operation=="pickup"||operation=="+*"||operation=="+&*"))allowed=false;
        if(peaceActive())for(const auto& [house,door]:doors)
            if(door==DoorState::Closed||door==DoorState::Locked)allowed=false;
        for(const auto& [id,old]:before.players){
            if(id==name)continue;
            const auto& now=p(id);
            if(now.hp<old.hp||(old.alive&&!now.alive)||(!old.disqualified&&now.disqualified)||
               now.stun>old.stun||now.stunCap<old.stunCap){
                allowed=false;
                break;
            }
        }
        pendingViolation={true,name,intent,selfPositionOnly?"self_teleport":"provisional_operation",before.players.at(name).location,q.location,allowed,turn,make_shared<WorldSnapshot>(before),true,operation};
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

// Called only after the contest deadline passes or the accused wins.
bool Game::settleViolationEffect(const PendingViolation& v){
    const bool keep=v.intent==Intent::Deliberate&&v.effectApplied&&v.canKeep;
    if(!keep||v.type=="self_teleport")rollbackPendingEffect(v);
    if(keep){
        if(v.type=="self_teleport")p(v.accused).location=v.afterLocation;
        log.push_back("Deliberate violation: retained permitted effect of "+v.operation+".");
    }
    expireReactions(v.accused);
    return keep;
}

optional<CallbackResult> Game::exOfficioIfNeeded(){
    if(pendingDqReview.active||reportCase.active)throw RuleError("Finish the current review first.");
    if(!pendingViolation.active)return nullopt;
    PendingViolation v=pendingViolation;
    pendingViolation={};
    const bool kept=settleViolationEffect(v);
    addViolation(p(v.accused));
    log.push_back("CALLBACK "+intentName(v.intent)+": "+(kept?"permitted effect retained":"effect revoked")+
                  ", no Report HP penalty. The action right remains spent.");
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
        if(p(reporter).team==p(accused).team){
            reportCase={};
            reportCase.active=true;
            reportCase.offering=true;
            reportCase.reporter=reporter;
            reportCase.accused=accused;
            log.push_back(reporter+" reports teammate "+accused+". Opponents may claim.");
            return;
        }
        judgeReport(reporter,accused,reporter);
    }

void Game::claimReport(optional<string> challenger){
    if(!reportCase.active||!reportCase.offering)throw CommandError("No teammate Report to claim.");
    const string reporter=challenger.value_or(reportCase.reporter);
    const string accused=reportCase.accused;
    if(challenger&&(p(reporter).team==p(accused).team||!eligibleBeforeCorrection(reporter)))
        throw CommandError("Only an eligible opponent may claim this Report.");
    const string filer=reportCase.reporter;
    reportCase={};
    judgeReport(filer,accused,reporter);
}

void Game::judgeReport(const string& filer,const string& accused,const string& reporter){
        // A claimant takes the contest, never liability for a false filing.
        if(!pendingViolation.active||pendingViolation.accused!=accused){falseReport(filer,accused);return;}
        Intent in=pendingViolation.intent;
        reportCase={true,reporter,accused,in,pendingViolation,0,0,0,false};
        pendingViolation={};
        log.push_back(reporter+" Reports "+accused+". Adjudication begins (intent="+intentName(in)+").");
    }

int Game::rps(Throw a,Throw b){if(a==b)return 0;if((a==Throw::Rock&&b==Throw::Scissors)||(a==Throw::Paper&&b==Throw::Rock)||(a==Throw::Scissors&&b==Throw::Paper))return 1;return -1;}

void Game::resolveReport(bool reporterWon){
    if(!reportCase.active||reportCase.offering)throw RuleError("No active adjudication.");
    ReportCase c=reportCase;
    reportCase={};
    if(reporterWon){
        rollbackPendingEffect(c.violation);
        const bool accidental=c.intent==Intent::Accidental;
        expireReactions(c.accused);
        Player& acc=p(c.accused);
        addViolation(acc);
        if(acc.alive){
            const double penalty=accidental?1.0:2.5;
            acc.hp-=penalty;
            log.push_back(c.accused+" loses "+(accidental?"1":"2.5")+" HP after rollback.");
            checkDeath(acc);
        }
        return;
    }
    settleViolationEffect(c.violation);
    addViolation(p(c.accused));
    Player& reporter=p(c.reporter);
    if(reporter.alive){
        reporter.hp-=0.5;
        log.push_back("Accused wins. Reporter loses 0.5 HP.");
        checkDeath(reporter);
    }
}

Hearing Game::answerReport(const string& response){
    if(!reportCase.active||reportCase.offering)throw RuleError("No active adjudication.");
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
    if(!c.active||c.offering)throw RuleError("No active adjudication.");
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
