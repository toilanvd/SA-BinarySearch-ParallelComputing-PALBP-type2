#include <bits/stdc++.h>

using namespace std;

int ceilDiv(int x, int y){
    if(x == 0) return 0;
    else return (x - 1) / y + 1;
}

const int INF = 1e6;
const int MAXN = 300;
const int MAXWSTSIZE = 4;

const int STARTTEMP = 400;
const int DECTEMP = 1;
const double COOLING_RATE = 0.985;
const int LOOPTIME = 100;
const int SA_REPEAT = 1;

// Structure for collecting candidates before parallel processing
struct CandidateMove {
    int srcWst;
    int srcTaskIdx;
    int dstWst;
    int dstTaskIdx; // -1 = move, >=0 = swap
};

// ====================== INPUT STRUCTURES ======================
struct task{
    int worktime;
    vector<int> edge, originEdge, revEdge;
};

struct edge_reserve{
    vector<int> edge, originEdge, revEdge;
};

int M, N, W;
task taskList[MAXN + 5];
edge_reserve edge_rs[MAXN + 5];

void readInput(){
    cin >> M >> W >> N;
    for(int i = 1; i <= M; i++){
        cin >> taskList[i].worktime;
    }
    int numOfEdges; cin >> numOfEdges;
    while(numOfEdges--){
        int u, v; cin >> u >> v;
        taskList[u].edge.push_back(v); taskList[u].originEdge.push_back(v);
        taskList[v].revEdge.push_back(u);
        edge_rs[u].edge.push_back(v); edge_rs[u].originEdge.push_back(v);
        edge_rs[v].revEdge.push_back(u);
    }
}

// ====================== SOLUTION STRUCTURE ======================
struct workstation{
    vector<int> tasks;
    int totalTime;
};

struct solution{
    vector<workstation> wsts;
    int oversized = 0;
    int R = 0;
    int taskToWst[MAXN + 5] = {};
};

void buildTaskMap(solution* sol){
    for(int i = 0; i < (int)(*sol).wsts.size(); i++){
        for(int j = 0; j < (int)(*sol).wsts[i].tasks.size(); j++){
            (*sol).taskToWst[(*sol).wsts[i].tasks[j]] = i;
        }
    }
}

void calWorkstationStat(workstation* wst){
    (*wst).totalTime = 0;
    for(int t : (*wst).tasks) (*wst).totalTime += taskList[t].worktime;
}

// Cycle time calculation - binary search starts from 1
void calSolutionStat(solution* sol){
    for(auto& wst : (*sol).wsts){
        calWorkstationStat(&wst);
    }

    int le = 1;                // start from 1 (correct and logical lower bound)
    int ri = INF;
    while(le < ri){
        int mid = (le + ri) / 2;
        bool hasOversizedWst = false;
        int workers = 0;
        for(auto& wst : (*sol).wsts){
            workers += max(1, ceilDiv(wst.totalTime, mid));
            if(ceilDiv(wst.totalTime, mid) > MAXWSTSIZE){
                hasOversizedWst = true;
                break;
            }
        }
        if(hasOversizedWst || workers > N) le = mid + 1;
        else ri = mid;
    }
    (*sol).R = le;

    (*sol).oversized = 0;
    for(auto& wst : (*sol).wsts)
        (*sol).oversized += max(0, ceilDiv(wst.totalTime, (*sol).R) - MAXWSTSIZE);
}

void printSolution(solution sol){
    calSolutionStat(&sol);
    cout << "R = " << sol.R << ", oversized = " << sol.oversized << endl;
    for(int i = 0; i < W; i++){
        cout << "Workstation " << i + 1 << ": {";
        sort(sol.wsts[i].tasks.begin(), sol.wsts[i].tasks.end());
        for(size_t j = 0; j < sol.wsts[i].tasks.size(); j++){
            if(j) cout << ", ";
            cout << sol.wsts[i].tasks[j];
        }
        cout << "} --> n = " << max(1, ceilDiv(sol.wsts[i].totalTime, sol.R)) << endl;
    }
}

