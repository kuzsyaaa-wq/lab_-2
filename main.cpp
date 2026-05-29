#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <string>
#include <sstream>
#include <climits>

using namespace std;

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\n\r");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

void parseObject(const string& s, size_t& pos, vector<pair<string, string>>& fields) {
    while (pos < s.size() && s[pos] != '{') pos++;
    if (pos >= s.size()) return;
    pos++;

    while (true) {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r' || s[pos] == ','))
            pos++;
        if (pos >= s.size() || s[pos] == '}') break;

        if (s[pos] != '"') break;
        pos++;
        string key;
        while (pos < s.size() && s[pos] != '"') {
            key += s[pos];
            pos++;
        }
        if (pos < s.size() && s[pos] == '"') pos++;

        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == ':'))
            pos++;

        string value;
        if (s[pos] == '"') {
            pos++;
            while (pos < s.size() && s[pos] != '"') {
                value += s[pos];
                pos++;
            }
            if (pos < s.size() && s[pos] == '"') pos++;
        }
        else if (s[pos] == '[') {
            int bracket = 1;
            value += '[';
            pos++;
            while (pos < s.size() && bracket > 0) {
                if (s[pos] == '[') bracket++;
                else if (s[pos] == ']') bracket--;
                value += s[pos];
                pos++;
            }
        }
        else if (s[pos] == '{') {
            int brace = 1;
            value += '{';
            pos++;
            while (pos < s.size() && brace > 0) {
                if (s[pos] == '{') brace++;
                else if (s[pos] == '}') brace--;
                value += s[pos];
                pos++;
            }
        }
        else {
            while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ' ' && s[pos] != '\t' && s[pos] != '\n') {
                value += s[pos];
                pos++;
            }
            value = trim(value);
        }

        fields.push_back({ key, value });

        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            pos++;
        if (pos < s.size() && s[pos] == ',') pos++;
    }
    if (pos < s.size() && s[pos] == '}') pos++;
}

vector<pair<int, int>> parseWalletArray(const string& s) {
    vector<pair<int, int>> wallet;
    size_t pos = 0;
    while (pos < s.size() && s[pos] != '[') pos++;
    if (pos >= s.size()) return wallet;
    pos++;

    while (true) {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r' || s[pos] == ','))
            pos++;
        if (pos >= s.size() || s[pos] == ']') break;

        if (s[pos] != '[') break;
        pos++;

        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t')) pos++;
        int denom = 0;
        while (pos < s.size() && isdigit(s[pos])) {
            denom = denom * 10 + (s[pos] - '0');
            pos++;
        }

        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == ','))
            pos++;

        int cnt = 0;
        while (pos < s.size() && isdigit(s[pos])) {
            cnt = cnt * 10 + (s[pos] - '0');
            pos++;
        }

        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t')) pos++;
        if (pos < s.size() && s[pos] == ']') pos++;

        wallet.push_back({ denom, cnt });
    }

    sort(wallet.begin(), wallet.end());
    return wallet;
}

typedef vector<pair<int, int>> Dispense;

struct Task {
    vector<pair<int, int>> wallet;
    int amount;
    string strategy;
};

bool searchMAX(const vector<pair<int, int>>& wallet, int idx, int remaining, Dispense& current, Dispense& best) {
    if (remaining == 0) {
        best = current;
        return true;
    }
    if (idx < 0) return false;

    int denom = wallet[idx].first;
    int maxCnt = min(wallet[idx].second, remaining / denom);

    for (int cnt = maxCnt; cnt >= 0; --cnt) {
        if (cnt > 0) current.push_back({ denom, cnt });
        if (searchMAX(wallet, idx - 1, remaining - cnt * denom, current, best))
            return true;
        if (cnt > 0) current.pop_back();
    }
    return false;
}

bool searchMIN(const vector<pair<int, int>>& wallet, int idx, int remaining, Dispense& current, Dispense& best) {
    if (remaining == 0) {
        best = current;
        return true;
    }
    if (idx >= (int)wallet.size()) return false;

    int denom = wallet[idx].first;
    int maxCnt = min(wallet[idx].second, remaining / denom);

    for (int cnt = maxCnt; cnt >= 0; --cnt) {
        if (cnt > 0) current.push_back({ denom, cnt });
        if (searchMIN(wallet, idx + 1, remaining - cnt * denom, current, best))
            return true;
        if (cnt > 0) current.pop_back();
    }
    return false;
}

