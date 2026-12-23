// Main program: numbered menu. Study this file with structures.h.
#include "experiment.h"

using namespace std;

string ask(const char* question) {
    cout << question;
    string answer;
    if (!getline(cin, answer)) throw runtime_error("Input ended");
    return answer;
}
string chooseStore() {
    cout << "1. Linked list   2. Hash table   3. Min-heap\n";
    string choice = ask("Choose: ");
    if (choice == "1") return "list";
    if (choice == "2") return "hash";
    if (choice == "3") return "heap";
    throw runtime_error("Choose 1, 2 or 3");
}

// Enter one field at a time; no long commands to memorize.
Record enterOtp() {
    Record r{};
    r.otp_id = parseUnsigned(ask("OTP ID: "));
    r.user_id = parseUnsigned(ask("User ID: "));
    r.code = parseCode(ask("Six-digit code: "));
    r.issued_ts = parseTime(ask("Issued time (seconds): "));
    Time ttl = parseTime(ask("TTL (30-600 seconds): "));
    if (ttl < 30 || ttl > 600 ||
        r.issued_ts > numeric_limits<Time>::max() - ttl)
        throw runtime_error("Invalid TTL or timestamp");
    r.expiry_ts = r.issued_ts + ttl;
    r.channel = parseChannel(ask("Channel (SMS/EMAIL/APP): "));
    r.status = Status::ACTIVE;
    return r;
}

void menu(string name = "list", string path = "") {
    auto store = makeStore(name);
    if (!path.empty())
        for (const Record& r : loadRecords(path))
            if (!store->issue(r)) throw runtime_error("Invalid or duplicate record");
    while (cin) {
        cout << "\n===== OTP MANAGEMENT: " << name << " =====\n"
                  << "1. Choose structure (starts empty)\n"
                  << "2. Issue OTP\n3. Verify OTP\n4. Revoke OTP\n"
                  << "5. Sweep expired OTPs\n6. Stats\n"
                  << "7. Load dataset\n8. Compare / export one run\n"
                  << "9. Full benchmark\n0. Exit\n";
        try {
            string choice = ask("Choice: ");
            if (choice == "0") break;
            if (choice == "1") {
                string next = chooseStore();
                store = makeStore(next);
                name = next;
                path = "";
            } else if (choice == "2") {
                cout << (store->issue(enterOtp()) ? "ISSUED" : "REJECTED") << '\n';
            } else if (choice == "3") {
                ID id = parseUnsigned(ask("OTP ID: "));
                Code code = parseCode(ask("Six-digit code: "));
                Time now = parseTime(ask("Current time: "));
                cout << resultName(store->verify(id, code, now)) << '\n';
            } else if (choice == "4") {
                ID id = parseUnsigned(ask("OTP ID: "));
                cout << (store->revoke(id) ? "REVOKED" : "NOT ACTIVE / NOT FOUND") << '\n';
            } else if (choice == "5") {
                Time now = parseTime(ask("Current time: "));
                cout << "Removed: " << store->sweep(now) << '\n';
            } else if (choice == "6") {
                cout << "Records: " << store->size()
                          << "\nLogical bytes: " << store->memoryBytes() << '\n';
            } else if (choice == "7") {
                string file = ask("Dataset CSV path: ");
                auto fresh = makeStore(name);
                for (const Record& r : loadRecords(file))
                    if (!fresh->issue(r)) throw runtime_error("Invalid or duplicate record");
                store = move(fresh); // replace only after loading succeeds
                path = file;
                cout << "Loaded " << store->size() << " records\n";
            } else if (choice == "8") {
                string selected = chooseStore();
                string data = ask("Dataset CSV path (blank for sample): ");
                if (data.empty()) data = path.empty() ? "data_scripts/samples/otps_20.csv" : path;
                string trace = ask("Trace CSV path (blank for sample A): ");
                if (trace.empty()) trace = "data_scripts/samples/trace_20_A.csv";
                string out = ask("Export CSV path (blank to skip): ");
                one(selected, data, trace, out);
            } else if (choice == "9") {
                if (full() != 0) cout << "Generate datasets first; see README.\n";
            } else cout << "Choose 0-9.\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    }
}

// Flags are used by the experiment script; the viva uses the menu.
int main(int argc, char** argv) {
    try {
        if (argc == 1) { menu(); return 0; }
        string flag = argv[1];
        if (flag=="--worker" && argc==5) { printRow(cout, benchmark(argv[2],argv[3],argv[4])); return 0; }
        if (flag=="--full" && argc==2) return full()==0 ? 0 : 1;
        if (flag=="--one" && (argc==5||argc==6)) {
            one(argv[2],argv[3],argv[4],argc==6?argv[5]:""); return 0;
        }
        if (flag=="--interactive" && (argc==3||argc==4)) {
            menu(argv[2],argc==4?argv[3]:""); return 0;
        }
        if (flag=="--load" && argc==3) {
            cout << "Valid records: " << loadRecords(argv[2]).size() << '\n'; return 0;
        }
        cout << "Usage: otp_bench [--full | --load DATA | --one STORE DATA TRACE [EXPORT.csv] | --interactive STORE [DATA]]\n";
        return flag=="--help" ? 0 : 2;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n'; return 1;
    }
}