// ====================== NEW VALID SOLUTION - WORKSTATION GRAPH ======================
bool validSolution(solution* sol){
    int n = (int)sol->wsts.size();
    vector<vector<int>> adj(n);
    vector<vector<bool>> hasEdge(n, vector<bool>(n, false));

    // Build condensed graph: edge u -> v if there is any precedence from a task in u to a task in v
    for(int u = 1; u <= M; u++){
        int wu = sol->taskToWst[u];
        for(int v : taskList[u].originEdge){
            int wv = sol->taskToWst[v];
            if(wu != wv && !hasEdge[wu][wv]){
                hasEdge[wu][wv] = true;
                adj[wu].push_back(wv);
            }
        }
    }

    // Cycle detection on workstation graph
    vector<int> color(n, 0); // 0 = white, 1 = gray, 2 = black

    auto dfsCycle = [&](auto&& self, int u) -> bool {
        color[u] = 1;
        for(int v : adj[u]){
            if(color[v] == 1) return true;
            if(color[v] == 0 && self(self, v)) return true;
        }
        color[u] = 2;
        return false;
    };

    for(int i = 0; i < n; i++){
        if(color[i] == 0 && dfsCycle(dfsCycle, i)) return false;
    }
    return true;
}

bool cmpSolution(const solution& X, const solution& Y){
    if(X.oversized != Y.oversized) return X.oversized < Y.oversized;
    return X.R < Y.R;
}

// ====================== RESET & INITIAL SOLUTION ======================
void resetAllVariables(){
    for(int i = 1; i <= M; i++){
        taskList[i].edge.clear();
        taskList[i].originEdge.clear();
        taskList[i].revEdge.clear();
        for(size_t j = 0; j < edge_rs[i].edge.size(); j++) taskList[i].edge.push_back(edge_rs[i].edge[j]);
        for(size_t j = 0; j < edge_rs[i].originEdge.size(); j++) taskList[i].originEdge.push_back(edge_rs[i].originEdge[j]);
        for(size_t j = 0; j < edge_rs[i].revEdge.size(); j++) taskList[i].revEdge.push_back(edge_rs[i].revEdge[j]);
    }
}

solution findDummySolution(){
    solution curRes;
    for(int i = 1; i <= W; i++){
        workstation wst;
        if(i == 1){
            for(int j = 1; j <= M; j++) wst.tasks.push_back(j);
        }
        curRes.wsts.push_back(wst);
    }
    buildTaskMap(&curRes);
    return curRes;
}

// ====================== getNeighbor - LOCK-FREE + HARDWARE THREADS ======================
solution getNeighbor(solution curRes, double temperature){
    vector<CandidateMove> candidates;

    // Collect MOVE + SWAP
    for(int i = 0; i < W; i++){
        for(int j = 0; j < (int)curRes.wsts[i].tasks.size(); j++){
            for(int k = 0; k < W; k++){
                if(k == i) continue;
                if(k < i && curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 1) continue;
                if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 0) continue;
                candidates.push_back({i, j, k, -1});
            }
        }
    }
    for(int i = 0; i < W; i++){
        for(int j = 0; j < (int)curRes.wsts[i].tasks.size(); j++){
            for(int k = i+1; k < W; k++){
                for(int t = 0; t < (int)curRes.wsts[k].tasks.size(); t++){
                    if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 1) continue;
                    candidates.push_back({i, j, k, t});
                }
            }
        }
    }

    if(candidates.empty()) return curRes;

    // ==================== LOCK-FREE PART ====================
    unsigned int numThreads = std::thread::hardware_concurrency();
    if(numThreads == 0) numThreads = 24u;

    vector<vector<solution>> threadSolLists(numThreads);

    auto applyCandidate = [&](const CandidateMove& cand, unsigned int threadId) {
        solution tempRes = curRes;

        int i = cand.srcWst, j = cand.srcTaskIdx, k = cand.dstWst;

        if(cand.dstTaskIdx == -1){ // MOVE
            int u = tempRes.wsts[i].tasks[j];
            tempRes.wsts[k].tasks.push_back(u);
            tempRes.wsts[i].tasks.erase(tempRes.wsts[i].tasks.begin() + j);
            tempRes.taskToWst[u] = k;
        } else { // SWAP
            int t = cand.dstTaskIdx;
            int u = tempRes.wsts[i].tasks[j];
            int v = tempRes.wsts[k].tasks[t];
            tempRes.wsts[i].tasks.push_back(v);
            tempRes.wsts[k].tasks.push_back(u);
            tempRes.wsts[i].tasks.erase(tempRes.wsts[i].tasks.begin() + j);
            tempRes.wsts[k].tasks.erase(tempRes.wsts[k].tasks.begin() + t);
            tempRes.taskToWst[u] = k;
            tempRes.taskToWst[v] = i;
        }

        buildTaskMap(&tempRes);

        if(validSolution(&tempRes)){
            calSolutionStat(&tempRes);
            threadSolLists[threadId].push_back(std::move(tempRes));
        }
    };

    std::vector<std::thread> threads;
    size_t total = candidates.size();
    size_t chunkSize = (total + numThreads - 1) / numThreads;

    for(unsigned int th = 0; th < numThreads; ++th){
        size_t start = th * chunkSize;
        size_t end = std::min(start + chunkSize, total);
        if(start >= end) break;
        threads.emplace_back([&, start, end, th](){
            for(size_t idx = start; idx < end; ++idx){
                applyCandidate(candidates[idx], th);
            }
        });
    }
    for(auto& thrd : threads) thrd.join();

    vector<solution> solList;
    for(auto& vec : threadSolLists){
        for(auto& s : vec) solList.push_back(std::move(s));
    }

    if(solList.empty()) return curRes;

    int choice = ceil((double)solList.size() * temperature / (double)STARTTEMP);
    if((int)solList.size() > choice){
        std::partial_sort(solList.begin(), solList.begin() + choice, solList.end(), cmpSolution);
        solList.resize(choice);
    } else {
        std::sort(solList.begin(), solList.end(), cmpSolution);
    }

    return solList[rand() % (int)solList.size()];
}

