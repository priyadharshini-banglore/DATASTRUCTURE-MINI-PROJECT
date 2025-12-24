 #include <bits/stdc++.h>
using namespace std;

struct Paper {
    string doi;
    string title;
    vector<string> authors;
    string department_id;
    vector<string> revisions;
    string status;

    Paper(string _doi, string _title, vector<string> _authors, string _dept)
        : doi(_doi), title(_title), authors(_authors), department_id(_dept), status("draft") {}

    void add_revision(const string &content) {
        revisions.push_back(content);
    }

    string current_content() const {
        if (revisions.empty()) return "";
        return revisions.back();
    }
};


struct DLLNode {
    shared_ptr<Paper> paper;
    DLLNode *prev, *next;
    DLLNode(shared_ptr<Paper> p) : paper(p), prev(nullptr), next(nullptr) {}
};

class PaperLinkedList {
public:
    DLLNode *head = nullptr, *tail = nullptr;
    int sz = 0;

    DLLNode* append(shared_ptr<Paper> p) {
        DLLNode *node = new DLLNode(p);
        if (!head) head = tail = node;
        else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        sz++;
        return node;
    }

    vector<shared_ptr<Paper>> list_all() const {
        vector<shared_ptr<Paper>> res;
        DLLNode *cur = head;
        while (cur) {
            res.push_back(cur->paper);
            cur = cur->next;
        }
        return res;
    }
};

class SubmissionQueue {
    queue<string> q;
public:
    void submit(const string &doi) { q.push(doi); }
    optional<string> pop_next() {
        if (q.empty()) return nullopt;
        string s = q.front(); q.pop(); return s;
    }
    int size() const { return q.size(); }
};

class RevisionStack {
    unordered_map<string, vector<string>> stacks;
public:
    void push(const string &doi, const string &rev) {
        stacks[doi].push_back(rev);
    }

    optional<string> pop(const string &doi) {
        if (stacks[doi].empty()) return nullopt;
        string val = stacks[doi].back();
        stacks[doi].pop_back();
        return val;
    }
};

struct DeptNode {
    string id, name;
    vector<unique_ptr<DeptNode>> children;
    unordered_set<string> papers;

    DeptNode(string _id, string _name) : id(_id), name(_name) {}

    DeptNode* find(const string &dept_id) {
        if (id == dept_id) return this;
        for (auto &child : children) {
            DeptNode *found = child->find(dept_id);
            if (found) return found;
        }
        return nullptr;
    }

    void add_child(unique_ptr<DeptNode> child) {
        children.push_back(move(child));
    }
};

class CitationsGraph {
    unordered_map<string, unordered_set<string>> adj;
public:
    void add_paper(const string &doi) { adj[doi]; }

    void add_citation(const string &from, const string &to) {
        adj[from].insert(to);
        adj[to];
    }
};

class DOIHashTable {
    unordered_map<string, shared_ptr<Paper>> table;
public:
    void put(const string &key, shared_ptr<Paper> p) { table[key] = p; }
    shared_ptr<Paper> get(const string &key) {
        if (table.count(key)) return table[key];
        return nullptr;
    }
    int size() const { return table.size(); }
};

class UniversityPaperDB {
    PaperLinkedList papers_list;
    SubmissionQueue queue;
    RevisionStack revisions;
    CitationsGraph graph;
    DOIHashTable doi_table;
    unique_ptr<DeptNode> root;

public:
    UniversityPaperDB() {
        root = make_unique<DeptNode>("root", "University");
    }

    DeptNode* add_department(const string &parent, const string &id, const string &name) {
        DeptNode *p = root->find(parent);
        if (!p) throw runtime_error("Parent not found");
        auto node = make_unique<DeptNode>(id, name);
        DeptNode *ptr = node.get();
        p->add_child(move(node));
        return ptr;
    }

    shared_ptr<Paper> create_paper(const string &doi, const string &title,
                                   const vector<string> &authors, const string &dept,
                                   const string &content = "") {
        auto p = make_shared<Paper>(doi, title, authors, dept);
        if (!content.empty()) p->add_revision(content);
        papers_list.append(p);
        doi_table.put(doi, p);
        graph.add_paper(doi);
        DeptNode *d = root->find(dept);
        if (d) d->papers.insert(doi);
        return p;
    }

    void submit_paper(const string &doi) {
        auto p = doi_table.get(doi);
        if (p) {
            p->status = "submitted";
            queue.submit(doi);
        }
    }

    void push_revision(const string &doi, const string &content) {
        auto p = doi_table.get(doi);
        revisions.push(doi, p->current_content());
        p->add_revision(content);
    }

    void undo_revision(const string &doi) {
        auto p = doi_table.get(doi);
        auto prev = revisions.pop(doi);
        if (prev) {
            if (!p->revisions.empty()) p->revisions.pop_back();
            if (!prev->empty()) p->add_revision(*prev);
        }
    }

    void add_citation(const string &from, const string &to) {
        graph.add_citation(from, to);
    }

    shared_ptr<Paper> review_next() {
        auto next = queue.pop_next();
        if (!next) return nullptr;
        auto p = doi_table.get(*next);
        if (p) p->status = "under_review";
        return p;
    }

    shared_ptr<Paper> lookup(const string &doi) { return doi_table.get(doi); }

    vector<shared_ptr<Paper>> list_all() { return papers_list.list_all(); }

    void print_summary() {
        cout << "Total Papers: " << papers_list.sz
             << ", DOI Records: " << doi_table.size()
             << ", Queue Size: " << queue.size() << "\n";
    }
};

int main() {
    UniversityPaperDB db;

   
    db.add_department("root", "CSE", "Computer Science & Engineering");
    db.add_department("CSE", "AI", "Artificial Intelligence");

   
    auto p1 = db.create_paper("10.1000/xyz123", "Efficient Sorting",
                              {"Alice"}, "CSE", "initial content v1");
    auto p2 = db.create_paper("10.1000/xyz124", "Neural Nets",
                              {"Bob"}, "AI", "nn v1");

    cout << "Created Papers:\n";
    for (auto &p : db.list_all()) {
        cout << "  " << p->doi << " | " << p->title << " | status: " << p->status << "\n";
    }

       db.submit_paper(p1->doi);
    cout << "\nSubmitted " << p1->doi << " to review queue.\n";
    db.print_summary();

    
    db.push_revision(p1->doi, "initial content v2");
    cout << "\nAfter pushing revision: " << db.lookup(p1->doi)->current_content() << "\n";
    db.undo_revision(p1->doi);
    cout << "After undo: " << db.lookup(p1->doi)->current_content() << "\n";

  
    db.add_citation(p2->doi, p1->doi);
    cout << "\n" << p2->doi << " cites " << p1->doi << "\n";

    
    auto reviewed = db.review_next();
    if (reviewed)
        cout << "\nReviewed next: " << reviewed->title << " (" << reviewed->doi << ")\n";

    
    auto look = db.lookup("10.1000/xyz123");
    cout << "\nLookup p1 title: " << look->title << "\n";

    return 0;
}






