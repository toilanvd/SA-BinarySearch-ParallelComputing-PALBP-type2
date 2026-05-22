#include <bits/stdc++.h>

using namespace std;

const double eps = 1e-9;
const int INF = 1e9;

const int MAXN = 100; // Maximum number of tasks
const int MAXGROUPSIZE = 3;

const int STARTTEMP = 100;
const int DECTEMP = 5;
const double COOLRATE = 1.0/1.027;
const int LOOPTIME = 200;

const int SA_REPEAT = 1; // Ideally SA_REPEAT = 1

// Structure for collecting all possible moves/swaps before parallel processing
struct CandidateMove {
    int srcGroup;
    int srcTaskIdx;
    int dstGroup;    // == (int)curRes.groups.size() means "new group"
    int dstTaskIdx;  // -1 = move, >=0 = swap
};

///* Read input

struct task{
    string machine;
    string machine_name;
    int type;
    double worktime;
    int status;
    int level;
    vector<int> edge, originEdge;
    vector<int> revEdge;
};

struct backup_edge{
    vector<int> edge, originEdge;
    vector<int> revEdge;
    int status;
};

int N, NConst, DeltaPercent;
double Delta;
task taskList[MAXN + 5];
backup_edge bku_edge[MAXN + 5];

void readInput(){
    cin >> N >> NConst >> DeltaPercent;
    Delta = (double)DeltaPercent / 100.0;
    for(int i = 1; i <= N; i++){
        int ign;
        cin >> ign >> taskList[i].machine >> taskList[i].type >> taskList[i].worktime >> taskList[i].level ;
        taskList[i].status = 1;
        bku_edge[i].status = 1;
    }

    int M; cin >> M;
    while(M--){
        int u, v; cin >> u >> v;
        taskList[u].edge.push_back(v); taskList[u].originEdge.push_back(v);
        taskList[v].revEdge.push_back(u);
        bku_edge[u].edge.push_back(v); bku_edge[u].originEdge.push_back(v);
        bku_edge[v].revEdge.push_back(u);
    }

}

///* Find a good initial solution

struct solution{
    int workers;
    int balancedGroup;
    double balance;
    vector<vector<int> > groups;

    int oversized;
    double R;
};

solution curRes, finalRes;

set<int> reachableTask;
set<int> groupElements;

bool dfs1(int u, int rev){
    if(rev == -1
       && groupElements.find(u) == groupElements.end()
       && reachableTask.find(u) != reachableTask.end())
        return true;

    reachableTask.insert(u * rev);

    if(rev == 1){
        for(int i = 0; i < (int)taskList[u].edge.size(); i++){
            int v = taskList[u].edge[i];
            if(taskList[v].status < 0) v = -taskList[v].status;
            if(reachableTask.find(v * rev) == reachableTask.end())
                dfs1(v, rev);
        }
    }
    else{
        for(int i = 0; i < (int)taskList[u].revEdge.size(); i++){
            int v = taskList[u].revEdge[i];
            if(taskList[v].status < 0) v = -taskList[v].status;
            if(reachableTask.find(v * rev) == reachableTask.end() && dfs1(v, rev))
                return true;
        }
    }

    return false;
}

bool tooLargeOrBadPair(vector<int> group){
    // not more than MAXGROUPSIZE tasks
    if((int)group.size() > MAXGROUPSIZE) return true;

    // not more than 2 machine
    set<string> machine;
    for(int i = 0; i < (int)group.size(); i++)
        machine.insert(taskList[group[i]].machine);
    if((int)machine.size() > 2) return true;

    // no 1-1 or 1-2 pair
    set<int> type;
    for(int i = 0; i < (int)group.size(); i++)
        type.insert(taskList[group[i]].type);
    if((int)machine.size() == 2){
        if((int)type.size() == 1 && type.find(1) != type.end()) return true;
        if(type.find(1) != type.end() && type.find(2) != type.end()) return true;
    }

    //
    return false;
}

bool validGroup(vector<int> group){
    if(tooLargeOrBadPair((group))) return false;

    // no cycle between 2 groups
    reachableTask.clear();
    groupElements.clear();
    for(int i = 0; i < (int)group.size(); i++){
        groupElements.insert(group[i]);
        dfs1(group[i], 1);
    }
    for(int i = 0; i < (int)group.size(); i++)
        if(dfs1(group[i], -1)) return false;

    return true;
}

struct groupStat{
    int workers;
    int workerSaved;
    int balanced;
    int tasks;
    double TimeWork;
    double Rj;

    int oversized;
};