// ====================== getRandomNeighbor (50/50 move or swap, no retry) ======================
solution getRandomNeighbor(solution curRes) {
    int u = rand() % M + 1;
    int i = curRes.taskToWst[u];

    vector<int> neighborWsts;
    for(int v : taskList[u].originEdge){
        int wv = curRes.taskToWst[v];
        if(wv != i) neighborWsts.push_back(wv);
    }
    for(int v : taskList[u].revEdge){
        int wv = curRes.taskToWst[v];
        if(wv != i) neighborWsts.push_back(wv);
    }
    sort(neighborWsts.begin(), neighborWsts.end());
    neighborWsts.erase(unique(neighborWsts.begin(), neighborWsts.end()), neighborWsts.end());

    int k;
    if(neighborWsts.empty()){
        k = rand() % (W - 1);
        if(k >= i) k++;
    } else {
        k = neighborWsts[rand() % neighborWsts.size()];
    }

    int j = (int)(find(curRes.wsts[i].tasks.begin(), curRes.wsts[i].tasks.end(), u) - curRes.wsts[i].tasks.begin());

    solution temp = curRes;
    bool isMove = (rand() % 2 == 0);

    if(isMove){
        if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 0) return curRes;
        temp.wsts[k].tasks.push_back(u);
        temp.wsts[i].tasks.erase(temp.wsts[i].tasks.begin() + j);
        temp.taskToWst[u] = k;
    }
    else {
        if(curRes.wsts[k].tasks.empty()) return curRes;
        if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 1) return curRes;
        int t = rand() % curRes.wsts[k].tasks.size();
        int v = temp.wsts[k].tasks[t];
        temp.wsts[i].tasks.push_back(v);
        temp.wsts[k].tasks.push_back(u);
        temp.wsts[i].tasks.erase(temp.wsts[i].tasks.begin() + j);
        temp.wsts[k].tasks.erase(temp.wsts[k].tasks.begin() + t);
        temp.taskToWst[u] = k;
        temp.taskToWst[v] = i;
    }

    if(validSolution(&temp)){
        calSolutionStat(&temp);
        return temp;
    }
    return curRes;
}