int computeUniformity(const Dispense& d, const vector<int>& denoms) {
    if (d.empty()) return INT_MAX;
    int minCnt = INT_MAX, maxCnt = 0;
    for (size_t i = 0; i < denoms.size(); ++i) {
        int cnt = 0;
        for (const auto& p : d) {
            if (p.first == denoms[i]) {
                cnt = p.second;
                break;
            }
        }
        if (cnt < minCnt) minCnt = cnt;
        if (cnt > maxCnt) maxCnt = cnt;
    }
    return maxCnt - minCnt;
}

vector<pair<int, int>> bestUniform;
int bestUniformDiff = INT_MAX;

void searchUniform(const vector<pair<int, int>>& wallet, int idx, int remaining, Dispense& current, const vector<int>& denoms) {
    if (remaining == 0) {
        int diff = computeUniformity(current, denoms);
        if (diff < bestUniformDiff) {
            bestUniformDiff = diff;
            bestUniform = current;
        }
        return;
    }
    if (idx >= (int)wallet.size()) return;

    int denom = wallet[idx].first;
    int maxCnt = min(wallet[idx].second, remaining / denom);

    for (int cnt = maxCnt; cnt >= 0; --cnt) {
        if (cnt > 0) current.push_back({ denom, cnt });
        searchUniform(wallet, idx + 1, remaining - cnt * denom, current, denoms);
        if (cnt > 0) current.pop_back();
    }
}

Dispense solveTask(const Task& task) {
    vector<pair<int, int>> wallet = task.wallet;

    if (task.strategy == "MAX") {
        Dispense current, best;
        if (searchMAX(wallet, (int)wallet.size() - 1, task.amount, current, best)) {
            sort(best.begin(), best.end());
            return best;
        }
    }
    else if (task.strategy == "MIN") {
        Dispense current, best;
        if (searchMIN(wallet, 0, task.amount, current, best)) {
            sort(best.begin(), best.end());
            return best;
        }
    }
    else if (task.strategy == "UNIFORM") {
        vector<int> denoms;
        for (const auto& p : wallet) denoms.push_back(p.first);

        bestUniform.clear();
        bestUniformDiff = INT_MAX;
        Dispense current;
        searchUniform(wallet, 0, task.amount, current, denoms);

        if (bestUniformDiff != INT_MAX) {
            sort(bestUniform.begin(), bestUniform.end());
            return bestUniform;
        }
    }

    return Dispense();
}

string toJSON(const Dispense& dispense) {
    if (dispense.empty()) {
        return "{\n    \"dispense\": []\n}";
    }

    stringstream ss;
    ss << "{\n    \"dispense\": [";
    for (size_t i = 0; i < dispense.size(); ++i) {
        if (i > 0) ss << ", ";
        ss << "[" << dispense[i].first << ", " << dispense[i].second << "]";
    }
    ss << "]\n}";
    return ss.str();
}

vector<Task> readTasks(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: cannot open " << filename << endl;
        return {};
    }

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    vector<Task> tasks;
    size_t pos = 0;

    while (pos < content.size() && content[pos] != '[') pos++;
    if (pos >= content.size()) return tasks;
    pos++;

    while (true) {
        while (pos < content.size() && (content[pos] == ' ' || content[pos] == '\t' || content[pos] == '\n' || content[pos] == '\r' || content[pos] == ','))
            pos++;
        if (pos >= content.size() || content[pos] == ']') break;

        vector<pair<string, string>> fields;
        parseObject(content, pos, fields);

        Task task;
        for (const auto& f : fields) {
            if (f.first == "wallet") {
                task.wallet = parseWalletArray(f.second);
            }
            else if (f.first == "amount") {
                task.amount = stoi(f.second);
            }
            else if (f.first == "strategy") {
                task.strategy = f.second;
                if (!task.strategy.empty() && task.strategy.front() == '"') {
                    task.strategy = task.strategy.substr(1, task.strategy.size() - 2);
                }
            }
        }

        if (!task.wallet.empty() && task.amount > 0 && !task.strategy.empty()) {
            tasks.push_back(task);
        }
    }

    return tasks;
}

int main() {
    const string inputFile = "input.json";
    const string outputFile = "output.json";

    vector<Task> tasks = readTasks(inputFile);

    ofstream out(outputFile);
    if (!out.is_open()) {
        cerr << "Error: cannot create " << outputFile << endl;
        return 1;
    }

    out << "[\n";
    for (size_t i = 0; i < tasks.size(); ++i) {
        Dispense result = solveTask(tasks[i]);
        out << toJSON(result);
        if (i != tasks.size() - 1) out << ",";
        out << "\n";
    }
    out << "]\n";
    out.close();

    return 0;
}