// Tournament Scheduler - Complete Progressive Knockout System
// NO STL containers - All custom data structures
// Compile: g++ -std=c++11 main.cpp -o tournament
// Run: ./tournament

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <cctype>
using namespace std;

// ==================== HELPER FUNCTIONS ====================

// Case-Insensitive String Comparison (Helper for finding names like "arsenal" vs "Arsenal")
int strCIcmp(const char* a, const char* b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return tolower((unsigned char)*a) - tolower((unsigned char)*b);
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

// ==================== TEAM ====================
struct Team {
    char id[20];
    char name[100];
    // Stats for Leaderboard
    int points;
    int goalsFor;
    int goalsAgainst;
    int matchesPlayed;
    int wins;
    int draws;
    int losses;
    Team* next; // Pointer for Linked List

    Team() {
        id[0] = '\0';
        name[0] = '\0';
        points = 0;
        goalsFor = 0;
        goalsAgainst = 0;
        matchesPlayed = 0;
        wins = 0;
        draws = 0;
        losses = 0;
        next = nullptr;
    }
};

// ==================== MATCH ====================
struct Match {
    char id[20];
    char teamA_id[20];
    char teamB_id[20];
    char stage[30]; // "Round-Robin", "Quarter-Final", "Semi-Final", "Final"
    char status[20]; // "Scheduled", "In-Progress", "Finished"
    int scoreA;
    int scoreB;

    Match() {
        id[0] = '\0';
        teamA_id[0] = '\0';
        teamB_id[0] = '\0';
        strcpy(stage, "Round-Robin");
        strcpy(status, "Scheduled");
        scoreA = -1;
        scoreB = -1;
    }
};

// ==================== MATCH NODE (Doubly Linked) ====================
struct MatchNode {
    Match data;
    MatchNode* prev; // Allows backward navigation (Previous Match)
    MatchNode* next; // Allows forward navigation (Next Match)
};

// ==================== TEAM LIST (Singly Linked) ====================
class TeamList {
public:
    Team* head;
    int count;

    TeamList() {
        head = nullptr;
        count = 0;
    }

    // Add new team to the front of the list (O(1))
    void add(const char* id, const char* name, int pts = 0, int gf = 0, int ga = 0,
             int mp = 0, int w = 0, int d = 0, int l = 0) {
        Team* t = new Team();
        strcpy(t->id, id);
        strcpy(t->name, name);
        t->points = pts;
        t->goalsFor = gf;
        t->goalsAgainst = ga;
        t->matchesPlayed = mp;
        t->wins = w;
        t->draws = d;
        t->losses = l;
        t->next = head;
        head = t;
        count++;
    }

    // Linear search for a team by ID
    Team* find(const char* id) {
        Team* curr = head;
        while (curr) {
            if (strCIcmp(curr->id, id) == 0) return curr;
            curr = curr->next;
        }
        return nullptr;
    }

    // Delete all nodes to free memory
    void clear() {
        Team* curr = head;
        while (curr) {
            Team* temp = curr;
            curr = curr->next;
            delete temp;
        }
        head = nullptr;
        count = 0;
    }

    ~TeamList() { clear(); }
};

// ==================== HASH TABLE (Separate Chaining) ====================
// Used for O(1) average time lookups of Teams by ID
struct HashNode {
    char key[20];
    Team* teamPtr; // Pointer to the actual Team object in TeamList
    HashNode* next;
};

class HashTable {
private:
    static const int SIZE = 211; // Prime number for better distribution (211, a great prime for this level of project)
    HashNode* table[SIZE];

    // hash function
    int hash(const char* str) {
        int h = 0;
        for (int i = 0; str[i]; i++) {
            h = (h * 31 + str[i]) % SIZE;
        }
        return h;
    }

public:
    HashTable() {
        for (int i = 0; i < SIZE; i++) table[i] = nullptr;
    }

    // Map a Team ID to its memory address
    void insert(const char* key, Team* t) {
        int idx = hash(key);
        HashNode* node = new HashNode();
        strcpy(node->key, key);
        node->teamPtr = t;
        node->next = table[idx]; // Handle collision by adding to front
        table[idx] = node;
    }

    // Retrieve Team pointer by ID
    Team* find(const char* key) {
        int idx = hash(key);
        HashNode* curr = table[idx];
        while (curr) {
            if (strcmp(curr->key, key) == 0) return curr->teamPtr;
            curr = curr->next;
        }
        return nullptr;
    }

    void clear() {
        for (int i = 0; i < SIZE; i++) {
            HashNode* curr = table[i];
            while (curr) {
                HashNode* temp = curr;
                curr = curr->next;
                delete temp;
            }
            table[i] = nullptr;
        }
    }

    ~HashTable() { clear(); }
};

// ==================== MATCH LIST (Doubly Linked) ====================
// Holds all matches in chronological order
class MatchList {
public:
    MatchNode* head;
    MatchNode* tail;
    int count;

    MatchList() {
        head = tail = nullptr;
        count = 0;
    }

    // Add match to the end of the list (O(1) with tail pointer)
    void add(const Match& m) {
        MatchNode* node = new MatchNode();
        node->data = m;
        node->prev = nullptr;
        node->next = nullptr;

        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        count++;
    }

    // Find match by Match ID
    MatchNode* find(const char* id) {
        MatchNode* curr = head;
        while (curr) {
            if (strCIcmp(curr->data.id, id) == 0) return curr;
            curr = curr->next;
        }
        return nullptr;
    }

    void clear() {
        MatchNode* curr = head;
        while (curr) {
            MatchNode* temp = curr;
            curr = curr->next;
            delete temp;
        }
        head = tail = nullptr;
        count = 0;
    }

    ~MatchList() { clear(); }
};

// ==================== DISPATCH QUEUE (FIFO) ====================
// Holds matches ready to be simulated
struct QueueNode {
    MatchNode* matchPtr;
    QueueNode* next;
};

class DispatchQueue {
public:
    QueueNode* front;
    QueueNode* rear;

    DispatchQueue() {
        front = rear = nullptr;
    }

    // Add match to the back of the line
    void enqueue(MatchNode* m) {
        QueueNode* node = new QueueNode();
        node->matchPtr = m;
        node->next = nullptr;

        if (!rear) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
    }

    // Remove match from the front of the line
    MatchNode* dequeue() {
        if (!front) return nullptr;

        QueueNode* temp = front;
        MatchNode* m = temp->matchPtr;
        front = front->next;
        if (!front) rear = nullptr;
        delete temp;
        return m;
    }

    bool isEmpty() { return front == nullptr; }

    void clear() {
        while (front) {
            QueueNode* temp = front;
            front = front->next;
            delete temp;
        }
        rear = nullptr;
    }

    ~DispatchQueue() { clear(); }
};

// ==================== UNDO STACK ====================
// Stores snapshots of matches and teams before a result is recorded
struct UndoNode {
    char matchID[20];
    char oldStatus[20];
    int oldScoreA, oldScoreB;
    Team* teamA;
    Team* teamB;
    // Snapshot of Team A stats
    int oldA_pts, oldA_gf, oldA_ga, oldA_mp, oldA_w, oldA_d, oldA_l;
    // Snapshot of Team B stats
    int oldB_pts, oldB_gf, oldB_ga, oldB_mp, oldB_w, oldB_d, oldB_l;
    UndoNode* next;
};

class UndoStack {
public:
    UndoNode* top;

    UndoStack() { top = nullptr; }

    // Push snapshot to stack
    void push(const char* mid, const char* status, int sa, int sb,
              Team* ta, Team* tb,
              int ap, int agf, int aga, int amp, int aw, int ad, int al,
              int bp, int bgf, int bga, int bmp, int bw, int bd, int bl) {
        UndoNode* node = new UndoNode();
        strcpy(node->matchID, mid);
        strcpy(node->oldStatus, status);
        node->oldScoreA = sa;
        node->oldScoreB = sb;
        node->teamA = ta;
        node->teamB = tb;
        node->oldA_pts = ap; node->oldA_gf = agf; node->oldA_ga = aga; node->oldA_mp = amp;
        node->oldA_w = aw; node->oldA_d = ad; node->oldA_l = al;
        node->oldB_pts = bp; node->oldB_gf = bgf; node->oldB_ga = bga; node->oldB_mp = bmp;
        node->oldB_w = bw; node->oldB_d = bd; node->oldB_l = bl;
        node->next = top;
        top = node;
    }

    // Pop snapshot to restore state
    UndoNode* pop() {
        if (!top) return nullptr;
        UndoNode* node = top;
        top = top->next;
        return node;
    }

    bool isEmpty() { return top == nullptr; }

    void clear() {
        while (top) {
            UndoNode* temp = top;
            top = top->next;
            delete temp;
        }
    }

    ~UndoStack() { clear(); }
};

// ==================== SCHEDULER (Main System) ====================
class Scheduler {
public:
    TeamList teams;
    HashTable htable;
    MatchList matches;
    DispatchQueue queue;
    UndoStack undoStack;
    MatchNode* currentMatch; // For navigation
    int matchCounter;
    bool roundRobinDone;
    char knockoutStage[30]; // "None", "Quarter-Final", "Semi-Final", "Final", "Completed"
    char winner[100];
    char finalist1[100], finalist2[100];
    int finalScore1, finalScore2;

    Scheduler() {
        currentMatch = nullptr;
        matchCounter = 1;
        roundRobinDone = false;
        strcpy(knockoutStage, "None");
        winner[0] = '\0';
        finalist1[0] = '\0';
        finalist2[0] = '\0';
        finalScore1 = finalScore2 = 0;
        currentMatch = nullptr;
        srand(time(0)); // Initialize random seed once
    }

    // Helper: Get sorted teams by points
    // Returns a dynamic array of Team pointers
    Team** getSortedTeams() {
        Team** arr = new Team*[teams.count];
        Team* curr = teams.head;
        int idx = 0;
        while (curr) {
            arr[idx++] = curr;
            curr = curr->next;
        }

        // Bubble sort by points (descending), then goal difference
        for (int i = 0; i < teams.count - 1; i++) {
            for (int j = 0; j < teams.count - i - 1; j++) {
                int gdA = arr[j]->goalsFor - arr[j]->goalsAgainst;
                int gdB = arr[j + 1]->goalsFor - arr[j + 1]->goalsAgainst;

                if (arr[j]->points < arr[j + 1]->points ||
                    (arr[j]->points == arr[j + 1]->points && gdA < gdB)) {
                    Team* temp = arr[j];
                    arr[j] = arr[j + 1];
                    arr[j + 1] = temp;
                }
            }
        }
        return arr;
    }

    // Get next available team ID (e.g., T1, T2 -> returns T3)
    int getNextTeamNumber() {
        int maxNum = 0;
        Team* curr = teams.head;
        while (curr) {
            if (curr->id[0] == 'T') {
                int num = atoi(curr->id + 1);
                if (num > maxNum) maxNum = num;
            }
            curr = curr->next;
        }
        return maxNum + 1;
    }

    // Load teams from CSV file
    bool loadTeams(const char* filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Cannot open file " << filename << endl;
            return false;
        }

        teams.clear();
        htable.clear();

        char line[500];
        int lineCount = 0;

        while (file.getline(line, 500)) {
            if (strlen(line) == 0) continue;

            char id[20], name[100];
            int pts, gf, ga;

            // Tokenize CSV line
            char* token = strtok(line, ",");
            if (!token) continue;
            strcpy(id, token);

            token = strtok(nullptr, ",");
            if (!token) continue;
            strcpy(name, token);

            token = strtok(nullptr, ",");
            if (!token) continue;
            pts = atoi(token);

            token = strtok(nullptr, ",");
            if (!token) continue;
            gf = atoi(token);

            token = strtok(nullptr, ",");
            if (!token) continue;
            ga = atoi(token);

            teams.add(id, name, pts, gf, ga);
            htable.insert(id, teams.head);
            lineCount++;
        }

        file.close();

        if (lineCount < 2) {
            cout << "Error: Need at least 2 teams!" << endl;
            teams.clear();
            htable.clear();
            return false;
        }

        cout << "Successfully loaded " << lineCount << " teams!" << endl;
        return true;
    }

    // Add team manually with auto ID
    bool addTeam(const char* name) {
        char id[20];
        sprintf(id, "T%d", getNextTeamNumber()); // Format T+Number

        teams.add(id, name);
        htable.insert(id, teams.head); // Add to hash table for lookup
        cout << "Team added successfully with ID: " << id << endl;
        return true;
    }

    // Reset tournament stats but keep teams
    void resetTournament() {
        cout << "\n*** Resetting Tournament ***\n";

        matches.clear();

        // Reset stats for every team
        Team* curr = teams.head;
        while (curr) {
            curr->points = 0;
            curr->goalsFor = 0;
            curr->goalsAgainst = 0;
            curr->matchesPlayed = 0;
            curr->wins = 0;
            curr->draws = 0;
            curr->losses = 0;
            curr = curr->next;
        }

        matchCounter = 1;
        roundRobinDone = false;
        strcpy(knockoutStage, "None");
        winner[0] = '\0';
        finalist1[0] = '\0';
        finalist2[0] = '\0';
        finalScore1 = finalScore2 = 0;
        currentMatch = nullptr;

        queue.clear();
        undoStack.clear();

        cout << "Tournament reset complete! Teams retained, all matches and stats cleared.\n";
    }

    // Generate round-robin schedule using Circle Method
    void generateRoundRobin() {
        if (teams.count < 2) {
            cout << "Error: Need at least 2 teams!" << endl;
            return;
        }

        // Clear any existing Round-Robin matches to avoid duplicates
        MatchNode* curr = matches.head;
        MatchNode* prev = nullptr;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") == 0) {
                MatchNode* toDelete = curr;

                if (prev) {
                    prev->next = curr->next;
                } else {
                    matches.head = curr->next;
                }

                if (curr->next) {
                    curr->next->prev = prev;
                } else {
                    matches.tail = prev;
                }

                curr = curr->next;
                delete toDelete;
                matches.count--;
            } else {
                prev = curr;
                curr = curr->next;
            }
        }

        matchCounter = 1;

        // Copy Linked List to Array for shuffling and Circle Method
        int n = teams.count;
        Team** arr = new Team*[n];
        Team* t = teams.head;
        for (int i = 0; i < n; i++) {
            arr[i] = t;
            t = t->next;
        }

        // Fisher-Yates Shuffle (Randomize order)
        for (int i = n - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            Team* temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }

        // If odd number of teams, add a dummy 'nullptr' team for Byes
        if (n % 2 == 1) {
            Team** newArr = new Team*[n + 1];
            for (int i = 0; i < n; i++) newArr[i] = arr[i];
            newArr[n] = nullptr;
            delete[] arr;
            arr = newArr;
            n++;
        }


        // Circle Method for Round-Robin Scheduling
        int rounds = n - 1;
        int half = n / 2;

        for (int r = 0; r < rounds; r++) { //[A,B,C,D] -> (A vs D) & (B vs C)
            for (int i = 0; i < half; i++) {
                Team* t1 = arr[i];
                Team* t2 = arr[n - 1 - i];

                if (!t1 || !t2) continue; // Skip if playing against dummy

                Match m;
                sprintf(m.id, "M%d", matchCounter++);
                strcpy(m.teamA_id, t1->id);
                strcpy(m.teamB_id, t2->id);
                strcpy(m.stage, "Round-Robin");
                matches.add(m);
            }

            // Rotate array (Circle Method logic)
            Team* last = arr[n - 1];  // [1,2,3,4] -> [1,4,2,3]
            for (int k = n - 1; k > 1; k--) {
                arr[k] = arr[k - 1];
            }
            arr[1] = last;
        }

        delete[] arr;
        roundRobinDone = false;
        strcpy(knockoutStage, "None");

        // Add all scheduled matches to the Queue
        queue.clear();
        curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.status, "Scheduled") == 0) {
                queue.enqueue(curr);
            }
            curr = curr->next;
        }

        cout << "Round-robin schedule generated! Total matches: " << matches.count << endl;
        cout << "All matches enqueued for simulation!" << endl;
    }

    // Check if all Round-Robin matches are finished
    bool checkRoundRobinComplete() {
        MatchNode* curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") == 0 &&
                strcmp(curr->data.status, "Finished") != 0) {
                return false;
            }
            curr = curr->next;
        }
        roundRobinDone = true;
        return true;
    }

    // Validation: Can we start Knockouts?
    bool canGenerateKnockouts() {
        bool hasRoundRobin = false;
        MatchNode* curr = matches.head;
        while (curr) { // Check if a tournament even exists
            if (strcmp(curr->data.stage, "Round-Robin") == 0) {
                hasRoundRobin = true;
                break;
            }
            curr = curr->next;
        }

        if (!hasRoundRobin) {
            return false;
        }

        return checkRoundRobinComplete();
    }

    // Generate knockout stage
    void generateKnockouts() {
        if (!canGenerateKnockouts()) {
            cout << "Error: Complete Round-Robin stage first!" << endl;
            return;
        }

        // Determine entry point based on team count
        const char* startStage = (teams.count >= 8) ? "Quarter-Final" : (teams.count >= 4 ? "Semi-Final" : "Final");

        // 1. Regeneration Logic (Level Up: e.g., QF -> SF)
        if (strcmp(knockoutStage, "None") != 0 &&
            strcmp(knockoutStage, startStage) != 0 &&
            strcmp(knockoutStage, "Completed") != 0) {

            cout << "Regenerating current stage: " << knockoutStage << "...\n";

            // Determine Previous Stage to find winners
            char prevStage[30];
            if (strcmp(knockoutStage, "Semi-Final") == 0) strcpy(prevStage, "Quarter-Final");
            else if (strcmp(knockoutStage, "Final") == 0) strcpy(prevStage, "Semi-Final");
            else return;

            // Collect winners from previous stage
            char winners[10][20];
            int winnerCount = 0;
            MatchNode* curr = matches.head;
            while (curr) {
                if (strcmp(curr->data.stage, prevStage) == 0 &&
                    strcmp(curr->data.status, "Finished") == 0) {

                    Team* tA = htable.find(curr->data.teamA_id);
                    Team* tB = htable.find(curr->data.teamB_id);
                    int gdA = tA ? (tA->goalsFor - tA->goalsAgainst) : 0;
                    int gdB = tB ? (tB->goalsFor - tB->goalsAgainst) : 0;

                    if (curr->data.scoreA > curr->data.scoreB) {
                        strcpy(winners[winnerCount++], curr->data.teamA_id);
                    } else if (curr->data.scoreB > curr->data.scoreA) {
                        strcpy(winners[winnerCount++], curr->data.teamB_id);
                    } else {
                        // Tie breaker for draws during regeneration (GD)
                        if (gdA > gdB) strcpy(winners[winnerCount++], curr->data.teamA_id);
                        else strcpy(winners[winnerCount++], curr->data.teamB_id);
                    }
                }
                curr = curr->next;
            }

            if (winnerCount < 2) {
                cout << "Error: Not enough winners from previous stage to regenerate!" << endl;
                return;
            }

            // Delete existing matches for current stage (Cleanup)
            curr = matches.head;
            MatchNode* prev = nullptr;
            while (curr) {
                if (strcmp(curr->data.stage, knockoutStage) == 0) {
                    MatchNode* toDelete = curr;
                    if (prev) prev->next = curr->next;
                    else matches.head = curr->next;

                    if (curr->next) curr->next->prev = prev;
                    else matches.tail = prev;

                    curr = curr->next;
                    delete toDelete;
                    matches.count--;
                } else {
                    prev = curr;
                    curr = curr->next;
                }
            }
            queue.clear();

            // Shuffle winners for random matchups
            for (int i = winnerCount - 1; i > 0; i--) {
                int j = rand() % (i + 1);
                char temp[20];
                strcpy(temp, winners[i]);
                strcpy(winners[i], winners[j]);
                strcpy(winners[j], temp);
            }

            // Create matches from shuffled winners
            const char* matchPrefix = (strcmp(knockoutStage, "Semi-Final") == 0) ? "SF" : "F";
            for (int i = 0; i < winnerCount / 2; i++) {
                Match m;
                sprintf(m.id, "%s%d", matchPrefix, i + 1);
                strcpy(m.teamA_id, winners[i * 2]);
                strcpy(m.teamB_id, winners[i * 2 + 1]);
                strcpy(m.stage, knockoutStage);
                matches.add(m);
                MatchNode* newNode = matches.tail;
                queue.enqueue(newNode);
            }

            cout << knockoutStage << " stage regenerated with new random matchups!" << endl;
            return;
        }

        // 2. Fresh Start (From Round Robin to Knockouts)

        // Check if there is already some Knockout Data and clean it up
        bool hasKnockouts = false;
        MatchNode* curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") != 0) {
                hasKnockouts = true;
                break;
            }
            curr = curr->next;
        }

        if (hasKnockouts) {
            cout << "Regenerating knockout bracket...\n";
            MatchNode* temp = matches.head;
            MatchNode* prev = nullptr;
            while (temp) {
                if (strcmp(temp->data.stage, "Round-Robin") != 0) {
                    MatchNode* toDelete = temp;
                    if (prev) prev->next = temp->next;
                    else matches.head = temp->next;
                    if (temp->next) temp->next->prev = prev;
                    else matches.tail = prev;
                    temp = temp->next;
                    delete toDelete;
                    matches.count--;
                } else {
                    prev = temp;
                    temp = temp->next;
                }
            }
            strcpy(knockoutStage, "None");
            winner[0] = '\0';
            queue.clear();
        }

        // Get Leaderboard (Sorted by Points)
        Team** ranked = getSortedTeams();
        int n = teams.count;

        int topN = 0;
        const char* stageName = "";

        // Determine Bracket Size (Top 8, Top 4, or Top 2)
        if (n >= 8) {
            topN = 8;
            stageName = "Quarter-Final";
            strcpy(knockoutStage, "Quarter-Final");
        } else if (n >= 4) {
            topN = 4;
            stageName = "Semi-Final";
            strcpy(knockoutStage, "Semi-Final");
        } else if (n >= 2) {
            topN = 2;
            stageName = "Final";
            strcpy(knockoutStage, "Final");
        } else {
            cout << "Error: Need at least 2 teams for knockouts!" << endl;
            delete[] ranked;
            return;
        }

        // Shuffle teams (Fisher-Yates) to randomize seeding
        for (int i = topN - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            Team* temp = ranked[i];
            ranked[i] = ranked[j];
            ranked[j] = temp;
        }

        // Create matches (Pair Top of Array vs Bottom of Array logic)
        for (int i = 0; i < topN / 2; i++) {
            Match m;
            if (strcmp(stageName, "Quarter-Final") == 0) sprintf(m.id, "QF%d", i + 1); // setting prefixes
            else if (strcmp(stageName, "Semi-Final") == 0) sprintf(m.id, "SF%d", i + 1);
            else sprintf(m.id, "F1");

            strcpy(m.teamA_id, ranked[i]->id); // add match (1st vs last)
            strcpy(m.teamB_id, ranked[topN - 1 - i]->id);
            strcpy(m.stage, stageName);
            matches.add(m);
        }

        delete[] ranked;

        // Add to Queue
        curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, stageName) == 0 &&
                strcmp(curr->data.status, "Scheduled") == 0) {
                queue.enqueue(curr);
            }
            curr = curr->next;
        }

        cout << stageName << " stage generated with " << (topN / 2) << " match(es)!" << endl;
    }

    // Progress knockout to next level (The "Next Level" Button)
    void progressKnockout() {
        MatchNode* curr = matches.head;
        bool allDone = true;

        // Check if everyone is actually done playing current stage
        while (curr) {
            if (strcmp(curr->data.stage, knockoutStage) == 0 &&
                strcmp(curr->data.status, "Finished") != 0) {
                allDone = false;
                break;
            }
            curr = curr->next;
        }

        if (!allDone) {
            cout << "Error: Complete all " << knockoutStage << " matches first!" << endl;
            return;
        }

        // Collect winners of the finished stage
        char winners[10][20]; // array of size 20 of Strings of size 10
        int winnerCount = 0;

        curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, knockoutStage) == 0 &&
                strcmp(curr->data.status, "Finished") == 0) {

                // GD Tie-Breaker for Manual Draws
                Team* tA = htable.find(curr->data.teamA_id);
                Team* tB = htable.find(curr->data.teamB_id);
                int gdA = tA ? (tA->goalsFor - tA->goalsAgainst) : 0;
                int gdB = tB ? (tB->goalsFor - tB->goalsAgainst) : 0;

                if (curr->data.scoreA > curr->data.scoreB) {
                    strcpy(winners[winnerCount++], curr->data.teamA_id);
                } else if (curr->data.scoreB > curr->data.scoreA) {
                    strcpy(winners[winnerCount++], curr->data.teamB_id);
                } else {
                    // Tie encountered. Use GD from Round-Robin
                    if (gdA > gdB) {
                        strcpy(winners[winnerCount++], curr->data.teamA_id);
                    } else {
                        // If GD is also tied, default to Team B
                        strcpy(winners[winnerCount++], curr->data.teamB_id);
                    }
                }
            }
            curr = curr->next;
        }

        if (winnerCount < 2) {
             // If we are already at the Final, the tournament is just OVER.
             if (strcmp(knockoutStage, "Final") == 0 || strcmp(knockoutStage, "Completed") == 0) {
                 cout << "Tournament is already finished! Check the winner." << endl;
             } else {
                 cout << "Error: Not enough winners to progress!" << endl;
             }
            return;
        }

        // Determine next stage
        const char* nextStage = "";
        const char* matchPrefix = "";

        if (strcmp(knockoutStage, "Quarter-Final") == 0) {
            nextStage = "Semi-Final";
            matchPrefix = "SF";
        } else if (strcmp(knockoutStage, "Semi-Final") == 0) {
            nextStage = "Final";
            matchPrefix = "F";
        } else if (strcmp(knockoutStage, "Final") == 0) {
            strcpy(knockoutStage, "Completed");
            cout << "\n*** TOURNAMENT COMPLETED! ***\n";
            cout << "Champion: " << winner << endl;
            return;
        }

        strcpy(knockoutStage, nextStage);

        // Create matches (Winner 1 vs Winner 2)
        for (int i = 0; i < winnerCount / 2; i++) {
            Match m;
            sprintf(m.id, "%s%d", matchPrefix, i + 1);
            strcpy(m.teamA_id, winners[i * 2]);
            strcpy(m.teamB_id, winners[i * 2 + 1]); // W1 vs W2, W3 vs W4
            strcpy(m.stage, nextStage);
            matches.add(m);
        }

        // Add to Queue
        curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, nextStage) == 0 &&
                strcmp(curr->data.status, "Scheduled") == 0) {
                queue.enqueue(curr);
            }
            curr = curr->next;
        }

        cout << nextStage << " stage generated with " << (winnerCount / 2) << " match(es)!" << endl;
        cout << "New stage matches enqueued for simulation!" << endl;
    }

    // Remove team from list
    bool removeTeam(const char* name) {
        Team* curr = teams.head;
        Team* prev = nullptr;

        while (curr) {
            if (strCIcmp(curr->name, name) == 0) {
                if (prev) {
                    prev->next = curr->next;
                } else {
                    teams.head = curr->next;
                }
                char id[20];
                strcpy(id, curr->id);
                cout << "Team '" << curr->name << "' (ID: " << curr->id << ") removed successfully!" << endl;
                delete curr;
                teams.count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }

        cout << "Error: Team '" << name << "' not found!" << endl;
        return false;
    }

    // Record result (The Official Scorer)
    void recordResult(const char* matchID, int scoreA, int scoreB, bool silent = false) {
        MatchNode* m = matches.find(matchID);
        if (!m) {
            if (!silent) cout << "Error: Match not found!" << endl;
            return;
        }

        Team* tA = htable.find(m->data.teamA_id);
        Team* tB = htable.find(m->data.teamB_id);

        if (!tA || !tB) {
            if (!silent) cout << "Error: Teams not found!" << endl;
            return;
        }


        // Before changing, put the match and teams stats into the UndoStack
        undoStack.push(m->data.id, m->data.status, m->data.scoreA, m->data.scoreB,
                       tA, tB,
                       tA->points, tA->goalsFor, tA->goalsAgainst, tA->matchesPlayed,
                       tA->wins, tA->draws, tA->losses,
                       tB->points, tB->goalsFor, tB->goalsAgainst, tB->matchesPlayed,
                       tB->wins, tB->draws, tB->losses);


        // Now, put the new scores into the Match node
        m->data.scoreA = scoreA;
        m->data.scoreB = scoreB;
        strcpy(m->data.status, "Finished");


        // Update League Table (Points, Wins, etc.)
        if (strcmp(m->data.stage, "Round-Robin") == 0) {
            tA->goalsFor += scoreA;
            tA->goalsAgainst += scoreB;
            tA->matchesPlayed++;

            tB->goalsFor += scoreB;
            tB->goalsAgainst += scoreA;
            tB->matchesPlayed++;

            if (scoreA > scoreB) {
                tA->points += 3;
                tA->wins++;
                tB->losses++;
            } else if (scoreB > scoreA) {
                tB->points += 3;
                tB->wins++;
                tA->losses++;
            } else {
                tA->points += 1;
                tB->points += 1;
                tA->draws++;
                tB->draws++;
            }
        }

        if (!silent) {
            cout << "Result recorded: " << tA->name << " " << scoreA << "-" << scoreB << " " << tB->name << endl;
        }

        // Final Match Championship Logic
        if (strcmp(m->data.stage, "Final") == 0) {
            Team* champion;
            // FIX #1: Tie Breaker in Final match manual result
            if (scoreA > scoreB) {
                champion = tA;
            } else if (scoreB > scoreA) {
                champion = tB;
            } else {
                // Check GD
                int gdA = tA->goalsFor - tA->goalsAgainst;
                int gdB = tB->goalsFor - tB->goalsAgainst;
                champion = (gdA > gdB) ? tA : tB;
            }

            strcpy(winner, champion->name);
            strcpy(finalist1, tA->name);
            strcpy(finalist2, tB->name);
            finalScore1 = scoreA;
            finalScore2 = scoreB;
            strcpy(knockoutStage, "Completed");

            cout << "\n\n";
            cout << "************************************************\n";
            cout << "* *\n";
            cout << "* CHAMPIONS: " << left << setw(20) << champion->name << "    *\n";
            cout << "* *\n";
            cout << "************************************************\n\n";
        }
    }

    // Undo last recorded result
    void undo() {
        UndoNode* u = undoStack.pop();
        if (!u) {
            cout << "Nothing to undo!" << endl;
            return;
        }

        MatchNode* m = matches.find(u->matchID);
        if (m) {
            strcpy(m->data.status, u->oldStatus); // Revert status (Finished -> Scheduled)
            m->data.scoreA = u->oldScoreA;
            m->data.scoreB = u->oldScoreB; // Revert score (2-1 -> -1 -1)

            // If match becomes scheduled again, re-add to Queue
            if (strcmp(m->data.status, "Scheduled") == 0) {
                queue.clear();
                MatchNode* curr = matches.head;
                while (curr) {
                    if (strcmp(curr->data.status, "Scheduled") == 0) { // re-add every match that is scheduled into the Queue to maintain the same order
                        queue.enqueue(curr);
                    }
                    curr = curr->next;
                }
            }
        }

        // Restore Team A Stats
        if (u->teamA) {
            u->teamA->points = u->oldA_pts;
            u->teamA->goalsFor = u->oldA_gf;
            u->teamA->goalsAgainst = u->oldA_ga;
            u->teamA->matchesPlayed = u->oldA_mp;
            u->teamA->wins = u->oldA_w;
            u->teamA->draws = u->oldA_d;
            u->teamA->losses = u->oldA_l;
        }

        // Restore Team B Stats
        if (u->teamB) {
            u->teamB->points = u->oldB_pts;
            u->teamB->goalsFor = u->oldB_gf;
            u->teamB->goalsAgainst = u->oldB_ga;
            u->teamB->matchesPlayed = u->oldB_mp;
            u->teamB->wins = u->oldB_w;
            u->teamB->draws = u->oldB_d;
            u->teamB->losses = u->oldB_l;
        }

        delete u;
        cout << "Undo successful!" << endl;
    }

    // Show leaderboard (Sorted by Points)
    void showLeaderboard() {
        if (teams.count == 0) {
            cout << "No teams!" << endl;
            return;
        }

        Team** arr = getSortedTeams();

        cout << "\n+=====================================================================================+\n";
        cout << "|                             LEADERBOARD                                             |\n";
        cout << "+====+==========================+=====+===+===+===+======+=====+=====+===========+\n";
        cout << "| #  | Team                     | MP  | W | D | L | Pts  | GF  | GA  |    GD     |\n";
        cout << "+====+==========================+=====+===+===+===+======+=====+=====+===========+\n";

        for (int i = 0; i < teams.count; i++) {
            int gd = arr[i]->goalsFor - arr[i]->goalsAgainst;
            cout << "| " << setw(2) << (i + 1) << " | ";
            cout << left << setw(24) << arr[i]->name << " | ";
            cout << right << setw(3) << arr[i]->matchesPlayed << " | ";
            cout << setw(1) << arr[i]->wins << " | ";
            cout << setw(1) << arr[i]->draws << " | ";
            cout << setw(1) << arr[i]->losses << " | ";
            cout << setw(4) << arr[i]->points << " | ";
            cout << setw(3) << arr[i]->goalsFor << " | ";
            cout << setw(3) << arr[i]->goalsAgainst << " | ";

            if (gd >= 0) {
                cout << right << setw(9) << ("+" + to_string(gd)) << " |\n";
            } else {
                cout << right << setw(9) << to_string(gd) << " |\n";
            }
        }

        cout << "+====+==========================+=====+===+===+===+======+=====+=====+===========+\n";
        delete[] arr;
    }

    // Show Top K Teams using Sorted Array
    void showTopK(int k) {
        // Safety check: If K is invalid or no teams exist, stop.
        if (k <= 0 || teams.count == 0) return;

        // 1. REUSE YOUR EXISTING LOGIC
        // This generates the full leaderboard, sorted correctly by Points & GD.
        Team** ranked = getSortedTeams();

        cout << "\n+==============================================+\n";
        cout << "|             TOP " << left << setw(3) << k << " TEAMS                 |\n";
        cout << "+====+==========================+======+=======+\n";
        cout << "| #  | Team                     | Pts  | GD    |\n";
        cout << "+====+==========================+======+=======+\n";

        // 2. DETERMINE LIMIT
        // If you ask for Top 5 but only have 3 teams, stop at 3.
        int limit = (k < teams.count) ? k : teams.count;

        // 3. PRINT LOOP
        for (int i = 0; i < limit; i++) {
            int gd = ranked[i]->goalsFor - ranked[i]->goalsAgainst;

            cout << "| " << setw(2) << (i + 1) << " | ";
            cout << left << setw(24) << ranked[i]->name << " | ";
            cout << right << setw(4) << ranked[i]->points << " | ";

            // Format GD to show "+5" instead of just "5"
            if (gd >= 0) cout << setw(5) << ("+" + to_string(gd)) << " |\n";
            else         cout << setw(5) << gd << " |\n";
        }
        cout << "+====+==========================+======+=======+\n";

        // 4. CLEAN UP MEMORY
        // Crucial: getSortedTeams used 'new', so we must use 'delete[]'
        delete[] ranked;
    }

    // Interactive Match Browser (Next/Prev)
    void navigateMatches() {
        if (!matches.head) {
            cout << "No matches available!" << endl;
            return;
        }

        // Find the Target stage to display
        char targetStage[30];
        if (strcmp(knockoutStage, "None") == 0) {
            strcpy(targetStage, "Round-Robin");
        } else if (strcmp(knockoutStage, "Completed") == 0) {
             strcpy(targetStage, "Final");
        } else {
            strcpy(targetStage, knockoutStage);
        }

        // Scan the list until we find the first match of 'targetStage'
        if (!currentMatch || strcmp(currentMatch->data.stage, targetStage) != 0) {
            MatchNode* search = matches.head;
            while (search) {
                if (strcmp(search->data.stage, targetStage) == 0) {
                    currentMatch = search;
                    break;
                }
                search = search->next;
            }
        }

        if (!currentMatch) {
            cout << "No matches found for current stage: " << targetStage << endl;
            return;
        }

        // Display current match info
        char choice;
        while (true) {
            Team* tA = htable.find(currentMatch->data.teamA_id);
            Team* tB = htable.find(currentMatch->data.teamB_id);

            cout << "\n----------------------------------\n";
            cout << "Match: " << currentMatch->data.id << " (" << currentMatch->data.stage << ")\n";

            if (tA && tB) {
                cout << tA->name << " (" << currentMatch->data.teamA_id << ")";
                cout << " vs ";
                cout << tB->name << " (" << currentMatch->data.teamB_id << ")\n";
            } else {
                cout << currentMatch->data.teamA_id << " vs " << currentMatch->data.teamB_id << "\n";
            }

            cout << "Status: " << currentMatch->data.status << endl;

            if (currentMatch->data.scoreA >= 0) {
                cout << "Score: " << currentMatch->data.scoreA << "-" << currentMatch->data.scoreB << endl;
            }
            cout << "----------------------------------\n";


            cout << "Commands: (n)ext, (p)rev, (r)ecord result, (q)uit\n> ";
            cin >> choice;

            if (choice == 'n') {
                MatchNode* nextCandidate = currentMatch->next;
                // Keep moving forward until we find a match of the SAME stage
                while (nextCandidate && strcmp(nextCandidate->data.stage, targetStage) != 0) {
                    nextCandidate = nextCandidate->next;
                }
                if (nextCandidate) currentMatch = nextCandidate;
                else cout << "End of " << targetStage << " matches.\n";

            } else if (choice == 'p') {
                MatchNode* prevCandidate = currentMatch->prev;
                // Keep moving backward until we find a match of the SAME stage
                while (prevCandidate && strcmp(prevCandidate->data.stage, targetStage) != 0) {
                    prevCandidate = prevCandidate->prev;
                }
                if (prevCandidate) currentMatch = prevCandidate;
                else cout << "Start of " << targetStage << " matches.\n";

            } else if (choice == 'r') {
                int a, b;
                cout << "Enter score (A B): ";
                cin >> a >> b;
                recordResult(currentMatch->data.id, a, b);
            } else if (choice == 'q') {
                break;
            }
        }
    }

    // Simulate One Match from Queue
    void simulateOne() {
        MatchNode* m = queue.dequeue();

        // Skip matches already manually finished
        while (m && strcmp(m->data.status, "Finished") == 0) {
            m = queue.dequeue();
        }

        if (!m) {
            cout << "No scheduled matches remaining in queue!" << endl;
            return;
        }

        int a = rand() % 5;
        int b = rand() % 5;

        // Ensure no draws for Knockout stages
        if (strcmp(m->data.stage, "Round-Robin") != 0) {
            while (a == b) {
                b = rand() % 5;
            }
        }

        Team* tA = htable.find(m->data.teamA_id);
        Team* tB = htable.find(m->data.teamB_id);

        if (tA && tB) {
            const char* winnerName = "";
            if (a > b) {
                winnerName = tA->name;
            } else if (b > a) {
                winnerName = tB->name;
            } else {
                winnerName = "Draw";
            }

            cout << "\n+========== SIMULATING MATCH ==========+\n";
            cout << left << setw(8) << m->data.id << " [" << setw(15) << m->data.stage << "]  ";
            cout << setw(25) << tA->name << " " << a << " - " << b << " ";
            cout << left << setw(25) << tB->name;
            cout << "  =>  Winner: " << winnerName << endl;
            cout << "+======================================+\n";
        }

        recordResult(m->data.id, a, b, true);
    }

    // Simulate All Matches in Queue
    void simulateAll() {
        int simulated = 0;

        cout << "\n+========================================== SIMULATING MATCHES ==========================================+\n";

        while (!queue.isEmpty()) {
            MatchNode* m = queue.dequeue();

            if (strcmp(m->data.status, "Finished") == 0) {
                continue;
            }

            int a = rand() % 5;
            int b = rand() % 5;

            // No Draws in Knockouts
            if (strcmp(m->data.stage, "Round-Robin") != 0) {
                while (a == b) {
                    b = rand() % 5;
                }
            }

            Team* tA = htable.find(m->data.teamA_id);
            Team* tB = htable.find(m->data.teamB_id);

            if (tA && tB) {
                const char* winnerName = "";
                if (a > b) {
                    winnerName = tA->name;
                } else if (b > a) {
                    winnerName = tB->name;
                } else {
                    winnerName = "Draw";
                }

                cout << left << setw(8) << m->data.id << " [" << setw(15) << m->data.stage << "]  ";
                cout << setw(25) << tA->name << " " << a << " - " << b << " ";
                cout << left << setw(25) << tB->name;
                cout << "  =>  Winner: " << winnerName << endl;
            }

            recordResult(m->data.id, a, b, true);
            simulated++;
        }

        cout << "+========================================================================================================+\n";
        cout << "\nSimulated " << simulated << " match(es)!" << endl;
    }

    // Save tournament state to file
    bool saveTournament(const char* filename) {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Cannot save file!" << endl;
            return false;
        }

        // Save Teams
        file << "TEAMS " << teams.count << endl;
        Team* t = teams.head;
        while (t) {
            file << t->id << "," << t->name << "," << t->points << ","
                 << t->goalsFor << "," << t->goalsAgainst << ","
                 << t->matchesPlayed << "," << t->wins << ","
                 << t->draws << "," << t->losses << endl;
            t = t->next;
        }

        // Save Matches
        file << "MATCHES " << matches.count << endl;
        MatchNode* m = matches.head;
        while (m) {
            file << m->data.id << "," << m->data.teamA_id << ","
                 << m->data.teamB_id << "," << m->data.stage << ","
                 << m->data.status << "," << m->data.scoreA << ","
                 << m->data.scoreB << endl;
            m = m->next;
        }

        // Save Stage Info
        file << "KNOCKOUT_STAGE " << knockoutStage << endl;
        file << "WINNER " << winner << endl;
        file << "FINALISTS " << finalist1 << "," << finalist2 << ","
             << finalScore1 << "," << finalScore2 << endl;

        file.close();
        cout << "Tournament saved to " << filename << endl;
        return true;
    }

    // Load tournament state from file
    bool loadTournament(const char* filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "Error: Cannot open file!" << endl;
            return false;
        }

        teams.clear();
        htable.clear();
        matches.clear();

        char line[500];
        file.getline(line, 500);

        // Load Teams
        int teamCount;
        sscanf(line, "TEAMS %d", &teamCount);

        for (int i = 0; i < teamCount; i++) {
            file.getline(line, 500);
            char id[20], name[100];
            int pts, gf, ga, mp, w, d, l;

            char* token = strtok(line, ",");
            strcpy(id, token);
            token = strtok(nullptr, ",");
            strcpy(name, token);
            token = strtok(nullptr, ",");
            pts = atoi(token);
            token = strtok(nullptr, ",");
            gf = atoi(token);
            token = strtok(nullptr, ",");
            ga = atoi(token);
            token = strtok(nullptr, ",");
            mp = atoi(token);
            token = strtok(nullptr, ",");
            w = atoi(token);
            token = strtok(nullptr, ",");
            d = atoi(token);
            token = strtok(nullptr, ",");
            l = atoi(token);

            teams.add(id, name, pts, gf, ga, mp, w, d, l);
            htable.insert(id, teams.head);
        }

        // Load Matches
        file.getline(line, 500);
        int matchCount;
        sscanf(line, "MATCHES %d", &matchCount);

        for (int i = 0; i < matchCount; i++) {
            file.getline(line, 500);
            Match m;

            char* token = strtok(line, ",");
            strcpy(m.id, token);
            token = strtok(nullptr, ",");
            strcpy(m.teamA_id, token);
            token = strtok(nullptr, ",");
            strcpy(m.teamB_id, token);
            token = strtok(nullptr, ",");
            strcpy(m.stage, token);
            token = strtok(nullptr, ",");
            strcpy(m.status, token);
            token = strtok(nullptr, ",");
            m.scoreA = atoi(token);
            token = strtok(nullptr, ",");
            m.scoreB = atoi(token);

            matches.add(m);
        }

        // Load Stage Info
        file.getline(line, 500);
        char stage[30];
        sscanf(line, "KNOCKOUT_STAGE %s", stage);
        strcpy(knockoutStage, stage);

        file.getline(line, 500);
        sscanf(line, "WINNER %[^\n]", winner);

        file.getline(line, 500);
        char* token = strtok(line + 10, ",");
        if (token) strcpy(finalist1, token);
        token = strtok(nullptr, ",");
        if (token) strcpy(finalist2, token);
        token = strtok(nullptr, ",");
        if (token) finalScore1 = atoi(token);
        token = strtok(nullptr, ",");
        if (token) finalScore2 = atoi(token);

        file.close();

        cout << "\n+===========================================================+\n";
        cout << "|           TOURNAMENT LOADED SUCCESSFULLY!                 |\n";
        cout << "+===========================================================+\n";

        showLeaderboard();

        if (strcmp(knockoutStage, "Completed") == 0 && strlen(winner) > 0) {
       cout << "\n+===========================================================+\n";
            cout << "|                       KNOCKOUT RESULTS                    |\n";
            cout << "+===========================================================+\n";
            cout << "|  FINAL:                                                   |\n";
            cout << "|    " << left << setw(23) << finalist1
                 << finalScore1 << " - " << finalScore2
                 << right << setw(23) << finalist2 << "    |\n";
            cout << "|                                                           |\n";
            cout << "|  ** CHAMPION: " << left << setw(43) << winner << " |\n";
            cout << "+===========================================================+\n";
        }

        return true;
    }

    // Display all Round-Robin Matches
    void showRoundRobinMatches() {
        if (matches.count == 0) {
            cout << "No matches!" << endl;
            return;
        }

        bool hasRoundRobin = false;
        MatchNode* curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") == 0) {
                hasRoundRobin = true; // if atleast 1 RR game is found, we are good to go
                break;
            }
            curr = curr->next;
        }

        if (!hasRoundRobin) {
            cout << "No Round-Robin matches! Generate Round-Robin schedule first." << endl;
            return;
        }

        cout << "\n+====================================== ROUND-ROBIN MATCHES ======================================+\n";
        curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") == 0) {
                Team* tA = htable.find(curr->data.teamA_id);
                Team* tB = htable.find(curr->data.teamB_id);

                cout << left << setw(8) << curr->data.id; // Match ID [M1]
                cout << "[" << setw(15) << curr->data.stage << "]  "; // Stage [Round Robin]

                if (tA && tB) {
                    cout << setw(25) << tA->name;
                    cout << " vs  ";
                    cout << setw(25) << tB->name;
                } else {
                    cout << setw(25) << curr->data.teamA_id;
                    cout << " vs  ";
                    cout << setw(25) << curr->data.teamB_id;
                }

                cout << "  -  " << setw(12) << curr->data.status; // - Finished
