#include <cstdlib>
#include <list>
#include <stack>
#include <queue>
#include <memory>
#include <set>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
using namespace std;

struct Product {
    int id, stock, sold;
    string name, category;
    double price;
};
struct Order {
    string customer, product;
    int quantity;
    double total;
};
class Store;
class User {
public:
    virtual void dashboard(Store& store) = 0;
    virtual ~User() = default;
};
class Admin : public User {
public:
    void dashboard(Store& store) override;
};
class Customer : public User {
    string name;
public:
    explicit Customer(string n) : name(n) {}
    void dashboard(Store& store) override;
};
template<class T, class Predicate>
T* locate(vector<T>& items, Predicate match) {
    for (auto& item : items) if (match(item)) return &item;
    return nullptr;
}
class Cart {
    list<pair<int, int>> items;
public:
    int& operator[](int id) {
        for (auto& item : items) if (item.first == id) return item.second;
        items.emplace_back(id, 0);
        return items.back().second;
    }
    void erase(int id) { items.remove_if([id](const pair<int, int>& a) {return a.first == id; }); }
    void clear() { items.clear(); }
    bool empty() const { return items.empty(); }
    auto begin() { return items.begin(); }
    auto end() { return items.end(); }
};
class ProductTree {
    struct Node {
        int id;
        unique_ptr<Node> left, right;
        explicit Node(int n) : id(n) {}
    };
    unique_ptr<Node> root;
    void insert(unique_ptr<Node>& n, int id) {
        if (!n) n = make_unique<Node>(id);
        else if (id < n->id) insert(n->left, id);
        else if (id > n->id) insert(n->right, id);
    }
    void show(const Node* n) const {
        if (!n) return;
        show(n->left.get()); cout << n->id << ' '; show(n->right.get());
    }
public:
    void insert(int id) { insert(root, id); }
    void show() const { show(root.get()); cout << '\n'; }
    bool contains(int id) const {
        auto n = root.get();
        while (n) { if (n->id == id) return true; n = id < n->id ? n->left.get() : n->right.get(); }
        return false;
    }
};
class Store {
    vector<Product> products;
    vector<Order> orders;
    map<string, string> users;
    Cart cart;
    stack<Cart> undo;
    queue<Order> pending;
public:
    void run();
    void related();
    void treeSearch();
    void processOrder();
    void load();
    void save();
    void admin();
    void customer(string name);
    void display();
    void add();
    void update();
    void removeProduct();
    void search();
    void checkout(string name);
    void analytics();
    void recommend();
    Product* findProduct(int id);
};
int number(string prompt);
string input(string prompt);
double amount(string prompt);
int main() {
    try {
        Store store;
        store.load();
        store.run();
    }
    catch (const exception& e) { cerr << e.what() << endl; return 1; }
    return 0;
}
string input(string prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}
int number(string prompt) {
    while (true) {
        stringstream ss(input(prompt));
        int n; char c;
        if (ss >> n && !(ss >> c)) return n;
        cout << "Invalid number.\n";
    }
}
double amount(string prompt) {
    while (true) {
        stringstream ss(input(prompt));
        double n; char c;
        if (ss >> n && !(ss >> c) && n >= 0 && n <= 1000000000) return n;
        cout << "Invalid amount.\n";
    }
}
Product* Store::findProduct(int id) {
    return locate(products, [id](const Product& p) {return p.id == id; });
}
void Store::load() {
    ifstream f("products.txt");
    Product p;
    while (f >> p.id >> quoted(p.name) >> quoted(p.category) >> p.price >> p.stock >> p.sold) products.push_back(p);
    ifstream u("customers.txt");
    string name, pin;
    while (u >> quoted(name) >> quoted(pin)) users[name] = pin;
    ifstream o("orders.txt");
    Order a;
    while (o >> quoted(a.customer) >> quoted(a.product) >> a.quantity >> a.total) orders.push_back(a);
}
void Store::save() {
    ofstream f("products.txt"), u("customers.txt"), o("orders.txt");
    if (!f || !u || !o) { cout << "Storage error.\n"; return; }
    f << setprecision(17); o << setprecision(17);
    for (auto& p : products) f << p.id << ' ' << quoted(p.name) << ' ' << quoted(p.category) << ' ' << p.price << ' ' << p.stock << ' ' << p.sold << '\n';
    for (auto& a : users) u << quoted(a.first) << ' ' << quoted(a.second) << '\n';
    for (auto& a : orders) o << quoted(a.customer) << ' ' << quoted(a.product) << ' ' << a.quantity << ' ' << a.total << '\n';
    if (!f || !u || !o) cout << "Storage error.\n";
}
void Store::display() {
    cout << fixed << setprecision(2);
    for (auto& p : products) cout << p.id << " | " << p.name << " | " << p.category << " | Rs. " << p.price << " | Stock: " << p.stock << '\n';
    if (products.empty()) cout << "No products available.\n";
}
void Store::add() {
    Product p;
    p.id = number("Product ID: ");
    if (p.id <= 0 || findProduct(p.id)) { cout << "Invalid or duplicate ID.\n"; return; }
    p.name = input("Name: "); p.category = input("Category: ");
    p.price = amount("Price: "); p.stock = number("Stock: "); p.sold = 0;
    if (p.stock < 0 || p.name.empty() || p.category.empty()) { cout << "Invalid product.\n"; return; }
    products.push_back(p); save();
}
void Store::update() {
    Product* p = findProduct(number("Product ID: "));
    if (!p) { cout << "Not found.\n"; return; }
    double price = amount("New price: "); int stock = number("New stock: ");
    if (stock < 0) { cout << "Invalid stock.\n"; return; }
    p->price = price; p->stock = stock; save();
}
void Store::removeProduct() {
    int id = number("Product ID: ");
    auto it = remove_if(products.begin(), products.end(), [id](const Product& p) {return p.id == id; });
    if (it == products.end()) { cout << "Not found.\n"; return; }
    products.erase(it, products.end()); save();
}
void Store::search() {
    string s = input("Search name or category: "); bool found = false;
    for (auto& p : products) if (p.name.find(s) != string::npos || p.category.find(s) != string::npos) {
        cout << p.id << " | " << p.name << " | Rs. " << p.price << '\n'; found = true;
    }
    if (!found) cout << "No matching products.\n";
}
void Store::recommend() {
    auto compare = [](const Product& a, const Product& b) {return a.sold < b.sold; };
    priority_queue<Product, vector<Product>, decltype(compare)> ranked(compare);
    for (auto& p : products) if (p.stock > 0) ranked.push(p);
    cout << "Popular available products:\n";
    int count = 0;
    while (!ranked.empty() && count < 3) { auto p = ranked.top(); ranked.pop(); cout << p.id << " | " << p.name << '\n'; ++count; }
}
void Store::analytics() {
    double revenue = 0; map<string, int> sales;
    for (auto& o : orders) { revenue += o.total; sales[o.product] += o.quantity; }
    cout << fixed << setprecision(2) << "Total revenue: Rs. " << revenue << '\n';
    vector<pair<string, int>> ranked(sales.begin(), sales.end());
    sort(ranked.begin(), ranked.end(), [](const pair<string, int>& a, const pair<string, int>& b) {return a.second > b.second; });
    for (auto& a : ranked) cout << a.first << " | Units sold: " << a.second << '\n';
    cout << "Low stock products:\n";
    for (auto& p : products) if (p.stock <= 5) cout << p.name << " | " << p.stock << '\n';
}
void Store::checkout(string name) {
    if (cart.empty()) { cout << "Cart empty.\n"; return; }
    double total = 0;
    for (auto& a : cart) {
        Product* p = findProduct(a.first);
        if (!p || p->stock < a.second) { cout << "Stock unavailable.\n"; return; }
        total += p->price * a.second;
    }
    cout << "Total: Rs. " << total << '\n';
    if (input("Confirm simulated order (y/n): ") != "y") return;
    for (auto& a : cart) {
        Product* p = findProduct(a.first);
        p->stock -= a.second; p->sold += a.second;
        orders.push_back(Order{ name,p->name,a.second,p->price * a.second });
        pending.push(orders.back());
    }
    cart.clear(); undo = stack<Cart>(); save(); cout << "Order placed. No real payment made.\n";
}
void Store::admin() {
    while (true) {
        cout << "\n1.Add 2.Update 3.Delete 4.Display 5.Analytics 6.Process pending item 7.Search ID tree 0.Logout\n";
        switch (number("Choice: ")) {
        case 1: add(); break; case 2: update(); break; case 3: removeProduct(); break;
        case 4: display(); break; case 5: analytics(); break; case 6: processOrder(); break; case 7: treeSearch(); break; case 0: return;
        default: cout << "Invalid choice.\n";
        }
    }
}
void Store::customer(string name) {
    cart.clear(); undo = stack<Cart>();
    while (true) {
        cout << "\n1.Products 2.Search 3.Add to cart 4.View cart 5.Remove from cart\n6.Checkout 7.Order history 8.Recommendations 9.Sort by price 10.Undo cart change 11.Related products 0.Logout\n";
        int c = number("Choice: ");
        if (c == 0) { cart.clear(); return; }
        if (c == 1) display();
        else if (c == 2) search();
        else if (c == 3) {
            int id = number("Product ID: "); Product* p = findProduct(id);
            int q = number("Quantity: ");
            if (!p || q <= 0 || q > p->stock - cart[id]) { cout << "Invalid product or quantity.\n"; if (cart[id] == 0) cart.erase(id); }
            else { Cart previous = cart; if (previous[id] == 0) previous.erase(id); undo.push(previous); cart[id] += q; }
        }
        else if (c == 4) {
            double total = 0;
            for (auto& a : cart) { Product* p = findProduct(a.first); if (p) { cout << p->name << " x " << a.second << '\n'; total += p->price * a.second; } }
            cout << "Total: Rs. " << total << '\n';
        }
        else if (c == 5) { int id = number("Product ID: "); undo.push(cart); cart.erase(id); }
        else if (c == 6) checkout(name);
        else if (c == 7) { for (auto& o : orders) if (o.customer == name) cout << o.product << " x " << o.quantity << " | Rs. " << o.total << '\n'; }
        else if (c == 8) recommend();
        else if (c == 9) { sort(products.begin(), products.end(), [](const Product& a, const Product& b) {return a.price < b.price; }); display(); }
        else if (c == 10) { if (undo.empty()) cout << "Nothing to undo.\n"; else { cart = undo.top(); undo.pop(); } }
        else if (c == 11) related();
        else cout << "Invalid choice.\n";
    }
}
void Store::run() {
    while (true) {
        cout << "\n===== Intelligent E-Commerce System =====\n1.Admin 2.Register 3.Customer login 0.Exit\n";
        int c = number("Choice: ");
        if (c == 0) return;
        if (c == 1) { if (input("Demo admin PIN: ") == "1234") { unique_ptr<User> role = make_unique<Admin>(); role->dashboard(*this); } else cout << "Invalid PIN.\n"; }
        else if (c == 2) {
            string name = input("Demo username: "), pin = input("Demo PIN (not a real password): ");
            if (name.empty() || pin.empty() || users.count(name)) cout << "Invalid or duplicate user.\n";
            else { users[name] = pin; save(); cout << "Registered.\n"; }
        }
        else if (c == 3) {
            string name = input("Username: "), pin = input("PIN: ");
            if (users.count(name) && users.at(name) == pin) { unique_ptr<User> role = make_unique<Customer>(name); role->dashboard(*this); }
            else cout << "Invalid login.\n";
        }
        else cout << "Invalid choice.\n";
    }
}

