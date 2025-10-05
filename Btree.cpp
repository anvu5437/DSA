#include <iostream>
#include <cmath>
using namespace std;

class BTreeNode {
    int *keys;               // Mảng khóa
    int m;                   // Bậc (số con tối đa)
    BTreeNode **C;           // Mảng con trỏ tới cây con
    int n;                   // Số khóa hiện tại
    bool leaf;               // true nếu là nút lá

public:
    BTreeNode(int _m, bool _leaf);
    void traverse();
    BTreeNode* search(int k);
    void insertNonFull(int k);
    void splitChild(int i, BTreeNode *y);

    // Các hàm hỗ trợ xóa
    int findKey(int k);
    void remove(int k);
    void removeFromLeaf(int idx);
    void removeFromNonLeaf(int idx);
    int getPred(int idx);
    int getSucc(int idx);
    void fill(int idx);
    void borrowFromPrev(int idx);
    void borrowFromNext(int idx);
    void merge(int idx);

    friend class BTree;
};

class BTree {
    BTreeNode *root;
    int m;   // bậc (số con tối đa)

public:
    BTree(int _m) {
        root = nullptr;
        m = _m;
    }

    void traverse() {
        if (root != nullptr) root->traverse();
    }

    BTreeNode* search(int k) {
        return (root == nullptr) ? nullptr : root->search(k);
    }

    void insert(int k);
    void remove(int k);
};

BTreeNode::BTreeNode(int m1, bool leaf1) {
    m = m1;
    leaf = leaf1;
    keys = new int[m-1];
    C = new BTreeNode *[m];
    n = 0;
}

void BTreeNode::traverse() {
    int i;
    for (i = 0; i < n; i++) {
        if (!leaf) C[i]->traverse();
        cout << " " << keys[i];
    }
    if (!leaf) C[i]->traverse();
}

BTreeNode* BTreeNode::search(int k) {
    int i = 0;
    while (i < n && k > keys[i]) i++;
    if (i < n && keys[i] == k) return this;
    if (leaf) return nullptr;
    return C[i]->search(k);
}

void BTree::insert(int k) {
    if (root == nullptr) {
        root = new BTreeNode(m, true);
        root->keys[0] = k;
        root->n = 1;
    } else {
        if (root->n == m - 1) {
            BTreeNode *s = new BTreeNode(m, false);
            s->C[0] = root;
            s->splitChild(0, root);

            int i = 0;
            if (s->keys[0] < k) i++;
            s->C[i]->insertNonFull(k);
            root = s;
        } else {
            root->insertNonFull(k);
        }
    }
}

void BTreeNode::insertNonFull(int k) {
    int i = n - 1;
    if (leaf) {
        while (i >= 0 && keys[i] > k) {
            keys[i+1] = keys[i];
            i--;
        }
        keys[i+1] = k;
        n++;
    } else {
        while (i >= 0 && keys[i] > k) i--;
        if (C[i+1]->n == m - 1) {
            splitChild(i+1, C[i+1]);
            if (keys[i+1] < k) i++;
        }
        C[i+1]->insertNonFull(k);
    }
}

// Tách nút con y tại vị trí i
void BTreeNode::splitChild(int i, BTreeNode *y) {
    int t = ceil(m / 2.0); // số con tối thiểu

    BTreeNode *z = new BTreeNode(m, y->leaf);
    z->n = y->n - t;

    // Di chuyển các khóa từ y sang z
    for (int j = 0; j < z->n; j++)
        z->keys[j] = y->keys[j + t];

    if (!y->leaf) {
        for (int j = 0; j <= z->n; j++)
            z->C[j] = y->C[j + t];
    }

    y->n = t - 1;

    // Dịch cây con
    for (int j = n; j >= i+1; j--)
        C[j+1] = C[j];

    C[i+1] = z;

    // Dịch khóa cha
    for (int j = n-1; j >= i; j--)
        keys[j+1] = keys[j];

    keys[i] = y->keys[t-1];
    n++;
}

// ===== Xóa =====
int BTreeNode::findKey(int k) {
    int idx = 0;
    while (idx < n && keys[idx] < k) ++idx;
    return idx;
}

void BTreeNode::remove(int k) {
    int idx = findKey(k);

    if (idx < n && keys[idx] == k) {
        if (leaf) removeFromLeaf(idx);
        else removeFromNonLeaf(idx);
    } else {
        if (leaf) {
            cout << "Không tìm thấy khóa " << k << endl;
            return;
        }

        bool flag = (idx == n);
        if (C[idx]->n < ceil(m/2.0) - 1)
            fill(idx);

        if (flag && idx > n) C[idx-1]->remove(k);
        else C[idx]->remove(k);
    }
}