groupStat calGroupStat(vector<int> group, double R){
    double Rmin = R - Delta * R;
    double Rmax = R + Delta * R;

    groupStat stat;
    double totalTime = 0;
    int baseWorkers = 0;
    for(int i = 0; i < (int)group.size(); i++){
        totalTime += taskList[group[i]].worktime;
        double time = taskList[group[i]].worktime;
        if(time <= Rmax + eps) baseWorkers ++;
        else if(time <= 2*Rmax + eps) baseWorkers += 2;
        else if(time <= 3*Rmax + eps) baseWorkers += 3;
        else baseWorkers = 0;
    }

    if(totalTime <= Rmax + eps){
        stat.workers = 1;
        stat.workerSaved = baseWorkers - 1;
    }
    else if(totalTime <= 2*Rmax + eps){
        stat.workers = 2;
        stat.workerSaved = baseWorkers - 2;
    }
    else if(totalTime <= 3*Rmax + eps){
        stat.workers = 3;
        stat.workerSaved = baseWorkers - 3;
    }
    else{
        stat.workers = (int)ceil(totalTime / R);
        stat.workerSaved = 0;
    }
    stat.TimeWork = totalTime;
    stat.Rj = totalTime/stat.workers;
    stat.balanced = (stat.workers <= 3 && stat.Rj >= Rmin - eps) ? 1 : 0;
    stat.tasks = (int)group.size();
    stat.oversized = max(0, stat.workers - 3);
    return stat;
}

vector<int> curBestGroup;

void cmpGroup(vector<int> group){
    if (rand() % 100 >= 50) curBestGroup = group;
}

void findGroup(int t, vector<int> group, int lastTask){
    if(lastTask != 0){
        taskList[lastTask].status = 2;
        group.push_back(lastTask);
    }

    if(t == MAXGROUPSIZE){
        if(validGroup(group)) cmpGroup(group);
    }
    else{
        findGroup(t + 1, group, 0);
        for(int i = 1; i <= N; i++){
            if(taskList[i].status == 1){
                findGroup(t + 1, group, i);
            }
        }
    }

    if(lastTask != 0){
        taskList[lastTask].status = 1;
        group.pop_back();
    }
}

void calSolutionStat(solution* sol){
    double le_R = 0, ri_R = INF;
    for(int timer = 1; timer <= 50; timer++){
        double R = (le_R + ri_R) / 2;
        int workers_cnt = 0;
        bool hasOversizedGroup = false;
        for(int i = 0; i < (int)(*sol).groups.size(); i++){
            groupStat stat = calGroupStat((*sol).groups[i], R);
            workers_cnt += stat.workers;
            if(stat.workers > 3){
                hasOversizedGroup = true;
                break;
            }
        }
        if(hasOversizedGroup || workers_cnt > NConst) le_R = R + eps;
        else ri_R = R;
    }

    (*sol).R = ri_R;
    (*sol).workers = 0;
    (*sol).balancedGroup = 0;
    (*sol).oversized = 0;
    for(int i = 0; i < (int)(*sol).groups.size(); i++){
        groupStat stat = calGroupStat((*sol).groups[i], (*sol).R);
        (*sol).workers += stat.workers;
        (*sol).balancedGroup += stat.balanced;
        (*sol).oversized += stat.oversized;
    }
    (*sol).balance = (double)(*sol).balancedGroup / (double)(*sol).groups.size();
}

void printSolution(solution sol){
    calSolutionStat(&sol);
    int totalWorkers = 0;
    int totalWorkerSaved = 0;
    int balancedGroups = 0;

    cout.precision(3);
    cout << "Optimal R = " << fixed << sol.R << ", oversized = " << sol.oversized << endl;

    for(int i = 0; i < (int)sol.groups.size(); i++)
        sort(sol.groups[i].begin(), sol.groups[i].end());
    sort(sol.groups.begin(), sol.groups.end());

    cout << (int)sol.groups.size() << " groups" << endl;
    for(int i = 0; i < (int)sol.groups.size(); i++){
        cout << "Group " << i + 1 << ":";
        for(int j = 0; j < (int)sol.groups[i].size(); j++){
            cout << " " << sol.groups[i][j];
        }

        groupStat stat = calGroupStat(sol.groups[i], sol.R);
        totalWorkers += stat.workers;
        balancedGroups += stat.balanced;
        totalWorkerSaved += stat.workerSaved;
        cout << " -- W: " << stat.workers << ", S: " << stat.workerSaved << ", T: " << stat.TimeWork <<", Rj: " << stat.Rj ;
        if(stat.balanced == 1) cout << " YES" << endl; else cout << " NO" << endl;
    }

    cout << totalWorkers << " workers, " << totalWorkerSaved << " saved, ";
    cout << 100.0 * (double)balancedGroups / (double)sol.groups.size() << "%" << endl;
}