// IF Status = Finished, print the score and the Winner
                if (curr->data.scoreA >= 0 && strcmp(curr->data.status, "Finished") == 0) {
                    cout << "  [" << curr->data.scoreA << "-" << curr->data.scoreB << "]";

                    if (tA && tB) {
                        cout << "  Winner: ";
                        if (curr->data.scoreA > curr->data.scoreB) {
                            cout << tA->name;
                        } else if (curr->data.scoreB > curr->data.scoreA) {
                            cout << tB->name;
                        } else {
                            cout << "Draw";
                        }
                    }
                }
                cout << endl;
            }
            curr = curr->next;
        }
        cout << "+=================================================================================================+\n";
    }

    // Display all Knockout Matches
    void showKnockoutMatches() {
        if (strcmp(knockoutStage, "Completed") == 0) {
             cout << "\n************************************************\n";
             cout << "* CHAMPIONS: " << left << setw(20) << winner << "    *\n";
             cout << "************************************************\n";
        }

        if (!canGenerateKnockouts()) {
            cout << "Error: Complete Round-Robin stage first!" << endl;
            return;
        }

        // Checks if Knockout matches actually exist (If there are no RR matches, hence we are in the Knockouts)
        bool hasKnockout = false;
        MatchNode* curr = matches.head;
        while (curr) {
            if (strcmp(curr->data.stage, "Round-Robin") != 0) {
                hasKnockout = true;
                break;
            }
            curr = curr->next;
        }

        if (!hasKnockout) {
            cout << "No knockout matches yet! Generate knockouts first." << endl;
            return;
        }

        cout << "\n+====================================== KNOCKOUT MATCHES ======================================+\n";

        const char* stages[] = {"Quarter-Final", "Semi-Final", "Final"};
        int stageCount = 3;

// Go through each stage, 1 by 1
        for (int s = 0; s < stageCount; s++) {
            bool stageFound = false;
            curr = matches.head;

// Scan the entire MATCH list for this specific stage [Example: All matches of QF ]
            while (curr) {
                if (strcmp(curr->data.stage, stages[s]) == 0) {

                    if (!stageFound) { // Header - [ ------ Quarter-Final ------]
                        cout << "\n--- " << stages[s] << " ---\n";
                        stageFound = true;
                    }

                    Team* tA = htable.find(curr->data.teamA_id);
                    Team* tB = htable.find(curr->data.teamB_id);

                    cout << left << setw(8) << curr->data.id;
                    cout << "[" << setw(15) << curr->data.stage << "]  "; // [QF1]

                    if (tA && tB) {
                        cout << setw(25) << tA->name;
                        cout << " vs  ";
                        cout << setw(25) << tB->name;
                    } else {
                        cout << setw(25) << curr->data.teamA_id;
                        cout << " vs  ";
                        cout << setw(25) << curr->data.teamB_id;
                    }

                    cout << "  -  " << setw(12) << curr->data.status; // Finished or Scheduled

// If status = Finished, print Score & Winner
                    if (curr->data.scoreA >= 0 && strcmp(curr->data.status, "Finished") == 0) {
                        cout << "  [" << curr->data.scoreA << "-" << curr->data.scoreB << "]";

                        if (tA && tB) {
                            cout << "  Winner: ";
                            if (curr->data.scoreA > curr->data.scoreB) {
                                cout << tA->name;
                            } else {
                                cout << tB->name;
                            }
                        }
                    }
                    cout << endl;
                }
                curr = curr->next;
            }
        }

        cout << "+=================================================================================================+\n";
    }

    void explainDataStructures() {
        cout << "\n+==================================================================+\n";
        cout << "|          DATA STRUCTURES & TIME COMPLEXITIES                      |\n";
        cout << "+==================================================================+\n";
        cout << "| 1. Team List (Singly Linked List)                                |\n";
        cout << "|    * Insert: O(1) at head                                        |\n";
        cout << "|    * Search: O(n) linear scan                                    |\n";
        cout << "|    * Storage: Dynamic, no fixed size                             |\n";
        cout << "|                                                                  |\n";
        cout << "| 2. Hash Table (Separate Chaining)                                |\n";
        cout << "|    * Insert: O(1) average case                                   |\n";
        cout << "|    * Search: O(1) average case                                   |\n";
        cout << "|    * Maps team ID -> Team pointer for fast lookup                |\n";
        cout << "|                                                                  |\n";
        cout << "| 3. Match List (Doubly Linked List)                               |\n";
        cout << "|    * Insert: O(1) at tail                                        |\n";
        cout << "|    * Navigate: O(1) forward/backward via prev/next pointers      |\n";
        cout << "|    * Used for match navigation feature                           |\n";
        cout << "|                                                                  |\n";
        cout << "| 4. Dispatch Queue (FIFO - Linked List)                           |\n";
        cout << "|    * Enqueue: O(1)                                               |\n";
        cout << "|    * Dequeue: O(1)                                               |\n";
        cout << "|    * First-In-First-Out match dispatching                        |\n";
        cout << "|                                                                  |\n";
        cout << "| 5. Undo Stack (Linked List Stack)                                |\n";
        cout << "|    * Push: O(1)                                                  |\n";
        cout << "|    * Pop: O(1)                                                   |\n";
        cout << "|    * Stores previous state snapshots for undo                    |\n";
        cout << "|                                                                  |\n";
        cout << "| 6. Algorithms:                                                   |\n";
        cout << "|    * Round-Robin: Circular rotation - O(n^2) matches             |\n";
        cout << "|    * Leaderboard: Bubble Sort - O(n^2)                           |\n";
        cout << "|    * Top-K: Sort-based (Reuses Leaderboard) - O(n^2)             |\n";
        cout << "|    * Knockout Logic: Iterative Single Elimination  - O(n^2)      |\n";
        cout << "+==================================================================+\n";
    }
};

