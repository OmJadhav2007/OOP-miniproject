/*
 * ============================================================
 *  BANKING MANAGEMENT SYSTEM — C++ OOP (≤500 lines)
 *  Covers: Classes, Inheritance, Polymorphism, Templates,
 *          Exception Handling, File Handling, STL, Operator
 *          Overloading, Virtual Functions, Static Members
 * ============================================================
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <ctime>
#include <limits>
using namespace std;

// ── Timestamp ────────────────────────────────────────────────
string ts() {
    time_t n = time(nullptr); char b[20];
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M", localtime(&n));
    return b;
}

// ── Custom Exceptions ────────────────────────────────────────
struct BankErr        : runtime_error { BankErr(const string& m) : runtime_error(m){} };
struct InsufficientFunds : BankErr    { InsufficientFunds() : BankErr("Insufficient funds"){} };
struct InvalidAmt     : BankErr       { InvalidAmt()     : BankErr("Amount must be > 0"){} };
struct NotFound       : BankErr       { NotFound(const string& id) : BankErr("Not found: "+id){} };
struct LoginFail      : BankErr       { LoginFail()      : BankErr("Invalid credentials"){} };

// ── Template: generic max ────────────────────────────────────
template<typename T> T tMax(T a, T b) { return a > b ? a : b; }

// ── Template class: typed history stack ──────────────────────
template<typename T>
class Stack {
    vector<T> d;
public:
    void push(const T& v) { d.push_back(v); }
    T    top()  const { if(d.empty()) throw BankErr("Empty stack"); return d.back(); }
    bool empty()const { return d.empty(); }
};

// ── Transaction ──────────────────────────────────────────────
struct Txn {
    string type, note, time;
    double amount;
    Txn(const string& t, double a, const string& n="")
        : type(t), note(n), time(ts()), amount(a) {}
    void show() const {
        cout << "  " << left << setw(14) << type << setw(10)
             << fixed << setprecision(2) << amount << time;
        if (!note.empty()) cout << "  (" << note << ")";
        cout << "\n";
    }
};

// ── Abstract Base: Account ───────────────────────────────────
class Account {
protected:
    string id, holder;
    double balance;
    vector<Txn> txns;
    static int count;
public:
    Account(const string& i, const string& h, double b)
        : id(i), holder(h), balance(b) { ++count; txns.emplace_back("OPEN", b); }
    virtual ~Account() { --count; }

    virtual string type()      const = 0;   // pure virtual
    virtual double rate()      const = 0;
    virtual void   applyInt()        = 0;
    virtual void   withdraw(double a) {
        if (a <= 0) throw InvalidAmt();
        if (a > balance) throw InsufficientFunds();
        balance -= a; txns.emplace_back("WITHDRAW", a);
    }
    virtual void displayDetails() const {
        cout << "\n  ID: " << id << "  Holder: " << holder
             << "  Type: " << type()
             << "  Balance: Rs." << fixed << setprecision(2) << balance
             << "  Rate: " << rate()*100 << "%\n";
    }

    void deposit(double a) {
        if (a <= 0) throw InvalidAmt();
        balance += a; txns.emplace_back("DEPOSIT", a);
    }
    void transfer(Account& to, double a) {
        if (a <= 0) throw InvalidAmt();
        if (a > balance) throw InsufficientFunds();
        balance -= a; to.balance += a;
        txns.emplace_back("XFER OUT", a, "→"+to.id);
        to.txns.emplace_back("XFER IN",  a, "←"+id);
    }
    void showTxns() const {
        cout << "\n  ── Transactions: " << id << " ──\n";
        for (auto& t : txns) t.show();
    }

    bool operator==(const Account& o) const { return id == o.id; }
    friend ostream& operator<<(ostream& os, const Account& a) {
        return os << "[" << a.type() << "] " << a.id << " | "
                  << a.holder << " | Rs." << fixed << setprecision(2) << a.balance;
    }

    string getId()     const { return id;      }
    string getHolder() const { return holder;  }
    double getBalance()const { return balance; }
    const vector<Txn>& getTxns() const { return txns; }
    static int getCount() { return count; }

    string save() const {
        ostringstream o;
        o << type()<<"|"<<id<<"|"<<holder<<"|"<<fixed<<setprecision(2)<<balance;
        return o.str();
    }
};
int Account::count = 0;

// ── SavingsAccount : Account  (single inheritance) ───────────
class SavingsAccount : public Account {
    double minBal;
public:
    SavingsAccount(const string& i, const string& h, double b, double mb=1000)
        : Account(i,h,b), minBal(mb) {}
    string type() const override { return "SAVINGS"; }
    double rate() const override { return 0.04; }
    void applyInt() override {
        double r = balance*rate(); balance += r;
        txns.emplace_back("INTEREST", r);
        cout << "  Interest Rs." << fixed << setprecision(2) << r << " → " << id << "\n";
    }
    void withdraw(double a) override {
        if (a <= 0) throw InvalidAmt();
        if (balance - a < minBal) throw BankErr("Min balance Rs."+to_string((int)minBal)+" required");
        balance -= a; txns.emplace_back("WITHDRAW", a);
    }
    void displayDetails() const override {
        Account::displayDetails();
        cout << "  Min Balance: Rs." << minBal << "\n";
    }
    string save() const { return Account::save()+"|"+to_string(minBal); }
};

// ── CurrentAccount : Account  (single inheritance) ───────────
class CurrentAccount : public Account {
    double overdraft;
public:
    CurrentAccount(const string& i, const string& h, double b, double od=5000)
        : Account(i,h,b), overdraft(od) {}
    string type() const override { return "CURRENT"; }
    double rate() const override { return 0.02; }
    void applyInt() override {
        double r = balance*rate(); balance += r;
        txns.emplace_back("INTEREST", r);
        cout << "  Interest Rs." << fixed << setprecision(2) << r << " → " << id << "\n";
    }
    void withdraw(double a) override {
        if (a <= 0) throw InvalidAmt();
        if (balance - a < -overdraft) throw BankErr("Overdraft limit Rs."+to_string((int)overdraft)+" exceeded");
        balance -= a; txns.emplace_back("WITHDRAW", a);
    }
    void displayDetails() const override {
        Account::displayDetails();
        cout << "  Overdraft: Rs." << overdraft << "\n";
    }
    string save() const { return Account::save()+"|"+to_string(overdraft); }
};

// ── User (base) → Customer → PremiumCustomer (multilevel) ────
class User {
protected:
    string uid, name, email, pwd;
public:
    User(const string& u,const string& n,const string& e,const string& p)
        : uid(u),name(n),email(e),pwd(p){}
    virtual ~User()=default;
    bool auth(const string& p) const { return pwd==p; }
    virtual string role() const { return "USER"; }
    virtual void show() const {
        cout << "  ID:"<<uid<<"  Name:"<<name<<"  Email:"<<email<<"\n";
    }
    string getUid()  const { return uid;  }
    string getName() const { return name; }
    string getEmail()const { return email;}
    void setEmail(const string& e){ email=e; }
};

class Customer : public User {
protected:
    string phone, addr;
    vector<string> accs;
public:
    Customer(const string& u,const string& n,const string& e,
             const string& p,const string& ph,const string& a)
        : User(u,n,e,p), phone(ph), addr(a){}
    string role() const override { return "CUSTOMER"; }
    void show() const override {
        User::show();
        cout << "  Phone:"<<phone<<"  Addr:"<<addr<<"  Accounts:"<<accs.size()<<"\n";
    }
    void linkAcc(const string& a){ accs.push_back(a); }
    const vector<string>& getAccs() const { return accs; }
    string getPhone()const{return phone;} string getAddr()const{return addr;}
    void setPhone(const string& p){phone=p;} void setAddr(const string& a){addr=a;}
    string save() const {
        string s = role()+"|"+uid+"|"+name+"|"+email+"|"+pwd+"|"+phone+"|"+addr;
        for(auto& a:accs) s+="|"+a;
        return s;
    }
};

class PremiumCustomer : public Customer {
    int pts=0;
public:
    PremiumCustomer(const string& u,const string& n,const string& e,
                    const string& p,const string& ph,const string& a)
        : Customer(u,n,e,p,ph,a){}
    string role() const override { return "PREMIUM"; }
    void addPoints(double amt){ pts+=int(amt/100);
        cout<<"  +"<<int(amt/100)<<" pts  Total:"<<pts<<"\n"; }
    void show() const override { Customer::show(); cout<<"  Points:"<<pts<<"\n"; }
};

// ── Admin (single inheritance from User) ─────────────────────
class Admin : public User {
    string code;
    static int fails;
public:
    Admin(const string& u,const string& n,const string& e,
          const string& p,const string& c): User(u,n,e,p), code(c){}
    string role() const override { return "ADMIN"; }
    bool adminAuth(const string& p, const string& c){
        if(++fails>5) throw BankErr("Too many attempts — locked");
        if(auth(p)&&code==c){ fails=0; return true; }
        throw LoginFail();
    }
};
int Admin::fails=0;

// ── Bank ──────────────────────────────────────────────────────
class Bank {
    string name;
    map<string,Account*>  accs;
    map<string,Customer*> custs;
    Admin* admin;
    Stack<string> log;
    int seq=1;

    string newId(){ return "ACC"+to_string(10000+seq++); }
    Account*  getAcc(const string& id){ auto it=accs.find(id);  if(it==accs.end())  throw NotFound(id); return it->second; }
    Customer* getCust(const string& id){ auto it=custs.find(id); if(it==custs.end()) throw NotFound(id); return it->second; }
    void bar(const string& t) const {
        cout<<"\n"<<string(52,'=')<<"\n"<<string((52-t.size())/2,' ')<<t<<"\n"<<string(52,'=')<<"\n";
    }

public:
    Bank(const string& n):name(n){
        admin=new Admin("A1","Admin","a@bank.com","admin123","CODE99");
        load();
    }
    ~Bank(){ save(); delete admin;
        for(auto& p:accs)  delete p.second;
        for(auto& p:custs) delete p.second; }

    // ── File I/O ──────────────────────────────────────────────
    void save(){
        ofstream fa("accounts.txt"); if(!fa) throw BankErr("Cannot write accounts.txt");
        for(auto& p:accs)  fa<<p.second->save()<<"\n";
        fa.close();
        ofstream fu("users.txt");    if(!fu) throw BankErr("Cannot write users.txt");
        for(auto& p:custs) fu<<p.second->save()<<"\n";
        fu.close();
        cout<<"  [Saved]\n";
    }
    void load(){
        ifstream fa("accounts.txt"); string line;
        while(getline(fa,line)){ if(line.empty())continue;
            istringstream s(line); string tp,id,h,bstr;
            getline(s,tp,'|');getline(s,id,'|');getline(s,h,'|');getline(s,bstr,'|');
            double b=stod(bstr); Account* a=nullptr;
            if(tp=="SAVINGS"){ string mb; getline(s,mb,'|'); a=new SavingsAccount(id,h,b,stod(mb)); }
            else              { string od; getline(s,od,'|'); a=new CurrentAccount(id,h,b,stod(od)); }
            if(a){ accs[id]=a; seq=tMax(seq,stoi(id.substr(3))-10000+1); }
        }
        ifstream fu("users.txt");
        while(getline(fu,line)){ if(line.empty())continue;
            istringstream s(line); string r,u,n,e,p,ph,ad;
            getline(s,r,'|');getline(s,u,'|');getline(s,n,'|');
            getline(s,e,'|');getline(s,p,'|');getline(s,ph,'|');getline(s,ad,'|');
            Customer* c=new Customer(u,n,e,p,ph,ad); custs[u]=c;
            string aid; while(getline(s,aid,'|')) if(!aid.empty()) c->linkAcc(aid);
        }
    }

    // ── Account ops ───────────────────────────────────────────
    string openAcc(const string& cid, const string& tp, double dep){
        Customer* c=getCust(cid); string id=newId(); Account* a=nullptr;
        if(tp=="SAVINGS") a=new SavingsAccount(id,c->getName(),dep);
        else              a=new CurrentAccount(id,c->getName(),dep);
        accs[id]=a; c->linkAcc(id); log.push("OPEN:"+id);
        cout<<"  ✔ Opened "<<id<<"\n"; return id;
    }
    void deposit(const string& id, double a){ getAcc(id)->deposit(a);  log.push("DEP:"+id);  cout<<"  ✔ Bal: Rs."<<fixed<<setprecision(2)<<getAcc(id)->getBalance()<<"\n"; }
    void withdraw(const string& id, double a){ getAcc(id)->withdraw(a); log.push("WDR:"+id);  cout<<"  ✔ Bal: Rs."<<fixed<<setprecision(2)<<getAcc(id)->getBalance()<<"\n"; }
    void transfer(const string& f,const string& t,double a){ getAcc(f)->transfer(*getAcc(t),a); log.push("XFR:"+f+"→"+t); }
    void balance(const string& id){ auto* a=getAcc(id); cout<<"  Rs."<<fixed<<setprecision(2)<<a->getBalance()<<"\n"; }
    void interest(){ for(auto& p:accs) p.second->applyInt(); }
    void txns(const string& id){ getAcc(id)->showTxns(); }
    void accDetail(const string& id){ getAcc(id)->displayDetails(); }

    // ── Customer ops ──────────────────────────────────────────
    string regCust(const string& n,const string& e,const string& p,const string& ph,const string& ad){
        string uid="C"+to_string(1000+custs.size()+1);
        custs[uid]=new Customer(uid,n,e,p,ph,ad);
        cout<<"  ✔ Registered: "<<uid<<"\n"; return uid;
    }
    bool login(const string& uid,const string& p){
        if(!getCust(uid)->auth(p)) throw LoginFail();
        cout<<"  ✔ Welcome, "<<getCust(uid)->getName()<<"\n"; return true;
    }
    void custInfo(const string& uid){
        bar("Customer Profile"); getCust(uid)->show();
        cout<<"  Linked accounts:\n";
        for(auto& a:getCust(uid)->getAccs()){
            try{ cout<<"    "<<*getAcc(a)<<"\n"; }catch(...){}
        }
    }
    void updateCust(const string& uid,const string& ph,const string& ad,const string& em){
        auto* c=getCust(uid); c->setPhone(ph); c->setAddr(ad); c->setEmail(em);
        cout<<"  ✔ Updated\n";
    }

    // ── Analytics ─────────────────────────────────────────────
    void summary(){
        bar("Bank Summary"); double tot=0; int sa=0,ca=0;
        double hi=-1,lo=-1; string hiId,loId;
        for(auto& p:accs){
            double b=p.second->getBalance(); tot+=b;
            p.second->type()=="SAVINGS"?sa++:ca++;
            if(hi<0||b>hi){hi=b;hiId=p.first;} if(lo<0||b<lo){lo=b;loId=p.first;}
        }
        cout<<"\n  Bank    : "<<name<<"\n  Custs   : "<<custs.size()
            <<"\n  Accounts: "<<accs.size()<<" (S:"<<sa<<"/C:"<<ca<<")"
            <<"\n  Assets  : Rs."<<fixed<<setprecision(2)<<tot
            <<"\n  Avg Bal : Rs."<<(accs.empty()?0:tot/accs.size());
        if(!accs.empty()) cout<<"\n  Highest : Rs."<<hi<<"("<<hiId<<")"
                              <<"\n  Lowest  : Rs."<<lo<<"("<<loId<<")";
        cout<<"\n  Total accounts opened ever: "<<Account::getCount()<<"\n";
    }
    void listAll(){
        bar("All Accounts");
        for(auto& p:accs) cout<<"  "<<*p.second<<"\n";
    }
    void lastOp(){ cout<<"  Last: "<<(log.empty()?"none":log.top())<<"\n"; }
    bool adminLogin(const string& p,const string& c){ return admin->adminAuth(p,c); }
    string getBankName() const { return name; }
};

// ── Input helpers ─────────────────────────────────────────────
double getDbl(const string& p){ double v; while(true){cout<<p; if(cin>>v){cin.ignore(1e9,'\n');return v;} cin.clear();cin.ignore(1e9,'\n');} }
string getStr(const string& p){ cout<<p; string s; getline(cin,s); return s; }
int    getInt(const string& p,int lo,int hi){ int v; while(true){cout<<p; if(cin>>v&&v>=lo&&v<=hi){cin.ignore(1e9,'\n');return v;} cin.clear();cin.ignore(1e9,'\n');} }

// ── Main ──────────────────────────────────────────────────────
int main(){
    Bank bank("NexGen Bank");
    cout<<"\n  "<<bank.getBankName()<<" ready.\n";
    while(true){
        cout<<"\n╔══════════════════════════╗\n"
            <<"║  1.Customer 2.Admin      ║\n"
            <<"║  3.Analytics  0.Exit     ║\n"
            <<"╚══════════════════════════╝\n";
        int c=getInt("  > ",0,3);
        if(c==0){ cout<<"\n  Goodbye!\n"; break; }

        // ── Analytics ──
        if(c==3){ int r;
            do{ cout<<"\n  1.Summary  2.List All  3.Last Op  0.Back\n";
                r=getInt("  > ",0,3);
                try{ if(r==1)bank.summary(); else if(r==2)bank.listAll(); else if(r==3)bank.lastOp(); }
                catch(BankErr& e){cout<<"  ✖ "<<e.what()<<"\n";}
            }while(r!=0); continue; }

        // ── Admin ──
        if(c==2){ try{
            if(!bank.adminLogin(getStr("  Admin pwd: "),getStr("  Code: "))) continue;
            cout<<"  ✔ Admin access\n"; int r;
            do{ cout<<"\n  1.List Accs  2.List Custs  3.Interest  4.Save  0.Back\n";
                r=getInt("  > ",0,4);
                try{ if(r==1)bank.listAll(); else if(r==2){
                    auto uid=getStr("  Customer ID: "); bank.custInfo(uid);
                } else if(r==3)bank.interest(); else if(r==4)bank.save(); }
                catch(BankErr& e){cout<<"  ✖ "<<e.what()<<"\n";}
            }while(r!=0);
        }catch(BankErr& e){cout<<"  ✖ "<<e.what()<<"\n";} continue; }

        // ── Customer ──
        if(c==1){
            cout<<"\n  1.Register  2.Login  0.Back\n";
            int r=getInt("  > ",0,2); if(r==0) continue;
            try{
                if(r==1){
                    auto uid=bank.regCust(
                        getStr("  Name: "),getStr("  Email: "),getStr("  Password: "),
                        getStr("  Phone: "),getStr("  Address: "));
                    if(getInt("  Open account? 1=Yes 0=No: ",0,1)){
                        int at=getInt("  1=Savings 2=Current: ",1,2);
                        bank.openAcc(uid, at==1?"SAVINGS":"CURRENT", getDbl("  Initial deposit Rs.: "));
                    }
                } else {
                    auto uid=getStr("  Customer ID: ");
                    bank.login(uid, getStr("  Password: "));
                    int m;
                    do{ cout<<"\n  1.Open Acc  2.Profile  3.Deposit  4.Withdraw\n"
                            <<"  5.Transfer  6.Balance  7.Txns  8.Update  0.Logout\n";
                        m=getInt("  > ",0,8);
                        try{
                            if(m==1){ int at=getInt("  1=Savings 2=Current: ",1,2);
                                bank.openAcc(uid,at==1?"SAVINGS":"CURRENT",getDbl("  Initial Rs.: ")); }
                            else if(m==2) bank.custInfo(uid);
                            else if(m==3) bank.deposit(getStr("  Acc ID: "),getDbl("  Rs.: "));
                            else if(m==4) bank.withdraw(getStr("  Acc ID: "),getDbl("  Rs.: "));
                            else if(m==5) bank.transfer(getStr("  From: "),getStr("  To: "),getDbl("  Rs.: "));
                            else if(m==6) bank.balance(getStr("  Acc ID: "));
                            else if(m==7) bank.txns(getStr("  Acc ID: "));
                            else if(m==8) bank.updateCust(uid,getStr("  Phone: "),getStr("  Addr: "),getStr("  Email: "));
                        }catch(BankErr& e){cout<<"  ✖ "<<e.what()<<"\n";}
                    }while(m!=0);
                }
            }catch(BankErr& e){cout<<"  ✖ "<<e.what()<<"\n";}
        }
    }
    return 0;
}