void Admin::dashboard(Store& store) { store.admin(); }
void Customer::dashboard(Store& store) { store.customer(name); }
void Store::processOrder() {
    try {
        if (pending.empty()) throw runtime_error("No pending items in this session.");
        auto o = pending.front(); pending.pop();
        cout << "Processed: " << o.product << " x " << o.quantity << '\n';
    }
    catch (const runtime_error& e) { cout << e.what() << '\n'; }
}
void Store::treeSearch() {
    ProductTree tree;
    for (auto& p : products) tree.insert(p.id);
    cout << "Sorted IDs: "; tree.show();
    cout << (tree.contains(number("Search ID: ")) ? "Found" : "Not found") << '\n';
}
void Store::related() {
    int id = number("Product ID: ");
    if (!findProduct(id)) { cout << "Not found.\n"; return; }
    map<int, vector<int>> graph;
    for (auto& a : products) for (auto& b : products)
        if (a.id != b.id && a.category == b.category) graph[a.id].push_back(b.id);
    queue<int> q; set<int> visited;
    q.push(id); visited.insert(id);
    while (!q.empty()) {
        int current = q.front(); q.pop();
        if (current != id) { auto p = findProduct(current); if (p->stock > 0) cout << p->id << " | " << p->name << '\n'; }
        for (int next : graph[current]) if (visited.insert(next).second) q.push(next);
    }
}