void resetAllVariable()
{
    finalRes.balance = 0;
    finalRes.balancedGroup = 0;
    finalRes.groups.clear();
    finalRes.workers = 0;
    finalRes.oversized = 0;
    finalRes.R = 0;

    curRes.balance = 0;
    curRes.balancedGroup = 0;
    curRes.groups.clear();
    curRes.workers = 0;
    curRes.oversized = 0;
    curRes.R = 0;

    for(int i = 1; i <= N; i++){
        taskList[i].status = 1;
        taskList[i].edge.clear();
        taskList[i].originEdge.clear();
        taskList[i].revEdge.clear();
        for (int a1 = 0; a1 < bku_edge[i].edge.size(); a1++)
        {
            taskList[i].edge.push_back(bku_edge[i].edge[a1]);
        }
        for (int a1 = 0; a1 < bku_edge[i].originEdge.size(); a1++)
        {
            taskList[i].originEdge.push_back(bku_edge[i].originEdge[a1]);
        }
        for (int a1 = 0; a1 < bku_edge[i].revEdge.size(); a1++)
        {
            taskList[i].revEdge.push_back(bku_edge[i].revEdge[a1]);
        }
    }

}

void findSolution(){
    resetAllVariable();

    while(true){
    	bool remain = false;
    	int zeroInDegreeNode = -1;
    	for(int u = 1; u <= N; u++){
    		if(taskList[u].status != 1) continue;
    		bool zeroInDegree = true;
    		for(int i = 0; i < (int)taskList[u].revEdge.size(); i++){
    			int x = taskList[u].revEdge[i];
    			if(taskList[x].status <= 0) continue;
    			zeroInDegree = false;
    		}
    		if(zeroInDegree){
    			zeroInDegreeNode = u;
    			remain = true;
    			break;
    		}
    	}
    	if(!remain) break;

        int curNode = zeroInDegreeNode;
        curBestGroup.clear();
        curBestGroup.push_back(curNode);
        vector<int> group;
        findGroup(1, group, curNode);

        taskList[curNode].status = 0;
        for(int j = 1; j < (int)curBestGroup.size(); j++){
            int x = curBestGroup[j];
            for(int k = 0; k < (int)taskList[x].edge.size(); k++)
                taskList[curNode].edge.push_back(taskList[x].edge[k]);
            taskList[x].edge.clear();

            for(int k = 0; k < (int)taskList[x].revEdge.size(); k++)
                taskList[curNode].revEdge.push_back(taskList[x].revEdge[k]);
            taskList[x].revEdge.clear();

            taskList[x].status = -curNode;
        }

        curRes.groups.push_back(curBestGroup);
    }

    calSolutionStat(&curRes);
    finalRes = curRes;
}

///* Tune solution

thread_local int visits[MAXN + 5];
thread_local int visitsCnt = 0;

int findGroupIndex(int u, solution* sol){
    for(int i = 0; i < (int)(*sol).groups.size(); i++){
        for(int j = 0; j < (int)(*sol).groups[i].size(); j++){
            if((*sol).groups[i][j] == u) return i;
        }
    }
}

bool dfs2(int u, int curGroupIndex, solution* sol){
    visits[u] = visitsCnt;
    int uGroupIndex = findGroupIndex(u, sol);

    for(int i = 0; i < (int)(*sol).groups[uGroupIndex].size(); i++){
        int v = (*sol).groups[uGroupIndex][i];
        if(visits[v] != visitsCnt && dfs2(v, curGroupIndex, sol)) return true;
    }

    for(int i = 0; i < (int)taskList[u].originEdge.size(); i++){
        int v = taskList[u].originEdge[i], vGroupIndex = findGroupIndex(v, sol);
        if(uGroupIndex != curGroupIndex && vGroupIndex == curGroupIndex) return true;
        if(visits[v] == visitsCnt) continue;
        if(dfs2(v, curGroupIndex, sol)) return true;
    }

    return false;
}

bool validSolution(solution* sol){
    for(int i = 0; i < (int)(*sol).groups.size(); i++)
        if(tooLargeOrBadPair((*sol).groups[i])) return false;

    // no cycle between 2 groups
    for(int i = 0; i < (int)(*sol).groups.size(); i++){
        visitsCnt++;
        if(dfs2((*sol).groups[i][0], i, sol)) return false;
    }

    return true;
}


// cmpSolution() returns true if X > Y, false otherwise
bool cmpSolution(solution X, solution Y){
    if(X.oversized < Y.oversized) return true;
    else if(X.oversized > Y.oversized) return false;
    else if(X.R + eps < Y.R) return true;
    else if(X.R > Y.R + eps) return false;
    else if (X.workers < Y.workers) return true;
    else if (X.workers > Y.workers) return false;
    else return X.balance > Y.balance + eps;
}