// ==================== MAIN PROGRAM ====================
int main() {
    Scheduler scheduler;

    cout << "+============================================+\n";
    cout << "|      TOURNAMENT SCHEDULER SYSTEM           |\n";
    cout << "|      Advanced Data Structures Project      |\n";
    cout << "+============================================+\n";

    while (true) {
        cout << "\n+========================================+\n";
        cout << "|             MAIN MENU                  |\n";
        cout << "+========================================+\n";
        cout << "|  1.  Load Teams from File              |\n";
        cout << "|  2.  Add Team Manually                 |\n";
        cout << "|  3.  Remove Team                       |\n";
        cout << "|  4.  Generate Round-Robin Schedule     |\n";
        cout << "|  5.  Generate Knockout Stage           |\n";
        cout << "|  6.  Progress to Next Knockout Round   |\n";
        cout << "|  7.  Show Matches (Round-Robin)        |\n";
        cout << "|  8.  Show Matches (Knockouts)          |\n";
        cout << "|  9.  Navigate Matches                  |\n";
        cout << "|  10. Record Match Result               |\n";
        cout << "|  11. Simulate One Match                |\n";
        cout << "|  12. Simulate All Matches              |\n";
        cout << "|  13. Show Leaderboard                  |\n";
        cout << "|  14. Show Top-K Teams                  |\n";
        cout << "|  15. Undo Last Action                  |\n";
        cout << "|  16. Reset Tournament                  |\n";
        cout << "|  17. Save Tournament                   |\n";
        cout << "|  18. Load Tournament                   |\n";
        cout << "|  19. Explain Data Structures           |\n";
        cout << "|  20. Exit                              |\n";
        cout << "+========================================+\n";
        cout << "Enter choice: ";

        int choice;
        cin >> choice;

        // Handle non-integer input to prevent infinite loop
        if (cin.fail()) {
            cin.clear(); // Clear error flags
            char c;
            while (cin.get(c) && c != '\n'); // Discard invalid input
            cout << "Invalid input! Please enter a number." << endl;
            continue;
        }

        if (choice == 1) {
            char filename[100];
            cout << "Enter filename: ";
            cin >> filename;
            scheduler.loadTeams(filename);

        } else if (choice == 2) {
            char name[100];
            cout << "Enter Team Name: ";
            cin.ignore();
            cin.getline(name, 100);
            scheduler.addTeam(name);

        } else if (choice == 3) {
            char name[100];
            cout << "Enter Team Name to Remove: ";
            cin.ignore();
            cin.getline(name, 100);
            scheduler.removeTeam(name);

        } else if (choice == 4) {
            scheduler.generateRoundRobin();

        } else if (choice == 5) {
            scheduler.generateKnockouts();

        } else if (choice == 6) {
            scheduler.progressKnockout();

        } else if (choice == 7) {
            scheduler.showRoundRobinMatches();

        } else if (choice == 8) {
            scheduler.showKnockoutMatches();

        } else if (choice == 9) {
            scheduler.navigateMatches();

        } else if (choice == 10) {
            char matchID[20];
            cout << "Enter Match ID: ";
            cin >> matchID;

            MatchNode* m = scheduler.matches.find(matchID);
            if (m) {
                Team* tA = scheduler.htable.find(m->data.teamA_id);
                Team* tB = scheduler.htable.find(m->data.teamB_id);

                cout << "\n-------------------------------------\n";
                if (tA && tB) {
                    cout << "Match: " << tA->name << " vs " << tB->name << endl;
                } else {
                    cout << "Match: " << m->data.teamA_id << " vs " << m->data.teamB_id << endl;
                }
                cout << "-------------------------------------\n";

                int a, b;
                cout << "Enter Score (A B): ";
                cin >> a >> b;
                scheduler.recordResult(matchID, a, b);
            } else {
                cout << "Error: Match ID '" << matchID << "' not found!" << endl;
            }

        } else if (choice == 11) {
            scheduler.simulateOne();

        } else if (choice == 12) {
            scheduler.simulateAll();

        } else if (choice == 13) {
            scheduler.showLeaderboard();

        } else if (choice == 14) {
            int k;
            cout << "Enter K (number of top teams): ";
            cin >> k;
            scheduler.showTopK(k);

        } else if (choice == 15) {
            scheduler.undo();

        } else if (choice == 16) {
            scheduler.resetTournament();

        } else if (choice == 17) {
            char filename[100];
            cout << "Enter tournament name to save (e.g., tournament1.txt): ";
            cin >> filename;
            scheduler.saveTournament(filename);

        } else if (choice == 18) {
            char filename[100];
            cout << "Enter tournament name to load (e.g., tournament1.txt): ";
            cin >> filename;
            scheduler.loadTournament(filename);

        } else if (choice == 19) {
            scheduler.explainDataStructures();

        } else if (choice == 20) {
            cout << "\n+========================================+\n";
            cout << "|  Thank you for using our system!       |\n";
            cout << "|  Goodbye!                              |\n";
            cout << "+========================================+\n";
            break;

        } else {
            cout << "Invalid choice! Try again." << endl;
        }
    }

    return 0;
}
