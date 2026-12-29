#include "ot/util.h"
namespace ot {
string lower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return (char)tolower(c); });
    return s;
}

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b-a+1);
}

void replaceAll(string& s,const string& from,const string& to) {
    if(from.empty())return;
    size_t pos=0;
    while((pos=s.find(from,pos))!=string::npos){s.replace(pos,from.size(),to);pos+=to.size();}
}

string canonicalPunctuation(string s) {
    for(const auto& [from,to]:vector<pair<string,string>>{
        {"！","!"},{"？","?"},{"～","~"},{"｜","|"},{"，",","},
        {"：",":"},{"（","("},{"）",")"},{"＃","#"},{"＋","+"},
        {"－","-"},{"＞",">"},{"＜","<"},{"＠","@"},{"．","."},{"／","/"}
    }) replaceAll(s,from,to);
    return s;
}

string fieldSeparated(string s) {
    for(char& c:s) if(c=='|'||c==',') c=' ';
    return s;
}

vector<string> split_ws(const string& line) {
    vector<string> out;
    string cur;
    bool quote = false;
    char qc = 0;
    for (size_t i=0;i<line.size();++i) {
        char c=line[i];
        if (quote) {
            if (c==qc) quote=false;
            else cur += c;
        } else if (c=='\'' || c=='"') {
            quote=true; qc=c;
        } else if (isspace((unsigned char)c)) {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else cur += c;
    }
    if (quote) throw CommandError("Unclosed quote.");
    if (!cur.empty()) out.push_back(cur);
    return out;
}

string join(const vector<string>& v, const string& sep) {
    string s;
    for (size_t i=0;i<v.size();++i) { if (i) s += sep; s += v[i]; }
    return s;
}

string utcTimestampNow(){
    using namespace chrono;
    static atomic<long long> lastIssuedMicros{0};
    long long candidate=duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    long long observed=lastIssuedMicros.load(memory_order_relaxed);
    while(true){
        long long issued=max(candidate,observed+1);
        if(lastIssuedMicros.compare_exchange_weak(observed,issued,memory_order_relaxed)){
            candidate=issued;
            break;
        }
    }
    time_t sec=(time_t)(candidate/1000000);
    tm utc{};
#ifdef _WIN32
    gmtime_s(&utc,&sec);
#else
    gmtime_r(&sec,&utc);
#endif
    ostringstream o;
    o<<put_time(&utc,"%Y-%m-%dT%H:%M:%S")<<'.'<<setw(6)<<setfill('0')<<(candidate%1000000)<<'Z';
    return o.str();
}

string newMatchId(){
    static atomic<unsigned long long> serial{0};random_device rd;mt19937_64 gen(rd());
    auto us=chrono::duration_cast<chrono::microseconds>(chrono::system_clock::now().time_since_epoch()).count();
    ostringstream o;o<<"MATCH-"<<us<<'-'<<hex<<setw(16)<<setfill('0')<<(gen()^++serial);return o.str();
}

string jsonEscape(const string& s){string out;for(unsigned char c:s){switch(c){case '\\':out+="\\\\";break;case '"':out+="\\\"";break;case '\n':out+="\\n";break;case '\r':out+="\\r";break;case '\t':out+="\\t";break;default:if(c<0x20){ostringstream o;o<<"\\u"<<hex<<setw(4)<<setfill('0')<<(int)c;out+=o.str();}else out+=(char)c;}}return out;}

string fingerprintText(const string& text){
    uint64_t hash=1469598103934665603ULL;
    for(unsigned char c:text){hash^=c;hash*=1099511628211ULL;}
    ostringstream o;o<<"FNV1A64-"<<uppercase<<hex<<setw(16)<<setfill('0')<<hash;return o.str();
}

string doorName(DoorState s) {
    switch(s){case DoorState::Open:return "open";case DoorState::Closed:return "closed";case DoorState::Locked:return "locked";case DoorState::Destroyed:return "destroyed";}
    return "?";
}
string windowName(WindowState s){return s==WindowState::Intact?"intact":"destroyed";}
string knifeName(KnifeMode s){return s==KnifeMode::Normal?"normal":"flying";}
string ammoName(AmmoType s){return s==AmmoType::Normal?"normal":"ap";}
string intentName(Intent s){return s==Intent::Accidental?"accidental":"deliberate";}
string throwName(Throw t){return t==Throw::Rock?"rock":t==Throw::Paper?"paper":"scissors";}


} // namespace ot