solution getNeighbor(int choice){
    int G = (int)curRes.groups.size();
    vector<CandidateMove> candidates;

    // Collect MOVE candidates (including move to new group)
    for(int i = 0; i < G; i++){
        for(int j = 0; j < (int)curRes.groups[i].size(); j++){
            for(int k = 0; k <= G; k++){  // k == G means new group
                if(k == i) continue;
                if(k < i && (int)curRes.groups[i].size() == 1 && (int)curRes.groups[k].size() == 1) continue;
                if(k < G){
                    // normal move to existing group k
                } else {
                    // move to new group: only valid if source has > 1 task
                    if((int)curRes.groups[i].size() <= 1) continue;
                }
                candidates.push_back({i, j, k, -1});
            }
        }
    }

    // Collect SWAP candidates
    for(int i = 0; i < G; i++){
        for(int j = 0; j < (int)curRes.groups[i].size(); j++){
            for(int k = i+1; k < G; k++){
                for(int t = 0; t < (int)curRes.groups[k].size(); t++){
                    if((int)curRes.groups[i].size() == 1 && (int)curRes.groups[k].size() == 1) continue;
                    candidates.push_back({i, j, k, t});
                }
            }
        }
    }

    if(candidates.empty()) return curRes;

    // ==================== LOCK-FREE PARALLEL ====================
    unsigned int numThreads = std::thread::hardware_concurrency();
    if(numThreads == 0) numThreads = 12u;

    vector<vector<solution>> threadSolLists(numThreads);

    auto applyCandidate = [&](const CandidateMove& cand, unsigned int threadId) {
        solution tempRes = curRes;
        int i = cand.srcGroup, j = cand.srcTaskIdx, k = cand.dstGroup;

        if(cand.dstTaskIdx == -1){ // MOVE
            if(k < (int)tempRes.groups.size()){
                tempRes.groups[k].push_back(tempRes.groups[i][j]);
                tempRes.groups[i].erase(tempRes.groups[i].begin() + j);
                if(tempRes.groups[i].empty()) tempRes.groups.erase(tempRes.groups.begin() + i);
            } else {
                // move to new group
                vector<int> newGroup; newGroup.push_back(tempRes.groups[i][j]);
                tempRes.groups.push_back(newGroup);
                tempRes.groups[i].erase(tempRes.groups[i].begin() + j);
            }
        } else { // SWAP
            int t = cand.dstTaskIdx;
            tempRes.groups[i].push_back(tempRes.groups[k][t]);
            tempRes.groups[k].push_back(tempRes.groups[i][j]);
            tempRes.groups[i].erase(tempRes.groups[i].begin() + j);
            tempRes.groups[k].erase(tempRes.groups[k].begin() + t);
        }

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

    // Merge results from all threads
    vector<solution> solList;
    for(auto& vec : threadSolLists){
        for(auto& s : vec){
            if(cmpSolution(s, finalRes)) finalRes = s;
            solList.push_back(std::move(s));
        }
    }

    if(solList.empty()) return curRes;

    // partial_sort then random pick among top `choice`
    int pick = min(choice, (int)solList.size());
    if((int)solList.size() > pick){
        std::partial_sort(solList.begin(), solList.begin() + pick, solList.end(), cmpSolution);
        solList.resize(pick);
    } else {
        std::sort(solList.begin(), solList.end(), cmpSolution);
    }

    return solList[rand() % (int)solList.size()];
}

void tuneSolution(){
    ///* Simulated annealing
    int temperature = STARTTEMP;
    int choice = (STARTTEMP - 1) / DECTEMP + 1;

    while(temperature > 0){
        for(int i = 1; i <= LOOPTIME; i++){
            solution tempRes = getNeighbor(choice);
            if(tempRes.groups == curRes.groups) break;
            if(cmpSolution(tempRes, curRes)) curRes = tempRes;
            else if(rand() % STARTTEMP + 1 <= temperature) curRes = tempRes;
        }

        temperature -= DECTEMP;
        choice--;
    }
}

///* Find solution

solution SAforALBP2(){
    solution bestRes;
    for(int t = 1; t <= SA_REPEAT; t++){
        findSolution();
        tuneSolution();
        if(t == 1) bestRes = finalRes;
        else if(cmpSolution(finalRes, bestRes)) bestRes = finalRes;
    }
    return bestRes;
}

int main(){
    auto wall0 = chrono::steady_clock::now();
    clock_t cpu0 = clock();

    srand(time(NULL));
    readInput();
    printSolution(SAforALBP2());

    clock_t cpu1 = clock();
    auto wall1 = chrono::steady_clock::now();

    double wallSec = chrono::duration<double>(wall1 - wall0).count();

    cout << fixed << setprecision(3);
    cout << "Wall time : " << wallSec << "s" << endl;
    return 0;
}