void BTreeNode::removeFromLeaf(int idx) {
    for (int i = idx+1; i < n; ++i)
        keys[i-1] = keys[i];
    n--;
}

void BTreeNode::removeFromNonLeaf(int idx) {
    int k = keys[idx];

    if (C[idx]->n >= ceil(m/2.0)) {
        int pred = getPred(idx);
        keys[idx] = pred;
        C[idx]->remove(pred);
    } else if (C[idx+1]->n >= ceil(m/2.0)) {
        int succ = getSucc(idx);
        keys[idx] = succ;
        C[idx+1]->remove(succ);
    } else {
        merge(idx);
        C[idx]->remove(k);
    }
}

int BTreeNode::getPred(int idx) {
    BTreeNode *cur = C[idx];
    while (!cur->leaf) cur = cur->C[cur->n];
    return cur->keys[cur->n-1];
}

int BTreeNode::getSucc(int idx) {
    BTreeNode *cur = C[idx+1];
    while (!cur->leaf) cur = cur->C[0];
    return cur->keys[0];
}

void BTreeNode::fill(int idx) {
    if (idx != 0 && C[idx-1]->n >= ceil(m/2.0))
        borrowFromPrev(idx);
    else if (idx != n && C[idx+1]->n >= ceil(m/2.0))
        borrowFromNext(idx);
    else {
        if (idx != n) merge(idx);
        else merge(idx-1);
    }
}

void BTreeNode::borrowFromPrev(int idx) {
    BTreeNode *child = C[idx];
    BTreeNode *sibling = C[idx-1];

    for (int i = child->n-1; i >= 0; --i)
        child->keys[i+1] = child->keys[i];

    if (!child->leaf) {
        for (int i = child->n; i >= 0; --i)
            child->C[i+1] = child->C[i];
    }

    child->keys[0] = keys[idx-1];
    if (!child->leaf)
        child->C[0] = sibling->C[sibling->n];

    keys[idx-1] = sibling->keys[sibling->n-1];

    child->n += 1;
    sibling->n -= 1;
}

void BTreeNode::borrowFromNext(int idx) {
    BTreeNode *child = C[idx];
    BTreeNode *sibling = C[idx+1];

    child->keys[child->n] = keys[idx];

    if (!child->leaf)
        child->C[child->n+1] = sibling->C[0];

    keys[idx] = sibling->keys[0];

    for (int i = 1; i < sibling->n; ++i)
        sibling->keys[i-1] = sibling->keys[i];

    if (!sibling->leaf) {
        for (int i = 1; i <= sibling->n; ++i)
            sibling->C[i-1] = sibling->C[i];
    }

    child->n += 1;
    sibling->n -= 1;
}

void BTreeNode::merge(int idx) {
    BTreeNode *child = C[idx];
    BTreeNode *sibling = C[idx+1];

    child->keys[child->n] = keys[idx];

    for (int i = 0; i < sibling->n; ++i)
        child->keys[child->n+1+i] = sibling->keys[i];

    if (!child->leaf) {
        for (int i = 0; i <= sibling->n; ++i)
            child->C[child->n+1+i] = sibling->C[i];
    }

    child->n += sibling->n + 1;

    for (int i = idx+1; i < n; ++i)
        keys[i-1] = keys[i];

    for (int i = idx+2; i <= n; ++i)
        C[i-1] = C[i];

    n--;
    delete sibling;
}

void BTree::remove(int k) {
    if (!root) {
        cout << "Cây rỗng\n";
        return;
    }

    root->remove(k);

    if (root->n == 0) {
        BTreeNode *tmp = root;
        if (root->leaf) root = nullptr;
        else root = root->C[0];
        delete tmp;
    }
}

// ==================== DEMO ====================
int main() {
    BTree t(4);  // bậc = 4 ⇒ mỗi nút tối đa 3 khóa

    int keys[] = {10, 20, 5, 6, 12, 30, 7, 17};
    for (int k : keys) t.insert(k);

    cout << "Cây ban đầu:"; t.traverse(); cout << endl;

    t.remove(6);   cout << "Xóa 6:"; t.traverse(); cout << endl;
    t.remove(7);   cout << "Xóa 7:"; t.traverse(); cout << endl;
    t.remove(10);  cout << "Xóa 10:"; t.traverse(); cout << endl;
    t.remove(12);  cout << "Xóa 12:"; t.traverse(); cout << endl;
    t.remove(20);  cout << "Xóa 20:"; t.traverse(); cout << endl;

    return 0;
}