// ====================== getBestNeighbor - PARALLEL + LOCK-FREE ======================
solution getBestNeighbor(solution curRes) {
    vector<CandidateMove> candidates;
    // Collect MOVE + SWAP
    for(int i = 0; i < W; i++){
        for(int j = 0; j < (int)curRes.wsts[i].tasks.size(); j++){
            for(int k = 0; k < W; k++){
                if(k == i) continue;
                if(k < i && curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 1) continue;
                if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 0) continue;
                candidates.push_back({i, j, k, -1});
            }
        }
    }
    for(int i = 0; i < W; i++){
        for(int j = 0; j < (int)curRes.wsts[i].tasks.size(); j++){
            for(int k = i+1; k < W; k++){
                for(int t = 0; t < (int)curRes.wsts[k].tasks.size(); t++){
                    if(curRes.wsts[i].tasks.size() == 1 && curRes.wsts[k].tasks.size() == 1) continue;
                    candidates.push_back({i, j, k, t});
                }
            }
        }
    }

    if(candidates.empty()) return curRes;

    // ==================== LOCK-FREE PARALLEL ====================
    unsigned int numThreads = std::thread::hardware_concurrency();
    if(numThreads == 0) numThreads = 24u;

    vector<solution> threadBest(numThreads);
    vector<bool> threadHasFound(numThreads, false);

    auto processCandidate = [&](const CandidateMove& cand, unsigned int threadId) {
        solution temp = curRes;

        int i = cand.srcWst, j = cand.srcTaskIdx, k = cand.dstWst;

        if(cand.dstTaskIdx == -1){ // MOVE
            int u = temp.wsts[i].tasks[j];
            temp.wsts[k].tasks.push_back(u);
            temp.wsts[i].tasks.erase(temp.wsts[i].tasks.begin() + j);
            temp.taskToWst[u] = k;
        } else { // SWAP
            int t = cand.dstTaskIdx;
            int u = temp.wsts[i].tasks[j];
            int v = temp.wsts[k].tasks[t];
            temp.wsts[i].tasks.push_back(v);
            temp.wsts[k].tasks.push_back(u);
            temp.wsts[i].tasks.erase(temp.wsts[i].tasks.begin() + j);
            temp.wsts[k].tasks.erase(temp.wsts[k].tasks.begin() + t);
            temp.taskToWst[u] = k;
            temp.taskToWst[v] = i;
        }

        buildTaskMap(&temp);

        if(validSolution(&temp)){
            calSolutionStat(&temp);
            if(!threadHasFound[threadId] || cmpSolution(temp, threadBest[threadId])){
                threadBest[threadId] = std::move(temp);
                threadHasFound[threadId] = true;
            }
        }
    };

    std::vector<std::thread> threads;
    size_t total = candidates.size();
    size_t chunkSize = (total + numThreads - 1) / numThreads;

    for(unsigned int th = 0; th < numThreads; ++th){
        size_t start = th * chunkSize;
        size_t end = std::min(start + chunkSize, total);
        if(start >= end) break;
        threads.emplace_back([&, start, end, th](){
            for(size_t idx = start; idx < end; ++idx){
                processCandidate(candidates[idx], th);
            }
        });
    }
    for(auto& thrd : threads) thrd.join();

    solution globalBest = curRes;
    bool found = false;
    for(unsigned int th = 0; th < numThreads; ++th){
        if(threadHasFound[th] && (!found || cmpSolution(threadBest[th], globalBest))){
            globalBest = std::move(threadBest[th]);
            found = true;
        }
    }
    return found ? globalBest : curRes;
}

bool areEqualSolutions(solution X, solution Y){
    if((int)X.wsts.size() != (int)Y.wsts.size()) return false;
    for(int i = 0; i < (int)X.wsts.size(); i++){
        if(X.wsts[i].tasks != Y.wsts[i].tasks) return false;
    }
    return true;
}

// ====================== SIMULATED ANNEALING ======================
solution tuneSolution(solution curRes){
    double temperature = STARTTEMP;
    solution bestRes = curRes;
    calSolutionStat(&bestRes);

    for(int temperature_timer = 1; temperature_timer <= STARTTEMP; temperature_timer++){
        bool improved = false;
        for(int timer = 1; timer <= LOOPTIME; timer++){
            solution tempRes;
            do{
                tempRes = getRandomNeighbor(curRes);
            }while(areEqualSolutions(tempRes, curRes));
            if(cmpSolution(tempRes, curRes)) curRes = tempRes;
            else if(rand() % STARTTEMP + 1 <= (int)ceil(temperature)) curRes = tempRes;
            if(cmpSolution(curRes, bestRes)){
                bestRes = curRes;
                improved = true;
            }
        }
        if(!improved){
            solution tempRes = getBestNeighbor(curRes);
            if(cmpSolution(tempRes, curRes)) curRes = tempRes;
            else if(rand() % STARTTEMP + 1 <= (int)ceil(temperature)) curRes = tempRes;
            if(cmpSolution(curRes, bestRes)) bestRes = curRes;
        }

        calSolutionStat(&bestRes);
        temperature *= COOLING_RATE;
    }
    return bestRes;
}

solution SAforALBP1(){
    solution bestRes;
    for(int t = 1; t <= SA_REPEAT; t++){
        resetAllVariables();
        solution curRes = findDummySolution();
        curRes = tuneSolution(curRes);
        if(t == 1 || cmpSolution(curRes, bestRes)) bestRes = curRes;
    }
    return bestRes;
}

solution solve(){
    return SAforALBP1();
}

int main(){
    auto wall0 = chrono::steady_clock::now();
    clock_t cpu0 = clock();

    srand(time(NULL));
    readInput();
    printSolution(solve());

    clock_t cpu1 = clock();
    auto wall1 = chrono::steady_clock::now();

    double wallSec = chrono::duration<double>(wall1 - wall0).count();

    cout << fixed << setprecision(3);
    cout << "Wall time : " << wallSec << "s" << endl;
    return 0;
}
